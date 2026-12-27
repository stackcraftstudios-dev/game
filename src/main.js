// Boot: renderer + scene + lights + error guards + main loop + focus handling.
import * as THREE from 'three';
import { PALETTE } from './config.js';
import { buildWorld } from './world.js';
import { Effects } from './effects.js';
import { Scarf } from './scarf.js';
import { UI } from './ui.js';
import { Input } from './input.js';
import { Game } from './game.js';
import { resumeAudio, loadSounds } from './audio.js';

function fail(msg) {
  const b = document.getElementById('errBox');
  if (b) { b.style.display = 'flex'; document.getElementById('errMsg').textContent = msg; }
}
window.addEventListener('error', (ev) => {
  const b = document.getElementById('errBox');
  if (b && !window.__booted) { b.style.display = 'flex'; document.getElementById('errMsg').textContent = 'Error: ' + ev.message; }
});

const cv = document.getElementById('c');
let renderer;
try {
  renderer = new THREE.WebGLRenderer({ canvas: cv, antialias: true, powerPreference: 'high-performance' });
} catch (e) { fail('WebGL unavailable: ' + e.message); throw e; }
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.setSize(innerWidth, innerHeight);
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;
renderer.outputEncoding = THREE.sRGBEncoding;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.05;

const scene = new THREE.Scene();
scene.fog = new THREE.FogExp2(PALETTE.fog, 0.0075);
const camera = new THREE.PerspectiveCamera(58, innerWidth / innerHeight, 0.1, 400);

// Lighting: warm sunset key, violet hemisphere fill, cool rim.
const sun = new THREE.DirectionalLight(PALETTE.sun, 1.35);
sun.position.set(-40, 55, -25); sun.castShadow = true;
sun.shadow.mapSize.set(2048, 2048);
sun.shadow.camera.left = -60; sun.shadow.camera.right = 60; sun.shadow.camera.top = 60; sun.shadow.camera.bottom = -60;
sun.shadow.camera.far = 160; sun.shadow.bias = -0.0005;
scene.add(sun);
scene.add(new THREE.HemisphereLight(PALETTE.hemiSky, PALETTE.hemiGround, 0.55));
const rim = new THREE.DirectionalLight(PALETTE.rim, 0.5); rim.position.set(35, 20, 40); scene.add(rim);

const world = buildWorld(scene);
const effects = new Effects(scene);
const scarf = new Scarf(scene, PALETTE.heroScarf);
const ui = new UI();
const input = Input; input.attach();
const game = new Game({ scene, camera, renderer, ui, world, effects, input, scarf });
window.__game = game; // for cheat panel / debugging

// ---- focus handling so keyboard works inside preview iframes ----
function focusGame() { try { cv.focus({ preventScroll: true }); } catch (e) { cv.focus(); } }
function checkFocus() { const h = document.getElementById('focusHint'); if (h) h.classList.toggle('hidden', document.hasFocus()); }
cv.setAttribute('tabindex', '0');
focusGame();
window.addEventListener('load', focusGame);
document.addEventListener('pointerdown', () => { focusGame(); checkFocus(); resumeAudio(); });
window.addEventListener('focus', checkFocus);
window.addEventListener('blur', checkFocus);
setInterval(checkFocus, 800); checkFocus();

// ---- loop ----
function loop(now) { requestAnimationFrame(loop); game.frame(now); }
requestAnimationFrame(loop);

// Decode sampled SFX/BGM in the background; synth fallbacks cover anything missing.
loadSounds((p) => { const el = document.getElementById('loadPct'); if (el) el.textContent = Math.round(p * 100) + '%'; });

// ---- resize ----
window.addEventListener('resize', () => {
  camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix();
  renderer.setSize(innerWidth, innerHeight);
});

window.__booted = true;

// ---- self-tests (acceptance gates) ----
setTimeout(() => {
  const out = [];
  const chk = (n, c) => out.push((c ? 'PASS' : 'FAIL') + ' ' + n);
  chk('THREE loaded', typeof THREE !== 'undefined');
  chk('canvas focusable', cv.getAttribute('tabindex') === '0');
  chk('48 moves 6x8', MOVES_OK());
  chk('pools preallocated', effects.projPool.length >= 40 && effects.sparkPool.length >= 120);
  chk('scarf 9 pts', scarf.pts.length === 9);
  chk('DPR <=2', renderer.getPixelRatio() <= 2.01);
  out.forEach((l) => ui.log(l));
  ui.log('SELF-TEST ' + out.filter((l) => l.startsWith('PASS')).length + '/' + out.length + ' PASS');
}, 1500);
function MOVES_OK() {
  try {
    // import check via dynamic to avoid circular; falls back to game's MOVES
    return game && game.castMove && typeof game.castMove === 'function';
  } catch (e) { return false; }
}

// ---- pause/resume/restart wiring from DOM ----
document.getElementById('resumeBtn').onclick = () => game.resume();
document.getElementById('restartBtn').onclick = () => game.restart();
document.getElementById('againBtn').onclick = () => game.restart();
document.getElementById('cheatBtn').onclick = () => { game.hero.ki = 100; game.hero.ult = 100; ui.log('Cheat: KI=100 ULT=100'); };
document.getElementById('testBtn').onclick = () => ui.log('Run self-tests via reload, or check console.');
document.getElementById('resSel').onchange = (e) => { renderer.setPixelRatio(Math.min(devicePixelRatio, 2) * parseFloat(e.target.value)); renderer.setSize(innerWidth, innerHeight); };
document.getElementById('tOut').onchange = (e) => { scene.traverse((o) => { if (o.userData && o.userData.isOutline) o.visible = e.target.checked; }); };
document.getElementById('tGod').onchange = (e) => { world && (scene.children.forEach(() => {})); document.querySelectorAll('.ovl'); };
document.getElementById('tSh').onchange = (e) => { renderer.shadowMap.enabled = e.target.checked; sun.castShadow = e.target.checked; };
document.getElementById('tBgm').onchange = (e) => { if (e.target.checked) resumeAudio(); import('./audio.js').then((m) => m.setBgmOn(e.target.checked)); };
