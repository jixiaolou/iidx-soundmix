// SPDX-License-Identifier: GPL-3.0-only
import fs from "node:fs";
import path from "node:path";
import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const project = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const flag = process.argv.indexOf("--game-root");
const rootArg = flag >= 0 ? process.argv[flag + 1] : process.env.IIDX_GAME_ROOT;
const root = rootArg ? path.resolve(rootArg) : "";
if (!root) { console.log(JSON.stringify({ status: "SKIP", reason: "No game directory supplied; pass --game-root or set IIDX_GAME_ROOT" }, null, 2)); process.exit(0); }
const outDir = path.join(project, "build", "test_audio");
const failures = [];
const ffmpeg = "ffmpeg";

function decodeWavPayload(fileBytes) {
  const riff = fileBytes.indexOf(Buffer.from("RIFF"));
  if (riff < 0) throw new Error("RIFF not found");
  const wav = fileBytes.subarray(riff);
  const result = spawnSync(ffmpeg, ["-v", "error", "-f", "wav", "-i", "pipe:0", "-acodec", "pcm_s16le", "-f", "s16le", "pipe:1"], { input: wav, maxBuffer: 64 * 1024 * 1024 });
  if (result.status !== 0 || result.stderr.length) throw new Error(`ffmpeg decode failed: ${result.stderr}`);
  return result.stdout;
}

function rmsPcm(buf) {
  const count = buf.length / 2;
  let sum = 0;
  for (let i = 0; i < count; i++) { const v = buf.readInt16LE(i * 2); sum += v * v; }
  return Math.sqrt(sum / count);
}

const cases = [
  ["l2", 4090, {50:[0.47,0.53],30:[0.28,0.32],20:[0.18,0.22],10:[0.075,0.125],1:[0.03,0.125]}],
  ["l3", 3966, {50:[0.47,0.53],30:[0.28,0.32],20:[0.18,0.22],10:[0.075,0.125],1:[0.03,0.125]}],
];
const measured = {};
for (const [name, expectedBlocks, tolerances] of cases) {
  const source = fs.readFileSync(path.join(root, "data", "sound", "system", "0", `syssd_bgm_default_${name}.sd9`));
  const original = decodeWavPayload(source);
  const originalRms = rmsPcm(original);
  measured[name] = {};
  for (const [levelText, [lo, hi]] of Object.entries(tolerances)) {
    const file = path.join(outDir, `${name}_${levelText}.sd9`);
    if (!fs.existsSync(file)) { failures.push(`missing ${file}`); continue; }
    const data = fs.readFileSync(file);
    if (data.length !== source.length) failures.push(`${name} ${levelText}: size ${data.length} != ${source.length}`);
    const decoded = decodeWavPayload(data);
    if (decoded.length !== original.length) { failures.push(`${name} ${levelText}: decoded PCM bytes ${decoded.length} != ${original.length}`); continue; }
    const ratio = rmsPcm(decoded) / originalRms;
    measured[name][levelText] = Number(ratio.toFixed(5));
    if (!(ratio >= lo && ratio <= hi)) failures.push(`${name} ${levelText}: RMS ratio ${ratio.toFixed(5)} outside [${lo}, ${hi}]`);
  }
}
if (measured.l2 && measured.l3 && !(measured.l2["1"] < measured.l2["10"] && measured.l3["1"] < measured.l3["10"])) failures.push("level 1 must decode quieter than level 10");
console.log(JSON.stringify({status: failures.length ? "FAIL" : "PASS", decodedRmsRatios: measured, failures}, null, 2));
if (failures.length) process.exit(1);
