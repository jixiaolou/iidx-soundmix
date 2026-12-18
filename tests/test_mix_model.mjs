// SPDX-License-Identifier: GPL-3.0-only
import fs from "node:fs";
import path from "node:path";
import vm from "node:vm";
import { fileURLToPath } from "node:url";

const project = path.dirname(path.dirname(fileURLToPath(import.meta.url)));
const failures = [];
const checks = {};
function check(ok, message) { if (!ok) failures.push(message); }
const html = fs.readFileSync(path.join(project, "tools", "audition.html"), "utf8");
const scripts = Array.from(html.matchAll(/<script([^>]*)>([\s\S]*?)<\/script>/g)).map(m => ({ attr: m[1].trim(), code: m[2] }));
const expectedScripts = ['id="iidx-adpcm-decoder"', 'id="iidx-mix-model"', 'id="iidx-tuner-app"', ""];
// Data is the third original script position; identify scripts explicitly below.
const decoderScript = scripts.find(s => s.attr === 'id="iidx-adpcm-decoder"');
const dataScript = scripts.find(s => s.attr === "" && s.code.includes("window.AUDITION_DATA ="));
const modelScript = scripts.find(s => s.attr === 'id="iidx-mix-model"');
const appScript = scripts.find(s => s.attr === 'id="iidx-tuner-app"');
check(scripts.length === 4 && scripts[0] === decoderScript && scripts[1] === dataScript && scripts[2] === modelScript && scripts[3] === appScript, "expected exactly four inline scripts: decoder, data, model, app");
for (const s of scripts) { try { new vm.Script(s.code); } catch (e) { failures.push("embedded script syntax: " + e.message); } }
const context = vm.createContext({ window: {} });
if (decoderScript && dataScript && modelScript) {
  vm.runInContext(decoderScript.code, context);
  vm.runInContext(dataScript.code, context);
  vm.runInContext(modelScript.code, context);
}
const model = context.IidxMixTuner;
const data = context.window.AUDITION_DATA;
if (!model || !data) { console.error(JSON.stringify({status:"FAIL", failures:["model or data did not load"]}, null, 2)); process.exit(1); }
const clone = value => JSON.parse(JSON.stringify(value));
const allResources = data.groups.flatMap(g => g.resources.map(r => ({ id: g.id, ...r })));
const pathOf = id => data.groups.find(g => g.id === id).resources[0].path;
const parseActive = text => {
  let section = ""; const entries = [];
  for (const line of text.split(/\r?\n/)) {
    const trimmed = line.trim(); if (!trimmed || trimmed.startsWith(";") || trimmed.startsWith("#")) continue;
    if (trimmed.startsWith("[")) { section = trimmed.slice(1, trimmed.indexOf("]")).toLowerCase(); continue; }
    if (section === "volumes") { const at = trimmed.indexOf("="); entries.push([trimmed.slice(0, at).trim(), Number(trimmed.slice(at + 1).trim())]); }
  }
  return entries;
};
const eq = (a, b) => JSON.stringify(a) === JSON.stringify(b);

const defaults = model.createDefaultState(data);
checks.defaults = { mode: defaults.mode, unifiedVolume: defaults.unifiedVolume, individualVolumeCount: Object.keys(defaults.individualVolumes).length };
check(defaults.mode === "individual" && defaults.unifiedVolume === 30, "default mode is individual with a preserved unified gain of 30");
check(Object.keys(defaults.individualVolumes).length === 27, "individual defaults cover all 27 resources");
for (const r of allResources) check(defaults.individualVolumes[r.path] === ((r.id === "A13" || r.id === "A15") ? 30 : 100), "unexpected default volume for " + r.id + " " + r.name);
check(model.bounds.min === 1 && model.bounds.max === 100 && model.bounds.unity === 100 && model.bounds.defaultUnified === 30, "bounds/default constants are wrong");
check(model.effectiveVolume(data, defaults, pathOf("A13")) === 30 && model.effectiveVolume(data, defaults, pathOf("A01")) === 100, "effective individual volumes are wrong");
const unifiedState = { mode: "unified", unifiedVolume: 57, individualVolumes: clone(defaults.individualVolumes) };
check(model.effectiveVolume(data, unifiedState, pathOf("A01")) === 57 && model.effectiveVolume(data, unifiedState, pathOf("A13")) === 57, "unified gain must override every individual value");
for (const bad of [0, 101, -1, 1.5, NaN, Infinity, null, "", "30.5"]) {
  for (const mode of ["unified", "individual"]) {
    const s = clone(defaults); s.mode = mode;
    if (mode === "unified") s.unifiedVolume = bad; else s.individualVolumes[pathOf("A01")] = bad;
    let threw = false; try { model.generateIni(data, s); } catch (e) { threw = !!e && (e.name === "RangeError" || e.name === "TypeError"); }
    check(threw, "invalid volume must be rejected in " + mode + ": " + String(bad));
  }
}
let badMode = false; try { model.effectiveVolume(data, { ...defaults, mode: "all" }, pathOf("A01")); } catch (e) { badMode = !!e && e.name === "RangeError"; }
check(badMode, "invalid mode must be rejected");

