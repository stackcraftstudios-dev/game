// WebAudio: sampled SFX + a looping BGM bed (from assets/audio/*.wav), with a
// fully synthesized fallback for every sound if the samples cannot be loaded.
import { assetURL } from './util.js';

let AC = null;
let bgmNodes = null;
let bgmOn = true;
const BUF = {};          // name -> AudioBuffer
let samplesReady = false;

export function resumeAudio() {
  if (!AC) {
    try { AC = new (window.AudioContext || window.webkitAudioContext)(); } catch (e) { return null; }
  }
  if (AC && AC.state === 'suspended') AC.resume();
  return AC;
}

const SFX_NAMES = ['hit', 'slash', 'boom', 'cast', 'beam', 'block', 'dash', 'tele', 'roar', 'ult', 'heal', 'charge', 'fire'];
const SFX_GAIN = { boom: 0.8, roar: 0.8, ult: 0.85, beam: 0.7 };

// Decode every sound once at startup. Works with embedded data URIs (file://) and with http.
async function decodeOne(ctx, rel) {
  const url = assetURL(rel);
  let ab;
  if (url.startsWith('data:')) {
    const b64 = url.slice(url.indexOf(',') + 1);
    const bin = atob(b64);
    const bytes = new Uint8Array(bin.length);
    for (let i = 0; i < bin.length; i++) bytes[i] = bin.charCodeAt(i);
    ab = bytes.buffer;
  } else {
    const r = await fetch(url);
    if (!r.ok) throw new Error('HTTP ' + r.status + ' for ' + url);
    ab = await r.arrayBuffer();
  }
  return ctx.decodeAudioData(ab);
}

// Call once at boot. Never throws; missing samples simply mean the synth fallback is used.
export async function loadSounds(onProgress) {
  const ctx = resumeAudio();
  if (!ctx) return false;
  const names = SFX_NAMES.map((n) => 'audio/' + n + '.wav').concat(['audio/bgm_loop.wav']);
  let done = 0;
  await Promise.all(names.map(async (rel) => {
    try {
      const buf = await decodeOne(ctx, rel);
      BUF[rel.slice(6, -4)] = buf;
    } catch (e) {
      console.warn('[audio] sample unavailable, using synth:', rel, e && e.message);
    }
    done++; if (onProgress) onProgress(done / names.length);
  }));
  samplesReady = !!BUF.bgm_loop || SFX_NAMES.some((n) => BUF[n]);
  // If BGM was requested before the samples finished decoding, swap synth -> sample now.
  if (bgmOn && BUF.bgm_loop && bgmNodes && bgmNodes.synth) { stopBGM(); startBGM(); }
  return samplesReady;
}

const SFX_FREQ = {
  hit: 180, cast: 520, beam: 90, boom: 60, ult: 340, dash: 700,
  block: 240, tele: 900, roar: 70, slash: 1200, heal: 660, charge: 300, fire: 420,
};

export function sfx(type) {
  if (!resumeAudio()) return;
  const t = AC.currentTime;
  if (BUF[type]) {
    const src = AC.createBufferSource();
    const g = AC.createGain();
    src.buffer = BUF[type];
    src.playbackRate.value = 0.97 + Math.random() * 0.06; // slight variation so repeats don't sound identical
    g.gain.value = SFX_GAIN[type] || 0.6;
    src.connect(g); g.connect(AC.destination);
    src.start(t);
    return;
  }
  // ---- synth fallback ----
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
  if (BUF.bgm_loop) {
    const src = AC.createBufferSource();
    const g = AC.createGain();
    src.buffer = BUF.bgm_loop;
    src.loop = true;
    g.gain.value = 0.35;
    src.connect(g); g.connect(AC.destination);
    src.start();
    bgmNodes = { src, g, synth: false };
    return;
  }
  // ---- synth fallback: slow ambient pad ----
  const o = AC.createOscillator();
  const g = AC.createGain();
  const l = AC.createOscillator();
  const lg = AC.createGain();
  o.type = 'triangle'; o.frequency.value = 110;
  l.type = 'sine'; l.frequency.value = 165;
  g.gain.value = 0.035; lg.gain.value = 0.02;
  o.connect(g); l.connect(lg);
  g.connect(AC.destination); lg.connect(AC.destination);
  const lfo = AC.createOscillator(); const lfoG = AC.createGain();
  lfo.frequency.value = 0.08; lfoG.gain.value = 8; lfo.connect(lfoG); lfoG.connect(l.frequency);
  o.start(); l.start(); lfo.start();
  bgmNodes = { o, l, g, lg, lfo, synth: true };
}

export function stopBGM() {
  if (!bgmNodes) return;
  try {
    if (bgmNodes.synth) { bgmNodes.o.stop(); bgmNodes.l.stop(); bgmNodes.lfo.stop(); }
    else { bgmNodes.src.stop(); }
  } catch (e) {}
  bgmNodes = null;
}

export function setBgmOn(on) {
  bgmOn = on;
  if (on) startBGM(); else stopBGM();
}
export function isBgmOn() { return bgmOn; }
export function soundsLoaded() { return samplesReady; }
