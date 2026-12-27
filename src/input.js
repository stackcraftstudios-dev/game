// Keyboard + focus input. Tracks held keys and edge-triggered presses,
// and exposes a key history for chord detection (e.g. Z,Z->X).
export const Input = {
  keys: {},
  justPressed: {},
  history: [],
  _downCb: null,
  attach() {
    window.addEventListener('keydown', (ev) => {
      const k = ev.key.toUpperCase();
      if ([' ', 'ARROWUP', 'ARROWLEFT', 'ARROWRIGHT', 'ARROWDOWN'].includes(k)) ev.preventDefault();
      if (!this.keys[k]) this.justPressed[k] = true;
      this.keys[k] = true;
      if (this._downCb) this._downCb(k, ev);
      if (k === '`') ev.preventDefault();
    });
    window.addEventListener('keyup', (ev) => { this.keys[ev.key.toUpperCase()] = false; });
  },
  onKeyDown(cb) { this._downCb = cb; },
  pressed(k) { return !!this.justPressed[k]; },
  held(k) { return !!this.keys[k]; },
  clearFrame() { this.justPressed = {}; },
  // count how many times `seq` was pressed within `window` seconds (for chords)
  recentCount(seq, windowSec, now) {
    let c = 0;
    for (let i = this.history.length - 1; i >= 0; i--) {
      if (now - this.history[i].t > windowSec) break;
      if (this.history[i].k === seq) c++;
    }
    return c;
  },
  pushHistory(k, now) {
    this.history.push({ k, t: now });
    if (this.history.length > 10) this.history.shift();
  },
};
