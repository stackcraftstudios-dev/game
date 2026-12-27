// Fully synthesized WebAudio: SFX + ambient BGM. No external assets.
let AC = null;
let bgmNodes = null;
let bgmOn = true;

export function resumeAudio() {
  if (!AC) {
    try { AC = new (window.AudioContext || window.webkitAudioContext)(); } catch (e) { return null; }
  }
  if (AC && AC.state === 'suspended') AC.resume();
  return AC;
}

const SFX_FREQ = {
  hit: 180, cast: 520, beam: 90, boom: 60, ult: 340, dash: 700,
  block: 240, tele: 900, roar: 70, slash: 1200, heal: 660, charge: 300, fire: 420,
};

export function sfx(type) {
  if (!resumeAudio()) return;
  const t = AC.currentTime;
  const o = AC.createOscillator();
  const g = AC.createGain();
  o.connect(g); g.connect(AC.destination);
  const f = SFX_FREQ[type] || 300;
  o.type = (type === 'beam' || type === 'roar') ? 'sawtooth' : 'square';
  o.frequency.setValueAtTime(f, t);
  o.frequency.exponentialRampToValueAtTime(Math.max(30, f * 0.25), t + 0.22);
  const vol = type === 'boom' || type === 'roar' || type === 'ult' ? 0.22 : 0.14;
  g.gain.setValueAtTime(vol, t);
  g.gain.exponentialRampToValueAtTime(0.001, t + 0.26);
  o.start(t); o.stop(t + 0.27);
}

export function startBGM() {
  if (!resumeAudio() || bgmNodes) return;
  const o = AC.createOscillator();
  const g = AC.createGain();
  const l = AC.createOscillator();
  const lg = AC.createGain();
  o.type = 'triangle'; o.frequency.value = 110;
  l.type = 'sine'; l.frequency.value = 165;
  g.gain.value = 0.035; lg.gain.value = 0.02;
  o.connect(g); l.connect(lg);
  g.connect(AC.destination); lg.connect(AC.destination);
  // slow LFO on the lead for an ambient swell
  const lfo = AC.createOscillator(); const lfoG = AC.createGain();
  lfo.frequency.value = 0.08; lfoG.gain.value = 8; lfo.connect(lfoG); lfoG.connect(l.frequency);
  o.start(); l.start(); lfo.start();
  bgmNodes = { o, l, g, lg, lfo };
}

export function stopBGM() {
  if (!bgmNodes) return;
  try { bgmNodes.o.stop(); bgmNodes.l.stop(); bgmNodes.lfo.stop(); } catch (e) {}
  bgmNodes = null;
}

export function setBgmOn(on) {
  bgmOn = on;
  if (on) startBGM(); else stopBGM();
}
export function isBgmOn() { return bgmOn; }
