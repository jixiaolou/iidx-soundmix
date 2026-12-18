// SPDX-License-Identifier: GPL-3.0-only
import fs from "node:fs";
import path from "node:path";
import vm from "node:vm";
import { spawnSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const project = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const flag = process.argv.indexOf("--game-root");
const rootArg = flag >= 0 ? process.argv[flag + 1] : process.env.IIDX_GAME_ROOT;
const gameRoot = rootArg ? path.resolve(rootArg) : "";
const failures = [];
const checks = {};
const html = fs.readFileSync(path.join(project, "tools", "audition.html"), "utf8");
const scripts = Array.from(html.matchAll(/<script([^>]*)>([\s\S]*?)<\/script>/g)).map(m => ({ attr: m[1].trim(), code: m[2] }));
if (scripts.length !== 4 || scripts[0].attr !== 'id="iidx-adpcm-decoder"' || scripts[1].attr !== "" || scripts[2].attr !== 'id="iidx-mix-model"' || scripts[3].attr !== 'id="iidx-tuner-app"') failures.push("expected exactly four inline scripts: decoder, data, pure model, UI app");
const context = vm.createContext({ window: {} });
for (const s of scripts) { try { new vm.Script(s.code); } catch (e) { failures.push("embedded script syntax: " + e.message); } }
vm.runInContext(scripts[0].code, context);
const decoder = context.IidxAdpcm;
if (!decoder || typeof decoder.decodeSd9 !== "function" || typeof decoder.pcmToWav !== "function") throw new Error("decoder API missing");
vm.runInContext(scripts[1].code, context);
const data = context.window.AUDITION_DATA;
const expectedIds = [...Array.from({length:16},(_,i)=>"A"+String(i+1).padStart(2,"0")), ...Array.from({length:7},(_,i)=>"B"+String(i+1).padStart(2,"0"))];
const cardIds = Array.from(html.matchAll(/<article class="track[^"]*" id="([A-Z][0-9]+)">/g), m => m[1]);
if (JSON.stringify(cardIds) !== JSON.stringify(expectedIds)) failures.push("card IDs/order do not match A01..A16, B01..B07");
if (!data || data.schema !== 1 || data.groups.length !== 23) failures.push("embedded data must have 23 groups");
if (data.summary.files !== 27 || data.summary.primary !== 16 || data.summary.previewSounds !== 7) failures.push("candidate summary counts are wrong");
const resources = data.groups.flatMap(g => g.resources.map(r => r.path));
if (resources.length !== 27 || new Set(resources).size !== 27) failures.push("expected 27 unique resource paths");
for (const r of resources) if (!/^data\/sound\/system\/[01]\/syssd_bgm_default_[a-z0-9_]+\.sd9$/.test(r)) failures.push("unexpected resource path: " + r);
for (const id of cardIds) {
  const at = html.indexOf(`id="${id}">`); const end = html.indexOf("</article>", at); const card = html.slice(at, end);
  if (!card.includes('class="load-btn"') || (card.match(/<audio /g) || []).length !== 1 || !card.includes('hidden aria-label=')) failures.push(id + ": missing load button or hidden native audio");
  if (/<audio[^>]+src=/.test(card)) failures.push(id + ": audio must not have a bundled source");
}
if (!html.includes("[hidden]{display:none!important}")) failures.push("hidden native players need an explicit CSS rule");
if (/https?:\/\//.test(html) || /<(?:script|img|link|source|iframe|video|audio)\b[^>]*\bsrc\s*=/i.test(html) || /\.mp3\b/i.test(html) || /<link\b/i.test(html)) failures.push("page contains an external reference, bundled media, or a network URL");
if ((html.match(/默认启用 · 30%/g) || []).length !== 2 || !html.includes('class="track is-default" id="A13"') || !html.includes('class="track is-default" id="A15"')) failures.push("default badges must mark only A13 and A15");
const appCode = scripts[3].code;
if (appCode.includes(".size()")) failures.push("Set cardinality must use .size, not be called as a function");
for (const token of ['id="mode-unified"', 'id="mode-individual"', 'id="mode-individual" data-mode="individual" aria-pressed="true"', 'id="volume-unified" min="1" max="100" step="1" value="30"', 'id="write-ini"', 'id="download-ini"', 'id="ini-preview"']) if (!html.includes(token)) failures.push("missing tuner/export markup: " + token);
for (const token of ['createElement("input")', 'input.type = "range"', 'window.showSaveFilePicker', 'handle.createWritable()', 'writable.write(iniBlob(text))', 'writable.close()', 'anchor.download = "iidx-soundmix.ini"', 'dec.decodeSd9(new Uint8Array(bytes), volume)', 'dec.decodeSd9(st.bytes, volume)', 'AbortError']) if (!appCode.includes(token)) failures.push("missing slider/gain/export behavior: " + token);
for (const token of ["localStorage", "sessionStorage", "XMLHttpRequest", "sendBeacon", "WebSocket", "indexedDB"]) if (appCode.includes(token)) failures.push("page must not persist or transmit settings/audio through " + token);
for (const token of ['var canAutoFetch = (location.protocol === "http:" || location.protocol === "https:") && loopback;', 'if (!localFiles.size && !canAutoFetch) {', 'else if (canAutoFetch) {', "在线听不能自行读取你的磁盘".replace("听","试听")]) if (!appCode.includes(token)) failures.push("hosted-mode source-selection guard missing: " + token);
if (appCode.includes('else if (location.protocol === "http:" || location.protocol === "https:") {')) failures.push("hosted mode must not auto-fetch game paths from a remote website");
checks.page = { cards: cardIds.length, resources: resources.length, externalReferences: 0, audioSourcesBundled: 0 };
for (const bad of [new Uint8Array(4), new Uint8Array(64), Buffer.from("RIFF" + "x".repeat(80))]) { let threw = false; try { decoder.decodeSd9(bad); } catch (e) { threw = true; } if (!threw) failures.push("decoder accepted malformed input"); }

function referencePcm(sd9) {
  const r = spawnSync("ffmpeg", ["-v", "error", "-f", "wav", "-i", "pipe:0", "-acodec", "pcm_s16le", "-f", "s16le", "pipe:1"], { input: sd9.subarray(sd9.indexOf("RIFF")), maxBuffer: 64 * 1024 * 1024 });
  if (r.status !== 0 || r.stderr.length) throw new Error("ffmpeg reference decode failed: " + r.stderr); return r.stdout;
}
function rms(buf) { let sum = 0; const count = buf.length / 2; for (let i = 0; i < count; i++) { const v = buf.readInt16LE(i * 2); sum += v * v; } return Math.sqrt(sum / count); }
const measured = {};
if (!gameRoot) {
  console.log(JSON.stringify({ status: failures.length ? "FAIL" : "PASS_PARTIAL", checks, skipped: "No game directory supplied; real SD9 decode checks need --game-root or IIDX_GAME_ROOT", failures }, null, 2)); process.exit(failures.length ? 1 : 0);
}
for (const r of resources) if (!fs.existsSync(path.join(gameRoot, ...r.split("/")))) failures.push("game file missing: " + r);
for (const g of data.groups) {
  const r = g.resources[0]; const source = fs.readFileSync(path.join(gameRoot, ...r.path.split("/")));
  try { const d = decoder.decodeSd9(source); const seconds = d.frames / d.sampleRate; if (d.channels !== 2 || d.sampleRate !== 44100 || Math.abs(seconds - r.duration) > 0.001) failures.push(g.id + ": decoded format/duration does not match embedded metadata"); } catch (e) { failures.push(g.id + ": " + e.message); }
}
checks.realCandidatesDecoded = data.groups.length;
const gainLevels = [100, 50, 57, 30, 20, 10, 1, 99];
for (const [id, name, frames, ratio] of [["A13", "l2", 4090 * 244, 0.29931], ["A15", "l3", 3966 * 244, 0.29710]]) {
  const originalBytes = fs.readFileSync(path.join(gameRoot, "data", "sound", "system", "0", "syssd_bgm_default_" + name + ".sd9"));
  const original = decoder.decodeSd9(originalBytes), ref = referencePcm(originalBytes);
  const pcm = Buffer.from(original.pcm.buffer, original.pcm.byteOffset, original.pcm.byteLength);
  if (original.frames !== frames || original.blocks * 244 !== frames) failures.push(id + ": unexpected frame/block count");
  if (!pcm.equals(ref)) failures.push(id + ": in-page decoder PCM differs from FFmpeg");
  const wav = Buffer.from(decoder.pcmToWav(original.pcm, original.channels, original.sampleRate));
  if (wav.toString("ascii", 0, 4) !== "RIFF" || wav.toString("ascii", 8, 12) !== "WAVE" || wav.readUInt16LE(22) !== 2 || wav.readUInt32LE(24) !== 44100 || wav.readUInt16LE(34) !== 16 || wav.readUInt32LE(40) !== pcm.length) failures.push(id + ": generated PCM WAV header is invalid");
  const throughBrowserWav = spawnSync("ffmpeg", ["-v", "error", "-i", "pipe:0", "-f", "s16le", "pipe:1"], { input: wav, maxBuffer: 64 * 1024 * 1024 });
  if (throughBrowserWav.status !== 0 || !throughBrowserWav.stdout.equals(ref)) failures.push(id + ": FFmpeg could not round-trip the generated browser WAV");
  measured[id] = { channels: original.channels, sampleRate: original.sampleRate, frames: original.frames, pcmBytes: pcm.length, exactVsFfmpeg: true };
  for (const level of gainLevels) {
    let expected = ref;
    if (level !== 100) {
      const nativeFile = path.join(project, "build", "test_audio", name + "_" + level + ".sd9");
      if (!fs.existsSync(nativeFile)) { failures.push(id + ": missing native gain fixture " + level); continue; }
      expected = referencePcm(fs.readFileSync(nativeFile));
    }
    let got = null;
    try { got = decoder.decodeSd9(originalBytes, level); } catch (e) { failures.push(id + " gain " + level + ": browser decoder threw " + e.message); continue; }
    const gotPcm = Buffer.from(got.pcm.buffer, got.pcm.byteOffset, got.pcm.byteLength);
    if (got.volume !== level || !gotPcm.equals(expected)) failures.push(id + " gain " + level + ": browser PCM differs from the native plugin output");
  }
  measured[id].nativeGainParityLevels = gainLevels;
  for (const bad of [0, 101, 1.5, "30", NaN]) { let threw = false; try { decoder.decodeSd9(originalBytes, bad); } catch (e) { threw = true; } if (!threw) failures.push(id + ": decoder accepted invalid gain " + String(bad)); }
  const attenuated = path.join(project, "build", "test_audio", name + "_30.sd9");
  if (fs.existsSync(attenuated)) { const quiet = decoder.decodeSd9(originalBytes, 30); const got = rms(Buffer.from(quiet.pcm.buffer, quiet.pcm.byteOffset, quiet.pcm.byteLength)) / rms(ref); measured[id].attenuated30RmsRatio = Number(got.toFixed(5)); if (!(got > 0.28 && got < 0.32)) failures.push(id + ": browser attenuated RMS ratio out of range"); } else failures.push(id + ": missing attenuated fixture from core tests");
}

console.log(JSON.stringify({ status: failures.length ? "FAIL" : "PASS", checks, measured, failures }, null, 2));
if (failures.length) process.exit(1);