const defaultText = model.generateIni(data, defaults);
checks.defaultEntries = parseActive(defaultText);
check(eq(checks.defaultEntries, [[pathOf("A13"), 30], [pathOf("A15"), 30]]), "individual defaults must export only A13/A15 at 30, in data order");
check(defaultText.includes("\r\n") && !/(^|[^\r])\n/.test(defaultText), "generated INI must use CRLF consistently");
check(defaultText === model.generateIni(data, clone(defaults)), "generation must be deterministic");
check(defaultText.includes("[Volumes]\r\n") && defaultText.includes("Mode: individual / 单独") && defaultText.includes("Entries: 2 / 27"), "generated INI is missing its heading or count");
check(!/https?:|mailto:|[A-Za-z]:\\|RIFF|ID3|OggS/i.test(defaultText), "generated INI must not contain URLs, absolute paths, or audio payloads");

const tuned = clone(defaults);
tuned.individualVolumes[pathOf("A01")] = 57; tuned.individualVolumes[pathOf("A13")] = 99; tuned.individualVolumes[pathOf("A15")] = 100;
const aliasB05 = data.groups.find(g => g.id === "B05").resources[1].path; tuned.individualVolumes[aliasB05] = 1;
const tunedText = model.generateIni(data, tuned);
checks.tunedEntries = parseActive(tunedText);
check(eq(checks.tunedEntries, [[pathOf("A01"), 57], [pathOf("A13"), 99], [aliasB05, 1]]), "individual export must include only values below 100, including alias resources");
check(tunedText.includes("Mode: individual / 单独") && tunedText.includes("Entries: 3 / 27"), "tuned individual heading/count is wrong");
check(model.generateIni(data, tuned) === tunedText, "individual output is not deterministic");

const all100 = { mode: "individual", unifiedVolume: 30, individualVolumes: Object.fromEntries(allResources.map(r => [r.path, 100])) };
const emptyText = model.generateIni(data, all100);
checks.emptyEntries = parseActive(emptyText);
check(checks.emptyEntries.length === 0 && emptyText.includes("[Volumes]") && emptyText.includes("No overrides below 100%") && emptyText.includes("Entries: 0 / 27"), "empty individual config must still be valid and documented");

const unified30 = { mode: "unified", unifiedVolume: 30, individualVolumes: all100.individualVolumes };
const unified30Text = model.generateIni(data, unified30);
checks.unified30Entries = parseActive(unified30Text);
check(checks.unified30Entries.length === 27 && checks.unified30Entries.every(([p, v]) => allResources.some(r => r.path === p) && v === 30), "unified mode must export all 27 candidates at its gain");
check(unified30Text.includes("Mode: unified / 统一") && unified30Text.includes("Entries: 27 / 27"), "unified heading/count is wrong");
const unified100 = { ...unified30, unifiedVolume: 100 }; const unified100Text = model.generateIni(data, unified100);
checks.unified100Entries = parseActive(unified100Text);
check(checks.unified100Entries.length === 27 && checks.unified100Entries.every(([, v]) => v === 100), "unified 100 must still emit all 27 explicit entries");
check(eq(defaults, model.createDefaultState(data)), "generation must not mutate state");
const unifiedFromTuned = { mode: "unified", unifiedVolume: 57, individualVolumes: clone(tuned.individualVolumes) };
model.generateIni(data, unifiedFromTuned); unifiedFromTuned.mode = "individual";
const afterBack = unifiedFromTuned.individualVolumes;
checks.transition = { before: tuned.individualVolumes[pathOf("A01")], during: afterBack[pathOf("A01")], afterSwitchBack: afterBack[pathOf("A01")], aliasPreserved: afterBack[aliasB05], unityPreserved: afterBack[pathOf("A15")] };
check(checks.transition.before === 57 && checks.transition.aliasPreserved === 1 && checks.transition.unityPreserved === 100, "individual values must survive a unified-mode round trip");

const outDir = path.join(project, "build", "test_generated"); fs.mkdirSync(outDir, { recursive: true });
const fixtures = { "default.ini": defaultText, "tuned.ini": tunedText, "empty.ini": emptyText, "unified30.ini": unified30Text, "unified100.ini": unified100Text };
for (const [name, text] of Object.entries(fixtures)) fs.writeFileSync(path.join(outDir, name), text, "utf8");
checks.fixtures = Object.keys(fixtures);
checks.modelSizeBytes = Buffer.byteLength(modelScript ? modelScript.code : "", "utf8");
console.log(JSON.stringify({ status: failures.length ? "FAIL" : "PASS", checks, failures }, null, 2));
if (failures.length) process.exit(1);
