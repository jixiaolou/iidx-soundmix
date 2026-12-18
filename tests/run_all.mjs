// SPDX-License-Identifier: GPL-3.0-only
import fs from "node:fs";
import path from "node:path";
import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const project = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const flag = process.argv.indexOf("--game-root");
const rootArg = flag >= 0 ? process.argv[flag + 1] : process.env.IIDX_GAME_ROOT;
if ((flag >= 0 && !rootArg) || (flag < 0 && process.env.IIDX_GAME_ROOT !== undefined && !process.env.IIDX_GAME_ROOT)) { console.error("ERROR: --game-root needs a directory"); process.exit(2); }
const gameRoot = rootArg ? path.resolve(rootArg) : "";
const haveGame = fs.existsSync(path.join(gameRoot, "data", "sound", "system", "0"));
if (gameRoot && !haveGame) { console.error(`ERROR: no data/sound/system/0 under ${gameRoot}`); process.exit(2); }
const optional = haveGame ? ["--game-root", gameRoot] : [];
const steps = [
  ["build DLL and test harnesses", "cmd.exe", ["/d", "/c", "tests\\build_tests.bat"]],
  ["browser gain model, mode separation and generated INI", process.execPath, [path.join(project, "tests", "test_mix_model.mjs")]],
  ["configuration, generated INI parsing, path policy and DSP unit tests", path.join(project, "build", "test_core.exe"), [project, ...(haveGame ? [gameRoot] : [])]],
  ["bilingual INI presets and active defaults", process.execPath, [path.join(project, "tests", "test_ini_presets.mjs"), ...optional]],
  ["in-page SD9 decoder and audition metadata", process.execPath, [path.join(project, "tests", "test_audition.mjs"), ...optional]],
  ["independent decoded-audio ratios", process.execPath, [path.join(project, "tests", "verify_audio.mjs"), ...optional]],
  ["DLL lifecycle smoke tests", process.execPath, [path.join(project, "tests", "run_smoke.mjs"), ...optional]],
];
for (const [name, exe, args] of steps) {
  console.log(`\n=== ${name} ===`);
  const r = spawnSync(exe, args, { cwd: project, stdio: "inherit" });
  if (r.status !== 0) { console.error(`FAILED: ${name} (exit ${r.status})`); process.exit(r.status ?? 1); }
}
console.log(haveGame ? "\nPASS: all iidx-soundmix checks (including real game audio)" : "\nPASS: portable configuration/DSP/build checks; real-audio checks skipped (set IIDX_GAME_ROOT or pass --game-root)");
