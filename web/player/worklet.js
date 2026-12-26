// SPDX-License-Identifier: GPL-3.0-only
// BB37 on the browser's audio thread, so that drawing the page cannot interrupt the sound.
import { Session } from "./engine.js";

registerProcessor("bb37", class extends AudioWorkletProcessor {
  constructor() {
    super();
    const session = this.session = new Session((news, move) => this.port.postMessage(news, move));
    this.port.onmessage = (e) => session.take(e.data);
  }
  process(inputs, [[left, right]]) {
    this.session.render(left, right);
    return true;
  }
});
