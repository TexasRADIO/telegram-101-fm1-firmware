// SPDX-License-Identifier: GPL-3.0-only
// The browser player without a browser: starts it, plays it, saves a sound and turns it off and on.
//   node tests/browser_player.mjs OUT/player        (OUT as given to tools/build_browser.py)
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

const dir = resolve(process.argv[2] ?? "build/browser/player"), read = (name) => readFileSync(`${dir}/${name}`);
const { Instrument } = await import(pathToFileURL(`${dir}/engine.js`));
const config = JSON.parse(/id="config">(.*?)</.exec(read("index.html").toString())[1]);
const smk = config.model === "smk37", wasm = await WebAssembly.compile(read("bb37.wasm"));
const pool = config.flash && read(config.flash.file);
const flash = config.flash?.places.map(([at, from, size]) => [at, pool.subarray(from, from + size)]);

const start = (sectors) => Instrument.start(wasm, { flash, sectors });
function run(it, ms) {                                    // the loudest sample on the way
  it.x.web_peak();
  for (let left = ms * 44.1; left > 0; left -= 128) it.render(128);
  assert.equal(it.x.web_fault(), 0, "the audio interrupt faulted");
  return it.x.web_peak();
}
const tap = (it, kind, n, ms = 60) => { it.put(kind, n, 100); run(it, ms); it.put(kind, n, 0); run(it, 70); };
const button = smk ? { play: 16, rec: 17, library: 12 } : { play: 12, rec: 13, library: 9 };

let it = await start();
assert.equal(it.x.web_build(), config.build);
assert.equal(run(it, 1000), 0, "it should be silent until it is played");
assert.ok(it.screen().some((v) => v), "the screen is blank");
for (let key = 0; key < (smk ? 37 : 27); key++) {
  it.put("key", key, 100);
  assert.ok(run(it, 120) > 0.05, `key ${key} makes no sound`);
  it.put("key", key, 0);
  run(it, 40);
}
run(it, 3000);
assert.ok(run(it, 500) < 0.02, "a note is stuck");
tap(it, "button", button.play);
assert.ok(run(it, 2000) > 0.05, "PLAY makes no sound");
assert.equal(it.x.web_lights() >> button.play & 1, 1, "PLAY is not lit");
tap(it, "button", button.play);
run(it, 2500);

it.put("knob", smk ? 1 : 2, 4);                           // change the sound, then save it on the third place
run(it, 1600);
tap(it, "button", button.library);
tap(it, "button", button.rec);
if (smk) tap(it, "pad", 2); else tap(it, "key", 4);       // the third white key
const before = it.x.web_flash_count();
tap(it, "button", button.rec);
run(it, 900);
assert.ok(it.x.web_flash_count() > before, "saving wrote nothing");
const kept = it.library();
assert.ok(Object.keys(kept).length, "nothing was kept");
const again = await start(kept);
run(again, 1000);
assert.deepEqual(again.library(), kept, "the saves changed over a restart");
console.log(`BB37 ${config.model} build ${config.build}: ${Object.keys(kept).length} sectors kept. PASS`);
