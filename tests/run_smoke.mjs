// SPDX-License-Identifier: GPL-3.0-only
import fs from "node:fs";
import path from "node:path";
import crypto from "node:crypto";
import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const project = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const flag = process.argv.indexOf("--game-root");
const rootArg = flag >= 0 ? process.argv[flag + 1] : process.env.IIDX_GAME_ROOT;
const root = rootArg ? path.resolve(rootArg) : "";
if (!root) { console.log(JSON.stringify({ status: "SKIP", reason: "No game directory supplied; pass --game-root or set IIDX_GAME_ROOT" }, null, 2)); process.exit(0); }
const fixture = path.join(project, "build", "smoke_fixture");
const host = path.join(project, "build", "smoke_host.exe");
const dllName = "iidx-soundmix.dll";
const modRel = ["data_mods", "000_iidx-soundmix"];
const failures = [];
const sha = (p) => crypto.createHash("sha256").update(fs.readFileSync(p)).digest("hex");

fs.rmSync(fixture, { recursive: true, force: true });
for (const rel of ["data/sound/system/0", "data_mods/000_iidx-soundmix"]) fs.mkdirSync(path.join(fixture, ...rel.split("/")), { recursive: true });
fs.copyFileSync(path.join(project, "build", dllName), path.join(fixture, dllName));
for (const n of ["l2", "l3"]) fs.copyFileSync(path.join(root, "data", "sound", "system", "0", `syssd_bgm_default_${n}.sd9`), path.join(fixture, "data", "sound", "system", "0", `syssd_bgm_default_${n}.sd9`));
fs.writeFileSync(path.join(fixture, ...modRel, ".keep"), "");
const iniPath = path.join(fixture, "iidx-soundmix.ini");
const statePath = path.join(fixture, ...modRel, "generated-files.txt");
const override = (name) => path.join(fixture, ...modRel, "sound", "system", "0", `syssd_bgm_default_${name}.sd9`);
const logPath = path.join(fixture, "iidx-soundmix.log");

function run(label) {
  const r = spawnSync(host, [path.join(fixture, dllName)], { encoding: "utf8" });
  if (r.status !== 0) failures.push(`${label}: host exit ${r.status}: ${r.stdout} ${r.stderr}`);
  if (!r.stdout.includes("ENTRYRETURN=1")) failures.push(`${label}: entry did not return 1`);
  if (!r.stdout.includes("SDKLOG")) failures.push(`${label}: SDK log callback was not called`);
  return fs.readFileSync(logPath, "utf8");
}
const config = (l2, l3) => `[Volumes]\r\ndata/sound/system/0/syssd_bgm_default_l2.sd9 = ${l2}\r\ndata/sound/system/0/syssd_bgm_default_l3.sd9 = ${l3}\r\n`;

// Run 1: shipped defaults must produce exactly two managed overrides.
fs.copyFileSync(path.join(project, "iidx-soundmix.ini"), iniPath);
let log = run("default");
if (!log.includes("done: configured=2 generated=2")) failures.push("default: expected configured=2 generated=2");
for (const n of ["l2", "l3"]) {
  if (!fs.existsSync(override(n))) { failures.push(`default: missing override ${n}`); continue; }
  if (sha(override(n)) !== sha(path.join(project, "build", "test_audio", `${n}_30.sd9`))) failures.push(`default: ${n} differs from tested core output`);
}
const originalL2 = sha(path.join(root, "data/sound/system/0/syssd_bgm_default_l2.sd9"));
if (sha(override("l2")) === originalL2) failures.push("default: override unexpectedly identical to original");
if (fs.readFileSync(statePath, "utf8").trim().split(/\r?\n/).length !== 2) failures.push("default: expected two generated state entries");

// Run 2: setting one path to 100 must remove its stale override and keep the other.
fs.writeFileSync(iniPath, config(100, 30));
log = run("one-hundred");
if (!log.includes("done: configured=2 generated=1")) failures.push("100: expected configured=2 generated=1");
if (fs.existsSync(override("l2"))) failures.push("100: stale l2 override was not removed");
if (!fs.existsSync(override("l3"))) failures.push("100: l3 override should remain");
if (fs.readFileSync(statePath, "utf8").trim() !== "sound/system/0/syssd_bgm_default_l3.sd9") failures.push("100: state should list only l3");

// Run 3: missing INI must remove all managed overrides (fail back to original volume).
fs.rmSync(iniPath);
log = run("missing-ini");
if (!log.includes("config missing or unreadable") || !log.includes("done: generated=0")) failures.push("missing ini diagnostics absent");
if (fs.existsSync(override("l3"))) failures.push("missing ini: stale l3 override was not removed");
if (fs.existsSync(statePath)) failures.push("missing ini: state file should have been removed");

// Run 4: invalid values, missing source, and malformed audio must be non-fatal and generate nothing.
fs.writeFileSync(iniPath, "[Volumes]\r\ndata/sound/system/0/syssd_bgm_default_l2.sd9 = 0\r\ndata/sound/system/0/missing.sd9 = 30\r\ndata/sound/system/0/fake.sd9 = 30\r\n");
fs.writeFileSync(path.join(fixture, "data/sound/system/0/fake.sd9"), "not an audio file");
log = run("bad-input");
if (!log.includes("invalid volume") || !log.includes("source missing or unreadable") || !log.includes("unsupported or invalid audio")) failures.push("bad input: expected three diagnostic classes");
if (!log.includes("done: configured=2 generated=0")) failures.push("bad input: invalid rule should be disabled and nothing generated");
for (const n of ["l2", "l3"]) if (fs.existsSync(override(n))) failures.push(`bad input: unexpected override ${n}`);

console.log(JSON.stringify({ status: failures.length ? "FAIL" : "PASS", checks: ["default generates two exact override copies", "SDK callback logs received", "100 deletes stale override", "missing INI clears overrides", "invalid inputs are non-fatal"], failures }, null, 2));
if (failures.length) process.exit(1);
