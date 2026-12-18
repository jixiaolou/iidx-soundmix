// SPDX-License-Identifier: GPL-3.0-only
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const project = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const flag = process.argv.indexOf("--game-root");
const gameRoot = flag >= 0 ? path.resolve(process.argv[flag + 1]) : "";
const ini = fs.readFileSync(path.join(project, "iidx-soundmix.ini"), "utf8");
const failures = [];
const lines = ini.split(/\r?\n/);
if (lines.some(l => /[\u0000-\u0008\u000b\u000c\u000e-\u001f]/.test(l))) failures.push("INI contains control characters");
if (lines[0].charCodeAt(0) === 0xfeff) failures.push("INI must be UTF-8 without BOM");
const active = [], commented = [];
for (const line of lines) {
  let m = line.match(/^(data\/[^=\s]+)\s*=\s*(\d+)\s*$/); if (m) active.push({ path: m[1], value: Number(m[2]) });
  m = line.match(/^;\s+(data\/[^=\s]+)\s*=\s*(\d+)\s*$/); if (m) commented.push({ path: m[1], value: Number(m[2]) });
}
if (JSON.stringify(active) !== JSON.stringify([{path:"data/sound/system/0/syssd_bgm_default_l2.sd9",value:30},{path:"data/sound/system/0/syssd_bgm_default_l3.sd9",value:30}])) failures.push("active rules must be exactly A13 and A15 at 30");
if (commented.length !== 16) failures.push("expected 16 commented data lines (8 modes + 2 layer-0/1 + 4 system-1 layers + 2 title variants)");
if (commented.some(r => r.value !== 30)) failures.push("all example presets are expected at 30");
const headers = lines.filter(l => /^; PRESET \d\d \//.test(l)); if (headers.length !== 12) failures.push("expected 12 bilingual preset headings");
if (!/[\u4e00-\u9fff]/.test(ini) || !/HOW TO USE|Only the two lines|Default:/.test(ini)) failures.push("bilingual explanatory comments missing");
if (/\t/.test(ini)) failures.push("INI should use spaces, not tabs");
for (const r of [...active, ...commented]) {
  if (!/^data\/sound\/system\/[01]\/syssd_bgm_(default_[a-z0-9_]+|opening)\.sd9$/.test(r.path)) failures.push("unexpected INI path " + r.path);
  if (gameRoot && !fs.existsSync(path.join(gameRoot, ...r.path.split("/")))) failures.push("preset path does not exist in game: " + r.path);
}
const unique = new Set([...active, ...commented].map(r => r.path)); if (unique.size !== 18) failures.push("expected 18 distinct configured paths across active and commented lines");
console.log(JSON.stringify({ status: failures.length ? "FAIL" : "PASS", activeLines: active.length, presetGroups: headers.length, commentedDataLines: commented.length, distinctPaths: unique.size, allPathsExist: gameRoot ? failures.filter(x => x.includes("does not exist")).length === 0 : "not checked without --game-root", failures }, null, 2));
if (failures.length) process.exit(1);
