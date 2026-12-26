// SPDX-License-Identifier: GPL-3.0-only
// BB37 in the browser: runs the firmware (web/device/bb37_web.c) a millisecond at a time. The audio thread and the
// checks in Node use this same file.

const HOLD_MS = 24;       // a control stays as it was put for at least this long, as a finger leaves it
const SECTOR = 4096;

export class Instrument {
  static async start(wasm, { flash = null, sectors = null, master = 640, faders = null } = {}) {
    const it = new Instrument();
    let x = null;
    const env = {
      web_yield() {
        if (x.asyncify_get_state() === 2) x.asyncify_stop_rewind();
        else x.asyncify_start_unwind(it.place);
      },
    };
    const made = await WebAssembly.instantiate(wasm, { env });
    it.x = x = (made.instance ?? made).exports;
    it.bytes = new Uint8Array(x.memory.buffer);
    it.place = x.web_place_at();
    it.lo = x.web_library_lo();
    it.hi = x.web_library_hi();
    x.web_flash_erase();
    const chip = x.web_flash();
    for (const [at, data] of flash ?? []) it.bytes.set(data, chip + at);
    for (const [at, data] of Object.entries(sectors ?? {}))
      if (+at >= it.lo && +at + SECTOR <= it.hi && +at % SECTOR === 0 && data.length === SECTOR) it.bytes.set(data, chip + +at);
    x.web_master?.(master);
    faders?.forEach((value, i) => x.web_fader?.(i, value));
    it.saves = x.web_flash_count();
    it.queue = [];
    it.last = new Map();
    x.web_main();                 // power on: up to the first pass of the main loop
    x.asyncify_stop_unwind();
    return it;
  }

  // ["button", id, down] ["key", n, velocity] ["pad", n, velocity] ["knob", id, clicks] ["master", v] ["fader", n, v]
  // ["wheel", n, v] ["midi_in", status, a, b] ["midi_cable", in]
  put(...event) { this.queue.push(event); }

  millisecond() {
    const now = this.x.web_now();
    while (this.queue.length) {
      const [kind, ...values] = this.queue[0];
      if (kind === "button" || kind === "key" || kind === "pad") {
        const name = kind + values[0], before = this.last.get(name);
        if (before !== undefined && now - before < HOLD_MS) break;
        this.last.set(name, now);
      }
      this.queue.shift();
      this.x["web_" + kind]?.(...values);
    }
    this.x.web_ms();
    this.x.asyncify_start_rewind(this.place);
    this.x.web_main();
    this.x.asyncify_stop_unwind();
  }

  // the next `frames` samples: [left, right]
  render(frames) {
    while (this.x.web_ready() < frames) this.millisecond();
    const at = this.x.web_take(frames);
    return [new Float32Array(this.x.memory.buffer, at, frames), new Float32Array(this.x.memory.buffer, at + 4096, frames)];
  }

  // RGB565, high byte first, 240 x 240
  screen() { return new Uint16Array(this.x.memory.buffer, this.x.web_screen_pixels(), 240 * 240); }

  // the SMK-37's sixteen pad colours, 0xRRGGBB
  pads() {
    if (!this.x.web_pads) return null;
    return Array.from(new Uint32Array(this.x.memory.buffer, this.x.web_pads(), 16), (c) => (c & 0xff00) << 8 | c >> 8 & 0xff00 | c & 0xff);
  }

  // the library as saved: {offset: the sector's bytes}, erased sectors left out
  library() {
    const kept = {}, chip = this.x.web_flash();
    for (let at = this.lo; at < this.hi; at += SECTOR) {
      const sector = this.bytes.slice(chip + at, chip + at + SECTOR);
      if (sector.some((b) => b !== 255)) kept[at] = sector;
    }
    return kept;
  }
}

// One player: the instrument and what the page hears back from it. It runs on the audio thread (worklet.js), or on the
// page where the browser has no audio thread to give.
export class Session {
  constructor(post) {
    this.post = post;
    this.it = null;
    this.due = 0;
    this.loads = 0;
  }

  async take(m) {
    if (m.type === "load") {
      const load = ++this.loads;
      this.it = null;
      try {
        const it = await Instrument.start(m.wasm, m);
        if (load !== this.loads) return;
        this.it = it;
        this.shown = this.lights = this.colours = null;
        this.due = 0;
        this.post({ type: "ready", build: it.x.web_build() });
      } catch (error) {
        this.post({ type: "error", message: String(error?.message ?? error) });
      }
    } else if (m.type === "put") this.it?.put(...m.event);
  }

  render(left, right) {
    const frames = left.length;
    if (!this.it) { left.fill(0); right.fill(0); return; }
    try {
      const [l, r] = this.it.render(frames);
      left.set(l);
      right.set(r);
      if ((this.due -= frames) <= 0) {
        this.due = 1470;                    // thirty pictures a second
        this.publish();
      }
    } catch (error) {                       // a trap leaves the module unusable: stop there and say so
      this.it = null;
      left.fill(0);
      right.fill(0);
      this.post({ type: "error", message: String(error?.message ?? error) });
    }
  }

  publish() {
    const { it } = this, news = { type: "frame" }, move = [];
    while (it.x.web_midi_out());            // the page has no MIDI output
    const shown = it.x.web_screen_count(), lights = it.x.web_lights(), colours = it.pads()?.join() ?? null;
    if (shown !== this.shown) { news.screen = it.screen().slice(); move.push(news.screen.buffer); }
    if (lights !== this.lights) news.lights = lights;
    if (colours !== this.colours) news.pads = it.pads();
    Object.assign(this, { shown, lights, colours });
    if (it.x.web_flash_count() !== it.saves) {
      it.saves = it.x.web_flash_count();
      news.library = it.library();
    }
    if (Object.keys(news).length > 1) this.post(news, move);
  }
}
