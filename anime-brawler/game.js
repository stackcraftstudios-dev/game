/* =====================================================================
   SHONEN OVERDRIVE — anime arena brawler (browser, Three.js r158)
   Six legendary styles · cel-shade + outlines · god rays · physics chunks
   All assets procedural. No network, no build step.
   ===================================================================== */
'use strict';

/* ---------- boot guards: never fail silently ---------- */
(function () {
  function showFatal(msg) {
    const d = document.createElement('div');
    d.style.cssText = 'position:absolute;inset:0;display:flex;align-items:center;justify-content:center;' +
      'color:#fca5a5;background:rgba(11,11,20,.94);z-index:99;font:600 15px sans-serif;text-align:center;padding:24px;white-space:pre-wrap;';
    d.textContent = msg;
    document.body.appendChild(d);
  }
  if (typeof THREE === 'undefined') {
    showFatal('Three.js failed to load.\nServe this folder with any static server (python -m http.server 8080)\nand reload the page.');
    throw new Error('THREE missing');
  }
  window.addEventListener('error', (e) => {
    if (document.querySelector('div[style*="z-index:99"]')) return;
    showFatal('Game error: ' + (e.message || 'unknown') + '\n(line ' + (e.lineno || '?') + ')\nPress F12 for details.');
  });
})();

// ---------------------------------------------------------------- utils
const U = {
  clamp: (v, a, b) => Math.max(a, Math.min(b, v)),
  lerp: (a, b, t) => a + (b - a) * t,
  rand: (a, b) => a + Math.random() * (b - a),
  dist2d: (ax, az, bx, bz) => Math.hypot(ax - bx, az - bz),
  angLerp: (a, b, t) => {
    let d = (b - a) % (Math.PI * 2);
    if (d > Math.PI) d -= Math.PI * 2;
    if (d < -Math.PI) d += Math.PI * 2;
    return a + d * t;
  },
  el: (id) => document.getElementById(id),
};

const $ = {
  state: 'title',          // title | intro | fight | paused | over
  time: 0, wave: 0, score: 0, combo: 0, comboT: 0,
  quality: { scale: 1, outlines: true, rays: true, shadows: true, bgm: true },
  camYaw: 0, shake: 0, hitFlash: U.el('hitFlash'),
};

// ---------------------------------------------------------------- audio
const AU = {
  ctx: null, master: null, bgmTimer: null, step: 0,
  ensure() {
    if (this.ctx) return;
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return;
    this.ctx = new AC();
    this.master = this.ctx.createGain();
    this.master.gain.value = 0.5;
    this.master.connect(this.ctx.destination);
  },
  tone(freq, dur, type, vol, slide) {
    if (!this.ctx) return;
    const t = this.ctx.currentTime;
    const o = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    o.type = type || 'sine';
    o.frequency.setValueAtTime(freq, t);
    if (slide) o.frequency.exponentialRampToValueAtTime(Math.max(30, slide), t + dur);
    g.gain.setValueAtTime(vol || 0.2, t);
    g.gain.exponentialRampToValueAtTime(0.001, t + dur);
    o.connect(g); g.connect(this.master);
    o.start(t); o.stop(t + dur + 0.02);
  },
  noise(dur, vol, hp) {
    if (!this.ctx) return;
    const t = this.ctx.currentTime;
    const n = Math.floor(this.ctx.sampleRate * dur);
    const buf = this.ctx.createBuffer(1, n, this.ctx.sampleRate);
    const d = buf.getChannelData(0);
    for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * (1 - i / n);
    const src = this.ctx.createBufferSource();
    src.buffer = buf;
    const g = this.ctx.createGain(); g.gain.value = vol || 0.25;
    const f = this.ctx.createBiquadFilter();
    f.type = hp ? 'highpass' : 'lowpass'; f.frequency.value = hp ? 2400 : 900;
    src.connect(f); f.connect(g); g.connect(this.master);
    src.start(t);
  },
  hit()    { this.noise(0.09, 0.3, true); this.tone(160, 0.08, 'square', 0.12, 60); },
  slash()  { this.noise(0.16, 0.22, true); },
  boom()   { this.tone(70, 0.5, 'sine', 0.5, 30); this.noise(0.4, 0.4); },
  charge(p){ this.tone(220 + p * 500, 0.12, 'sawtooth', 0.05, 220 + p * 700); },
  beam()   { this.tone(90, 0.7, 'sawtooth', 0.28, 60); this.noise(0.7, 0.18); },
  ui()     { this.tone(660, 0.07, 'square', 0.12); },
  bgm(on) {
    if (this.bgmTimer) { clearInterval(this.bgmTimer); this.bgmTimer = null; }
    if (!on || !this.ctx) return;
    const notes = [220, 261.6, 293.7, 329.6, 392];
    this.bgmTimer = setInterval(() => {
      if ($.state !== 'fight' && $.state !== 'intro') return;
      this.step++;
      if (this.step % 4 === 0) this.tone(55, 0.22, 'sine', 0.3, 40);              // kick
      if (this.step % 8 === 4) this.noise(0.05, 0.08, true);                      // hat
      if (this.step % 2 === 0) this.tone(notes[(this.step / 2) % 5] * 2, 0.16, 'triangle', 0.05);
      if (this.step % 16 === 12) this.tone(notes[Math.floor(Math.random() * 5)] * 3, 0.1, 'sine', 0.04);
    }, 260);
  },
};

// ---------------------------------------------------------------- renderer
const canvas = U.el('gl');
const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' });
renderer.outputColorSpace = THREE.SRGBColorSpace;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.05;
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;

const scene = new THREE.Scene();
scene.fog = new THREE.FogExp2(0x2b1b3d, 0.0075);

const camera = new THREE.PerspectiveCamera(58, innerWidth / innerHeight, 0.1, 400);
camera.position.set(0, 26, 46);

function applySize() {
  const pr = Math.min(devicePixelRatio || 1, 2) * $.quality.scale;
  renderer.setPixelRatio(pr);
  renderer.setSize(innerWidth, innerHeight, false);
  camera.aspect = innerWidth / innerHeight;
  camera.updateProjectionMatrix();
}
applySize();
addEventListener('resize', applySize);

// ---------------------------------------------------------------- lights
const sun = new THREE.DirectionalLight(0xffc37a, 2.6);
sun.position.set(-38, 22, -30);
sun.castShadow = true;
sun.shadow.mapSize.set(2048, 2048);
sun.shadow.camera.left = sun.shadow.camera.bottom = -48;
sun.shadow.camera.right = sun.shadow.camera.top = 48;
sun.shadow.camera.far = 140;
sun.shadow.bias = -0.0006;
scene.add(sun);
scene.add(new THREE.HemisphereLight(0x8a7bff, 0x2b1b3d, 0.75));
const rim = new THREE.DirectionalLight(0x6d5bff, 0.7);
rim.position.set(30, 14, 40);
scene.add(rim);

// ---------------------------------------------------------------- textures
function makeCanvas(w, h, draw) {
  const c = document.createElement('canvas');
  c.width = w; c.height = h;
  draw(c.getContext('2d'), w, h);
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  return t;
}

const TEX = {};
TEX.ground = makeCanvas(1024, 1024, (g) => {
  g.fillStyle = '#3a3644'; g.fillRect(0, 0, 1024, 1024);
  for (let i = 0; i < 2600; i++) {                       // asphalt grain
    g.fillStyle = `rgba(${90 + Math.random() * 50 | 0},${85 + Math.random() * 45 | 0},${95 + Math.random() * 55 | 0},0.16)`;
    g.fillRect(Math.random() * 1024, Math.random() * 1024, 2 + Math.random() * 3, 2 + Math.random() * 3);
  }
  for (let i = 0; i < 14; i++) {                         // cracks
    g.strokeStyle = 'rgba(20,16,28,0.5)'; g.lineWidth = 1.5;
    g.beginPath();
    let x = Math.random() * 1024, y = Math.random() * 1024;
    g.moveTo(x, y);
    for (let s = 0; s < 6; s++) { x += Math.random() * 90 - 45; y += Math.random() * 90 - 45; g.lineTo(x, y); }
    g.stroke();
  }
  g.fillStyle = 'rgba(235,230,210,0.85)';                // crosswalk stripes
  for (let i = 0; i < 6; i++) g.fillRect(300 + i * 70, 380, 44, 264);
  g.fillStyle = 'rgba(240,200,60,0.7)';                  // center lines
  for (let y = 0; y < 1024; y += 90) g.fillRect(508, y, 8, 46);
});
TEX.ground.wrapS = TEX.ground.wrapT = THREE.RepeatWrapping;
TEX.ground.repeat.set(5, 5);

TEX.building = makeCanvas(512, 512, (g) => {
  g.fillStyle = '#241f30'; g.fillRect(0, 0, 512, 512);
  for (let y = 0; y < 8; y++) for (let x = 0; x < 6; x++) {
    const lit = Math.random() < 0.35;
    g.fillStyle = lit ? (Math.random() < 0.5 ? '#ffd27a' : '#7ab8ff') : '#141020';
    g.globalAlpha = lit ? 0.9 : 1;
    g.fillRect(28 + x * 78, 26 + y * 58, 50, 34);
  }
  g.globalAlpha = 1;
});
TEX.building.wrapS = TEX.building.wrapT = THREE.RepeatWrapping;

TEX.rays = makeCanvas(256, 512, (g) => {
  const grad = g.createLinearGradient(0, 0, 0, 512);
  grad.addColorStop(0, 'rgba(255,214,150,0.5)');
  grad.addColorStop(1, 'rgba(255,214,150,0)');
  g.fillStyle = grad;
  for (let i = 0; i < 9; i++) {
    const x = Math.random() * 256, w = 8 + Math.random() * 30;
    g.globalAlpha = 0.25 + Math.random() * 0.4;
    g.beginPath();
    g.moveTo(x, 0); g.lineTo(x + w, 0); g.lineTo(x + w * 2.2 + 40, 512); g.lineTo(x + 40, 512);
    g.closePath(); g.fill();
  }
});
TEX.glow = makeCanvas(128, 128, (g) => {
  const r = g.createRadialGradient(64, 64, 4, 64, 64, 62);
  r.addColorStop(0, 'rgba(255,255,255,1)');
  r.addColorStop(0.4, 'rgba(255,255,255,0.35)');
  r.addColorStop(1, 'rgba(255,255,255,0)');
  g.fillStyle = r; g.fillRect(0, 0, 128, 128);
});
TEX.cloud = makeCanvas(256, 128, (g) => {
  for (let i = 0; i < 16; i++) {
    const r = g.createRadialGradient(40 + Math.random() * 176, 40 + Math.random() * 48, 4, 40 + Math.random() * 176, 40 + Math.random() * 48, 26 + Math.random() * 30);
    r.addColorStop(0, 'rgba(255,190,160,0.5)');
    r.addColorStop(1, 'rgba(255,190,160,0)');
    g.fillStyle = r; g.fillRect(0, 0, 256, 128);
  }
});

// ---------------------------------------------------------------- toon + outlines
const ramp = new THREE.DataTexture(new Uint8Array([70, 150, 255]), 3, 1, THREE.RedFormat);
ramp.needsUpdate = true;
ramp.minFilter = ramp.magFilter = THREE.NearestFilter;

const outlineMeshes = [];
function toon(color, opts) {
  const m = new THREE.MeshToonMaterial(Object.assign({ color, gradientMap: ramp }, opts || {}));
  return m;
}
function addOutline(mesh, scale) {
  const o = new THREE.Mesh(mesh.geometry, new THREE.MeshBasicMaterial({ color: 0x0b0a12, side: THREE.BackSide }));
  o.scale.setScalar(scale || 1.07);
  mesh.add(o);
  outlineMeshes.push(o);
  return o;
}

// ---------------------------------------------------------------- environment
const ground = new THREE.Mesh(
  new THREE.CircleGeometry(52, 48),
  toon(0xffffff, { map: TEX.ground })
);
ground.rotation.x = -Math.PI / 2;
ground.receiveShadow = true;
scene.add(ground);

const buildings = [];
for (let i = 0; i < 16; i++) {
  const a = (i / 16) * Math.PI * 2 + 0.2;
  const r = U.rand(62, 78);
  const h = U.rand(12, 30);
  const w = U.rand(8, 14);
  const b = new THREE.Mesh(new THREE.BoxGeometry(w, h, w), toon(0xffffff, { map: TEX.building }));
  const bt = b.material.map;
  bt.repeat.set(1, Math.max(1, Math.round(h / 8)));
  b.position.set(Math.sin(a) * r, h / 2, Math.cos(a) * r);
  b.rotation.y = -a;
  scene.add(b);
  addOutline(b, 1.03);
  buildings.push(b);
}

function cherryTree(x, z, s) {
  const g = new THREE.Group();
  const trunk = new THREE.Mesh(new THREE.CylinderGeometry(0.22 * s, 0.34 * s, 2.6 * s, 6), toon(0x5a3a2e));
  trunk.position.y = 1.3 * s; trunk.castShadow = true;
  g.add(trunk); addOutline(trunk, 1.1);
  for (let i = 0; i < 3; i++) {
    const puff = new THREE.Mesh(new THREE.IcosahedronGeometry(U.rand(0.8, 1.25) * s, 1), toon(0xffb7d5));
    puff.position.set(U.rand(-0.7, 0.7) * s, (2.6 + U.rand(0, 0.8)) * s, U.rand(-0.7, 0.7) * s);
    puff.castShadow = true;
    g.add(puff); addOutline(puff, 1.08);
  }
  g.position.set(x, 0, z);
  scene.add(g);
}
cherryTree(-14, 8, 1.2); cherryTree(16, 10, 1.4); cherryTree(-20, -16, 1.1);
cherryTree(22, -14, 1.3); cherryTree(-6, 24, 1.0); cherryTree(10, 26, 1.1);

const torii = new THREE.Group();
const tv = toon(0xd23b2f);
[[1, 5.4, 0.5, 0], [1, 5.4, 0.5, 3.6], [7.6, 0.55, 0.8, 5.2], [6.0, 0.4, 0.5, 4.2]].forEach((p, i) => {
  const m = new THREE.Mesh(new THREE.BoxGeometry(p[0], i > 1 ? p[1] : p[1] * 0.22, p[2]), tv);
  if (i > 1) { m.position.y = p[3]; } else { m.position.set(0, p[1] / 2, p[3]); }
  m.castShadow = true;
  torii.add(m); addOutline(m, 1.08);
});
torii.position.set(9, 0, -12);
torii.rotation.y = -0.6;
scene.add(torii);

for (let i = 0; i < 6; i++) {                                  // paper lanterns
  const a = i / 6 * Math.PI * 2;
  const l = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.34, 0.7, 8),
    new THREE.MeshBasicMaterial({ color: 0xff9d5c }));
  l.position.set(Math.sin(a) * 26, 2.6, Math.cos(a) * 26);
  scene.add(l);
  const gl = new THREE.Sprite(new THREE.SpriteMaterial({ map: TEX.glow, color: 0xff9d5c, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false }));
  gl.scale.set(3.4, 3.4, 1); gl.position.copy(l.position);
  scene.add(gl);
}

// sky dome
const sky = new THREE.Mesh(new THREE.SphereGeometry(180, 24, 16), new THREE.ShaderMaterial({
  side: THREE.BackSide, depthWrite: false, fog: false,
  uniforms: {},
  vertexShader: 'varying vec3 vP; void main(){ vP = position; gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }',
  fragmentShader: `varying vec3 vP;
    void main(){
      float h = normalize(vP).y;
      vec3 top = vec3(0.10,0.08,0.25);
      vec3 mid = vec3(0.45,0.18,0.42);
      vec3 hor = vec3(1.00,0.52,0.26);
      vec3 c = h > 0.28 ? mix(mid, top, (h-0.28)*1.6) : mix(hor, mid, clamp((h+0.05)*2.2,0.0,1.0));
      gl_FragColor = vec4(c, 1.0);
    }`,
}));
scene.add(sky);

// god rays + clouds
const rays = new THREE.Group();
for (let i = 0; i < 4; i++) {
  const p = new THREE.Mesh(new THREE.PlaneGeometry(26, 70), new THREE.MeshBasicMaterial({
    map: TEX.rays, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide, opacity: 0.55,
  }));
  p.position.set(-30 + i * 14, 26, -44 + i * 7);
  p.rotation.y = 0.5 + i * 0.1;
  p.rotation.z = -0.32;
  rays.add(p);
}
scene.add(rays);

const clouds = [];
for (let i = 0; i < 9; i++) {
  const c = new THREE.Mesh(new THREE.PlaneGeometry(U.rand(30, 55), U.rand(10, 18)), new THREE.MeshBasicMaterial({
    map: TEX.cloud, transparent: true, depthWrite: false, opacity: 0.8,
  }));
  c.position.set(U.rand(-110, 110), U.rand(34, 62), U.rand(-110, 110));
  c.lookAt(0, 20, 0);
  clouds.push(c);
  scene.add(c);
}

// ---------------------------------------------------------------- style table
const STYLES = [
  { name: 'CURSE ARTS', src: 'JUJUTSU KAISEN', col: 0x8b5cf6, css: 'var(--s1)', jp: '呪術' },
  { name: 'GHOUL',      src: 'TOKYO GHOUL',    col: 0xef4444, css: 'var(--s2)', jp: '喰種' },
  { name: 'KAIJU',      src: 'KAIJU NO. 8',    col: 0xa3e635, css: 'var(--s3)', jp: '怪獣' },
  { name: 'SAIYAN',     src: 'DRAGON BALL Z',  col: 0xfb923c, css: 'var(--s4)', jp: 'サイヤ人' },
  { name: 'VALKYRIE',   src: 'RECORD OF RAGNAROK', col: 0xfacc15, css: 'var(--s5)', jp: '武神' },
  { name: 'DELINQUENT', src: 'TOKYO REVENGERS', col: 0xf43f5e, css: 'var(--s6)', jp: '最強' },
];

// ---------------------------------------------------------------- player
const player = {
  g: new THREE.Group(),
  pos: new THREE.Vector3(0, 0, 6), vel: new THREE.Vector3(),
  yaw: 0, hp: 100, maxHp: 100, ki: 100,
  style: 0, cds: { x: 0, c: 0, r: 0 }, comboStep: 0, comboT: 0,
  lockT: 0, dashT: 0, invulnT: 0, parryT: 0, blockT: 0,
  charging: false, chargeP: 0, onGround: true, scarf: [], trailT: 0,
  vy: 0, y: 0,
  parts: {},
};

function buildPlayer() {
  const P = player.parts;
  const body = new THREE.Mesh(new THREE.CylinderGeometry(0.42, 0.5, 1.5, 10), toon(0x2a2438));
  body.position.y = 1.15; body.castShadow = true;
  P.body = body; player.g.add(body); addOutline(body, 1.12);

  const head = new THREE.Mesh(new THREE.SphereGeometry(0.34, 14, 12), toon(0xf3c9a2));
  head.position.y = 2.12; head.castShadow = true;
  P.head = head; player.g.add(head); addOutline(head, 1.14);

  const hair = new THREE.Mesh(new THREE.ConeGeometry(0.4, 0.75, 8), toon(0x1b1426));
  hair.position.y = 2.42; hair.rotation.x = -0.25;
  P.hair = hair; player.g.add(hair); addOutline(hair, 1.1);

  const scarfMat = toon(0x8b5cf6);
  P.scarfMat = scarfMat;
  for (let i = 0; i < 9; i++) {
    const seg = new THREE.Mesh(new THREE.BoxGeometry(0.3 - i * 0.015, 0.22, 0.3 - i * 0.015), scarfMat);
    seg.castShadow = true;
    scene.add(seg);
    player.scarf.push({ m: seg, x: 0, y: 2, z: 0, px: 0, py: 0, pz: 0 });
  }

  const armGeo = new THREE.CylinderGeometry(0.13, 0.11, 1.0, 7);
  P.armL = new THREE.Mesh(armGeo, toon(0x332b47));
  P.armR = new THREE.Mesh(armGeo, toon(0x332b47));
  P.armL.geometry.translate(0, -0.5, 0);
  P.armR.geometry.translate(0, -0.5, 0);
  P.armL.position.set(-0.55, 1.8, 0);
  P.armR.position.set(0.55, 1.8, 0);
  P.armL.castShadow = P.armR.castShadow = true;
  player.g.add(P.armL); player.g.add(P.armR);
  addOutline(P.armL, 1.15); addOutline(P.armR, 1.15);

  const legGeo = new THREE.CylinderGeometry(0.16, 0.13, 0.95, 7);
  legGeo.translate(0, -0.48, 0);
  P.legL = new THREE.Mesh(legGeo, toon(0x201a30));
  P.legR = new THREE.Mesh(legGeo, toon(0x201a30));
  P.legL.position.set(-0.22, 0.95, 0);
  P.legR.position.set(0.22, 0.95, 0);
  P.legL.castShadow = P.legR.castShadow = true;
  player.g.add(P.legL); player.g.add(P.legR);
  addOutline(P.legL, 1.15); addOutline(P.legR, 1.15);

  player.aura = new THREE.Sprite(new THREE.SpriteMaterial({ map: TEX.glow, color: STYLES[0].col, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, opacity: 0.5 }));
  player.aura.scale.set(4, 4, 1);
  player.aura.position.y = 0.4;
  player.g.add(player.aura);

  scene.add(player.g);
}
buildPlayer();

function setPlayerStyle(i) {
  player.style = i;
  const s = STYLES[i];
  U.el('styleName').textContent = s.name;
  U.el('styleName').style.textShadow = `0 0 14px ${s.css}`;
  player.parts.scarfMat.color.setHex(s.col);
  player.aura.material.color.setHex(s.col);
  document.querySelectorAll('#styleDock .slot').forEach((el, k) => el.classList.toggle('active', k === i));
  showBanner(s.name.toUpperCase(), s.jp, s.css);
  AU.ui();
}

// ---------------------------------------------------------------- enemies
const enemies = [];
const chunks = [];

function makeShade(x, z, isBoss) {
  const g = new THREE.Group();
  const scale = isBoss ? 2.6 : U.rand(0.9, 1.15);
  const col = isBoss ? 0x3f2d52 : 0x241b38;
  const body = new THREE.Mesh(new THREE.IcosahedronGeometry(0.7, 1), toon(col));
  body.position.y = 1.0; body.castShadow = true;
  g.add(body); addOutline(body, 1.15);
  const mask = new THREE.Mesh(new THREE.CircleGeometry(0.26, 10), new THREE.MeshBasicMaterial({ color: 0xf3e9d2 }));
  mask.position.set(0, 1.18, 0.66);
  g.add(mask);
  const armGeo = new THREE.CylinderGeometry(0.09, 0.05, 1.0, 6);
  armGeo.translate(0, -0.5, 0);
  const armL = new THREE.Mesh(armGeo, toon(col));
  const armR = new THREE.Mesh(armGeo, toon(col));
  armL.position.set(-0.6, 1.35, 0); armR.position.set(0.6, 1.35, 0);
  armL.rotation.z = 0.7; armR.rotation.z = -0.7;
  g.add(armL); g.add(armR);
  addOutline(armL, 1.15); addOutline(armR, 1.15);
  g.scale.setScalar(scale);
  g.position.set(x, 0, z);
  scene.add(g);

  const glow = new THREE.Sprite(new THREE.SpriteMaterial({ map: TEX.glow, color: isBoss ? 0xa3e635 : 0x6d28d9, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, opacity: 0.35 }));
  glow.scale.setScalar(isBoss ? 9 : 3);
  glow.position.y = 1.0;
  g.add(glow);

  const e = {
    g, body, armL, armR, isBoss,
    pos: g.position, yaw: 0,
    baseScale: scale,
    hp: isBoss ? 380 + $.wave * 40 : 34 + $.wave * 7,
    maxHp: isBoss ? 380 + $.wave * 40 : 34 + $.wave * 7,
    state: 'seek', t: 0, bob: Math.random() * 10,
    vx: 0, vz: 0, y: 0, vy: 0, stunT: 0, hurtT: 0, hitCd: 0,
  };
  enemies.push(e);
  return e;
}

function killEnemy(e, imp) {
  const i = enemies.indexOf(e);
  if (i >= 0) enemies.splice(i, 1);
  scene.remove(e.g);
  $.score += e.isBoss ? 1000 : 100;
  const n = e.isBoss ? 16 : 6;
  for (let k = 0; k < n; k++) {
    const c = new THREE.Mesh(new THREE.IcosahedronGeometry(U.rand(0.14, 0.4) * (e.isBoss ? 2 : 1), 0), toon(e.isBoss ? 0x3f2d52 : 0x241b38));
    c.position.copy(e.pos).y += 1.2;
    scene.add(c);
    chunks.push({
      m: c,
      vx: imp.x * 0.4 + U.rand(-7, 7), vy: U.rand(5, 12), vz: imp.z * 0.4 + U.rand(-7, 7),
      ax: U.rand(-9, 9), ay: U.rand(-9, 9), az: U.rand(-9, 9),
      life: U.rand(1.6, 2.6), size: 0.3,
    });
  }
  spawnSparks(e.pos.x, 1.2, e.pos.z, e.isBoss ? 40 : 18, 0x8b5cf6);
  AU.boom();
  $.shake = Math.max($.shake, e.isBoss ? 0.9 : 0.25);
}

// ---------------------------------------------------------------- effects
const projectiles = [];
const beams = [];
const rings = [];
const slashes = [];
const pulls = [];

const sparkPool = [];
function spawnSparks(x, y, z, n, color) {
  const geo = new THREE.BufferGeometry();
  const pos = new Float32Array(n * 3);
  const vel = [];
  for (let i = 0; i < n; i++) {
    pos[i * 3] = x; pos[i * 3 + 1] = y; pos[i * 3 + 2] = z;
    vel.push(U.rand(-8, 8), U.rand(2, 12), U.rand(-8, 8));
  }
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  const pts = new THREE.Points(geo, new THREE.PointsMaterial({
    color, size: 0.3, map: TEX.glow, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false,
  }));
  scene.add(pts);
  sparkPool.push({ pts, vel, life: 0.7, n });
}

function spawnRing(x, z, color, maxR, dmg, launch) {
  const r = new THREE.Mesh(new THREE.TorusGeometry(1, 0.16, 8, 40), new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.9 }));
  r.rotation.x = -Math.PI / 2;
  r.position.set(x, 0.4, z);
  scene.add(r);
  rings.push({ m: r, x, z, r: 1, maxR, dmg, launch, hitSet: new Set(), life: 0 });
}

function spawnProjectile(x, y, z, dir, speed, color, dmg, type, homing) {
  const m = new THREE.Mesh(new THREE.SphereGeometry(type === 'purple' ? 0.95 : 0.3, 12, 10), new THREE.MeshBasicMaterial({ color }));
  m.position.set(x, y, z);
  scene.add(m);
  const glow = new THREE.Sprite(new THREE.SpriteMaterial({ map: TEX.glow, color, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false }));
  glow.scale.setScalar(type === 'purple' ? 7 : 2.4);
  m.add(glow);
  projectiles.push({ m, dir: dir.clone(), speed, color, dmg, type, homing: homing || 0, life: type === 'purple' ? 2.6 : 3.2, hitSet: new Set() });
}

function spawnBeam(origin, dir, color, life, dps, radius, wide) {
  const len = 46;
  const geo = new THREE.CylinderGeometry(wide ? radius + 0.5 : radius, wide ? radius + 0.9 : radius * 0.7, len, 14, 1, true);
  geo.translate(0, len / 2, 0);
  geo.rotateX(Math.PI / 2);
  const m = new THREE.Mesh(geo, new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.85, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide }));
  m.position.copy(origin);
  m.lookAt(origin.clone().add(dir));
  scene.add(m);
  const core = new THREE.Mesh(new THREE.CylinderGeometry(radius * 0.4, radius * 0.4, len, 10, 1, true), new THREE.MeshBasicMaterial({ color: 0xffffff, transparent: true, opacity: 0.9, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide }));
  core.geometry.translate(0, len / 2, 0);
  core.geometry.rotateX(Math.PI / 2);
  m.add(core);
  beams.push({ m, dir: dir.clone(), origin: origin.clone(), life, dps, radius, hitCd: new Map() });
  AU.beam();
}

function spawnSlash(origin, dir, color, dmg, range, arc) {
  const geo = new THREE.TorusGeometry(range * 0.6, 0.14, 8, 30, arc);
  geo.rotateZ(Math.PI / 2 - arc / 2);   // center the arc on local +Y
  geo.rotateX(Math.PI / 2);             // lay it horizontal: +Y -> +Z (forward)
  const m = new THREE.Mesh(geo, new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.95, blending: THREE.AdditiveBlending, depthWrite: false }));
  m.position.copy(origin);
  m.position.y += 1.4;
  m.lookAt(origin.clone().add(dir));
  scene.add(m);
  slashes.push({ m, life: 0.25, dmg, dir: dir.clone(), origin: origin.clone(), range, arc, hitSet: new Set() });
  AU.slash();
}

function spawnPull(x, z, color, radius, dur, dmgPerTick) {
  const m = new THREE.Mesh(new THREE.SphereGeometry(1.1, 14, 12), new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.8, blending: THREE.AdditiveBlending, depthWrite: false }));
  m.position.set(x, 1.2, z);
  scene.add(m);
  pulls.push({ m, x, z, radius, dur, t: 0, dmgPerTick, tick: 0 });
}

function damageEnemy(e, dmg, imp, launchY) {
  e.hp -= dmg;
  e.hurtT = 0.12;
  e.vx += imp.x; e.vz += imp.z;
  if (launchY) { e.vy = launchY; e.state = 'stun'; e.stunT = 1.6; }
  $.combo++; $.comboT = 3;
  $.score += Math.round(dmg * (1 + $.combo * 0.02));
  spawnSparks(e.pos.x, 1.3, e.pos.z, 7, 0xffffff);
  AU.hit();
  const hpEl = e.bossBar;
  if (hpEl) hpEl.style.width = Math.max(0, e.hp / e.maxHp * 100) + '%';
  if (e.hp <= 0) killEnemy(e, imp);
}

function damagePlayer(dmg) {
  if (player.invulnT > 0) return;
  if (player.parryT > 0) {                     // Divine Reflection
    showBanner('DIVINE REFLECTION', '神 反 射', 'var(--s5)');
    AU.boom();
    $.shake = Math.max($.shake, 0.5);
    return;
  }
  if (player.blockT > 0) dmg *= 0.3;
  player.hp -= dmg;
  $.hitFlash.style.opacity = 0.5;
  setTimeout(() => { $.hitFlash.style.opacity = 0; }, 90);
  $.shake = Math.max($.shake, 0.3);
  AU.tone(110, 0.2, 'sawtooth', 0.2, 55);
  if (player.hp <= 0) {
    player.hp = 0;
    gameOver();
  }
}

// ---------------------------------------------------------------- moves
function nearestEnemy(maxD) {
  let best = null, bd = maxD || 999;
  for (const e of enemies) {
    const d = U.dist2d(player.pos.x, player.pos.z, e.pos.x, e.pos.z);
    if (d < bd) { bd = d; best = e; }
  }
  return best;
}

function faceNearest() {
  const e = nearestEnemy(30);
  if (e) player.yaw = Math.atan2(e.pos.x - player.pos.x, e.pos.z - player.pos.z);
}

function fwdDir() { return new THREE.Vector3(Math.sin(player.yaw), 0, Math.cos(player.yaw)); }

function spend(cost, cdKey, cdTime) {
  if (player.ki < cost || player.cds[cdKey] > 0 || player.lockT > 0) return false;
  player.ki -= cost;
  player.cds[cdKey] = cdTime;
  return true;
}

const MOVES = {
  comboZ() {
    if (player.lockT > 0) return;
    faceNearest();
    const step = player.comboStep % 3;
    const dmg = [8, 8, 15][step];
    player.lockT = 0.28;
    player.comboStep++; player.comboT = 1.2;
    setTimeout(() => {
      const d = fwdDir();
      const hitPos = player.pos.clone().add(d.clone().multiplyScalar(1.6));
      for (const e of enemies.slice()) {
        const dd = U.dist2d(hitPos.x, hitPos.z, e.pos.x, e.pos.z);
        if (dd < 2.6) {
          const imp = d.clone().multiplyScalar(step === 2 ? 9 : 2.5);
          damageEnemy(e, dmg, imp, step === 2 ? 4 : 0);
        }
      }
      spawnSlash(hitPos, d, STYLES[player.style].col, 0, 3, 1.6);
    }, 90);
  },

  style1X() {                                    // Lapse: Blue — pull
    if (!spend(25, 'x', 3)) return;
    showBanner('LAPSE : BLUE', '蒼', 'var(--s1)');
    faceNearest();
    const d = fwdDir().multiplyScalar(8);
    spawnPull(player.pos.x + d.x, player.pos.z + d.z, 0x4f46e5, 9, 0.9, 6);
    AU.charge(0.6);
  },
  style1R() {                                    // Reversal: Red — push
    if (!spend(20, 'r', 4)) return;
    showBanner('REVERSAL : RED', '赫', 'var(--s1)');
    spawnRing(player.pos.x, player.pos.z, 0xdc2626, 8, 30, 10);
    $.shake = Math.max($.shake, 0.4);
    AU.boom();
  },
  style1C() {                                    // Hollow Purple
    if (!spend(45, 'c', 9)) return;
    showBanner('HOLLOW PURPLE', '虚 茜 · 崩', 'var(--s1)');
    faceNearest();
    const d = fwdDir();
    spawnProjectile(player.pos.x + d.x * 1.5, 1.6, player.pos.z + d.z * 1.5, d, 26, 0xa855f7, 75, 'purple');
    $.shake = Math.max($.shake, 0.5);
    AU.boom();
  },

  style2X() {                                    // Kagune lash
    if (!spend(25, 'x', 2.5)) return;
    showBanner('KAGUNE LASH', '紅 喰', 'var(--s2)');
    faceNearest();
    const d = fwdDir();
    let healed = 0;
    for (let tick = 0; tick < 3; tick++) {
      setTimeout(() => {
        for (const e of enemies.slice()) {
          const dd = U.dist2d(player.pos.x, player.pos.z, e.pos.x, e.pos.z);
          if (dd < 6) {
            const ang = Math.atan2(e.pos.x - player.pos.x, e.pos.z - player.pos.z);
            const fw = Math.atan2(d.x, d.z);
            let diff = Math.abs(ang - fw) % (Math.PI * 2);
            if (diff > Math.PI) diff = Math.PI * 2 - diff;
            if (diff < 1.1) {
              damageEnemy(e, 10, d.clone().multiplyScalar(2));
              healed += 3;
            }
          }
        }
        player.hp = Math.min(player.maxHp, player.hp + healed * 0.5);
        healed = 0;
        spawnSlash(player.pos, d, 0xef4444, 0, 7, 1.4);
      }, tick * 130);
    }
  },
  style2C() {                                    // Rinkaku bloom
    if (!spend(45, 'c', 8)) return;
    showBanner('RINKAKU BLOOM', '赫 束 · 爆', 'var(--s2)');
    spawnRing(player.pos.x, player.pos.z, 0xef4444, 7, 40, 12);
    AU.boom();
    $.shake = Math.max($.shake, 0.4);
  },

  style3X() {                                    // Kaiju smash
    if (!spend(25, 'x', 3)) return;
    showBanner('KAIJU SMASH', '怪 獣 拳', 'var(--s3)');
    player.lockT = 0.4;
    setTimeout(() => {
      spawnRing(player.pos.x, player.pos.z, 0xa3e635, 10, 35, 9);
      AU.boom();
      $.shake = Math.max($.shake, 0.6);
    }, 200);
  },
  style3C() {                                    // Monster cannon
    if (!spend(45, 'c', 9)) return;
    showBanner('MONSTER CANNON', '怪 獣 砲', 'var(--s3)');
    faceNearest();
    spawnBeam(new THREE.Vector3(player.pos.x, 2.2, player.pos.z).add(fwdDir().multiplyScalar(1)), fwdDir(), 0xa3e635, 1.6, 30, 1.6, true);
    $.shake = Math.max($.shake, 0.45);
  },

  style4X() {                                    // ki volley
    if (!spend(25, 'x', 2.5)) return;
    showBanner('KI VOLLEY', '気 弾', 'var(--s4)');
    faceNearest();
    const d = fwdDir();
    for (let i = 0; i < 3; i++) {
      setTimeout(() => spawnProjectile(player.pos.x + d.x, 1.7, player.pos.z + d.z, d, 22, 0xfb923c, 18, 'ki', 1), i * 120);
    }
  },
  style4C() {                                    // kamehameha — charge & release
    if (player.ki < 30 || player.cds.c > 0 || player.lockT > 0) return;
    player.charging = true; player.chargeP = 0;
    player.lockT = 999;
    showBanner('KAME... ', 'か め は め 波', 'var(--s4)');
  },
  style4Release() {
    if (!player.charging) return;
    player.charging = false;
    player.lockT = 0.2;
    player.ki -= 30;
    player.cds.c = 9;
    showBanner('KAMEHAMEHAAA!!', 'か め は め 波 — 発', 'var(--s4)');
    faceNearest();
    const d = fwdDir();
    spawnBeam(new THREE.Vector3(player.pos.x, 1.8, player.pos.z).add(d.clone().multiplyScalar(1.2)), d, 0x60a5fa, 1.3, 55 + player.chargeP * 50, 1.1, false);
    $.shake = Math.max($.shake, 0.7);
  },
  style4Teleport() {                             // instant transmission
    const e = nearestEnemy(26);
    if (!e) return;
    const behind = new THREE.Vector3(e.pos.x - Math.sin(e.yaw) * 2.2, 0, e.pos.z - Math.cos(e.yaw) * 2.2);
    spawnSparks(player.pos.x, 1.2, player.pos.z, 14, 0xffffff);
    player.pos.set(behind.x, 0, behind.z);
    player.yaw = Math.atan2(e.pos.x - player.pos.x, e.pos.z - player.pos.z);
    spawnSparks(player.pos.x, 1.2, player.pos.z, 14, 0xfb923c);
    AU.ui();
  },

  style5X() {                                    // sky eater
    if (!spend(25, 'x', 3)) return;
    showBanner('SKY EATER', '天 茜 斬', 'var(--s5)');
    faceNearest();
    player.lockT = 0.55;
    const d = fwdDir();
    setTimeout(() => {
      spawnSlash(player.pos, d, 0xfacc15, 55, 11, 2.4);
      for (const e of enemies.slice()) {
        const dd = U.dist2d(player.pos.x, player.pos.z, e.pos.x, e.pos.z);
        if (dd < 11) damageEnemy(e, 55, d.clone().multiplyScalar(10), 6);
      }
      $.shake = Math.max($.shake, 0.5);
      AU.slash();
    }, 260);
  },
  style5C() {                                    // divine reflection
    if (!spend(35, 'c', 12)) return;
    showBanner('DIVINE REFLECTION', '神 反 射', 'var(--s5)');
    player.parryT = 1.2;
    AU.charge(0.9);
  },

  style6X() {                                    // Mikey kick
    if (!spend(25, 'x', 2.8)) return;
    showBanner("MIKEY'S KICK", '無 敵 の 蹴 り', 'var(--s6)');
    const e = nearestEnemy(14);
    faceNearest();
    player.lockT = 0.35;
    const d = fwdDir();
    let dashDist = 0;
    const dash = setInterval(() => {
      player.pos.add(d.clone().multiplyScalar(1.4));
      dashDist += 1.4;
      if (dashDist > 8) clearInterval(dash);
    }, 16);
    setTimeout(() => {
      for (const t of enemies.slice()) {
        if (U.dist2d(player.pos.x, player.pos.z, t.pos.x, t.pos.z) < 3) {
          damageEnemy(t, 24, d.clone().multiplyScalar(6), 14);   // launcher
        }
      }
      spawnSlash(player.pos, d, 0xf43f5e, 0, 3.4, 1.2);
      $.shake = Math.max($.shake, 0.35);
    }, 170);
  },
  style6C() {                                    // time leap
    if (!spend(40, 'c', 14)) return;
    showBanner("COMMANDER'S TIME LEAP", '時 間 逆 行', 'var(--s6)');
    for (const e of enemies.slice()) {
      const snap = e.snaps && e.snaps.length ? e.snaps[0] : null;
      if (snap) {
        spawnSparks(e.pos.x, 1.2, e.pos.z, 10, 0x38bdf8);
        e.pos.x = snap.x; e.pos.z = snap.z;
        e.hp = Math.min(e.maxHp, snap.hp + 20);
        e.vx = e.vz = 0;
      }
    }
    player.hp = Math.min(player.maxHp, player.hp + 20);
    AU.tone(500, 0.5, 'sine', 0.2, 120);
  },
};

function doStyleX() {
  const m = MOVES['style' + (player.style + 1) + 'X'];
  if (m) m();
}
function doStyleC() {
  const m = MOVES['style' + (player.style + 1) + 'C'];
  if (m) m();
}

// ---------------------------------------------------------------- waves
const PORTALS = [[-30, -30], [30, -28], [-32, 26], [28, 30]];
let waveT = 0, spawnQueue = 0, spawnT = 0, bossAlive = false, intermission = 0;

function startWave(n) {
  $.wave = n;
  spawnQueue = 4 + n * 2;
  spawnT = 0;
  bossAlive = false;
  U.el('waveBox').querySelector('.w').textContent = 'WAVE ' + n;
  if (n % 3 === 0) {
    bossAlive = true;
    const p = PORTALS[Math.floor(Math.random() * PORTALS.length)];
    makeShade(p[0], p[1], true);
    showCenter('KAIJU BOSS INCOMING');
  }
  showCenter('WAVE ' + n);
}

function updateWave(dt) {
  if (intermission > 0) {
    intermission -= dt;
    if (intermission <= 0) startWave($.wave + 1);
    return;
  }
  spawnT -= dt;
  if (spawnQueue > 0 && spawnT <= 0) {
    spawnT = 0.55;
    spawnQueue--;
    const p = PORTALS[Math.floor(Math.random() * PORTALS.length)];
    const a = Math.random() * Math.PI * 2;
    makeShade(p[0] + Math.sin(a) * 4, p[1] + Math.cos(a) * 4, false);
    spawnRing(p[0], p[1], 0x6d28d9, 3, 0, 0);
  }
  if (spawnQueue <= 0 && enemies.length === 0) {
    intermission = 2.6;
    showCenter('WAVE CLEAR  +20 HP');
    player.hp = Math.min(player.maxHp, player.hp + 20);
  }
}

// ---------------------------------------------------------------- AI
function updateEnemies(dt) {
  for (const e of enemies.slice()) {
    if (e.state === 'stun') {
      e.stunT -= dt;
      e.vy -= 30 * dt;
      e.y += e.vy * dt;
      if (e.y <= 0) { e.y = 0; e.vy = 0; e.state = 'seek'; }
      e.g.rotation.z += 6 * dt;
      e.pos.x += e.vx * dt; e.pos.z += e.vz * dt;
      e.vx *= 0.9; e.vz *= 0.9;
      if (e.stunT <= 0) { e.g.rotation.z = 0; e.state = 'seek'; }
    } else {
      e.t -= dt;
      const pd = U.dist2d(player.pos.x, player.pos.z, e.pos.x, e.pos.z);
      const toP = Math.atan2(player.pos.x - e.pos.x, player.pos.z - e.pos.z);
      e.yaw = U.angLerp(e.yaw, toP, 3 * dt);

      if (e.state === 'seek') {
        if (pd > (e.isBoss ? 4.5 : 2.2)) {
          const sp = e.isBoss ? 6.5 : 4.2 + $.wave * 0.15;
          e.pos.x += Math.sin(e.yaw) * sp * dt;
          e.pos.z += Math.cos(e.yaw) * sp * dt;
        } else if (e.hitCd <= 0) {
          e.state = 'windup'; e.t = e.isBoss ? 0.7 : 0.5;
          e.armR.rotation.x = -1.8;
        }
        e.bob += dt * 3;
        e.g.position.y = Math.sin(e.bob) * 0.18;
      } else if (e.state === 'windup') {
        e.g.scale.setScalar(e.baseScale * (1 + Math.sin(e.t * 30) * 0.05));
        if (e.t <= 0) {
          e.state = 'lunge'; e.t = 0.3;
          const sp = e.isBoss ? 18 : 13;
          e.vx = Math.sin(e.yaw) * sp; e.vz = Math.cos(e.yaw) * sp;
          AU.noise(0.12, 0.12, true);
        }
      } else if (e.state === 'lunge') {
        e.pos.x += e.vx * dt; e.pos.z += e.vz * dt;
        if (U.dist2d(player.pos.x, player.pos.z, e.pos.x, e.pos.z) < (e.isBoss ? 3.4 : 1.9) && e.hitCd <= 0) {
          e.hitCd = 1.4;
          if (player.parryT > 0) {
            // Divine Reflection: the hit comes back fivefold (Adam's counter).
            const away = new THREE.Vector3(e.pos.x - player.pos.x, 0, e.pos.z - player.pos.z).normalize().multiplyScalar(12);
            damageEnemy(e, 60, away, 9);
            showBanner('DIVINE REFLECTION', '神 反 射', 'var(--s5)');
            $.shake = Math.max($.shake, 0.5);
            AU.boom();
          } else {
            damagePlayer(e.isBoss ? 16 : 9);
          }
        }
        if (e.t <= 0) { e.state = 'seek'; e.hitCd = Math.max(e.hitCd, 0.9); e.armR.rotation.x = 0; }
      }
      e.hitCd -= dt;
      // knockback velocity decay
      e.pos.x += e.vx * dt; e.pos.z += e.vz * dt;
      e.vx *= (1 - 4 * dt); e.vz *= (1 - 4 * dt);
      // arena bound
      const rr = U.dist2d(e.pos.x, e.pos.z, 0, 0);
      if (rr > 46) { e.pos.x *= 46 / rr; e.pos.z *= 46 / rr; }
    }
    // snapshots (for Mikey's time leap) — one shared 0.12 s tick
    if (!$.snapNext) $.snapNext = 0;
    if ($.time >= $.snapNext) {
      $.snapNext = $.time + 0.12;
      if (!e.snaps) e.snaps = [];
      e.snaps.push({ x: e.pos.x, z: e.pos.z, hp: e.hp });
      if (e.snaps.length > 22) e.snaps.shift();
    }
    // hurt flash
    if (e.hurtT > 0) {
      e.hurtT -= dt;
      e.body.material.emissive = e.body.material.emissive || new THREE.Color();
      e.body.material.emissive.setScalar(e.hurtT > 0 ? 0.8 : 0);
    }
    e.g.position.x = e.pos.x;
    e.g.position.z = e.pos.z;
    e.g.position.y = e.y || e.g.position.y;
    e.g.rotation.y = e.yaw;
    // arms swing
    if (e.state === 'seek') {
      e.armL.rotation.x = Math.sin(e.bob) * 0.5;
      e.armR.rotation.x = Math.sin(e.bob + 1) * 0.5;
    }
  }
  if ($.snapT === undefined) $.snapT = 0;
}

// ---------------------------------------------------------------- physics chunks
function updateChunks(dt) {
  for (let i = chunks.length - 1; i >= 0; i--) {
    const c = chunks[i];
    c.life -= dt;
    c.vy -= 26 * dt;
    c.m.position.x += c.vx * dt;
    c.m.position.y += c.vy * dt;
    c.m.position.z += c.vz * dt;
    if (c.m.position.y < c.size) {
      c.m.position.y = c.size;
      c.vy *= -0.42; c.vx *= 0.7; c.vz *= 0.7;
    }
    c.m.rotation.x += c.ax * dt;
    c.m.rotation.y += c.ay * dt;
    c.m.rotation.z += c.az * dt;
    if (c.life < 0.5) c.m.scale.setScalar(Math.max(0.01, c.life * 2));
    if (c.life <= 0) {
      scene.remove(c.m);
      chunks.splice(i, 1);
    }
  }
}

// ---------------------------------------------------------------- projectiles / beams / rings
function updateProjectiles(dt) {
  for (let i = projectiles.length - 1; i >= 0; i--) {
    const p = projectiles[i];
    p.life -= dt;
    if (p.homing) {
      const e = nearestEnemy(40);
      if (e) {
        const to = new THREE.Vector3(e.pos.x - p.m.position.x, 1.2 - p.m.position.y, e.pos.z - p.m.position.z).normalize();
        p.dir.lerp(to, 2.2 * dt).normalize();
      }
    }
    p.m.position.add(p.dir.clone().multiplyScalar(p.speed * dt));
    if (p.type === 'purple') {
      for (const e of enemies.slice()) {           // slight pull-in aura
        const d = U.dist2d(p.m.position.x, p.m.position.z, e.pos.x, e.pos.z);
        if (d < 6) {
          const pull = new THREE.Vector3(p.m.position.x - e.pos.x, 0, p.m.position.z - e.pos.z).normalize().multiplyScalar(6 * dt);
          e.vx += pull.x; e.vz += pull.z;
        }
      }
    }
    let dead = p.life <= 0;
    for (const e of enemies.slice()) {
      const d = U.dist2d(p.m.position.x, p.m.position.z, e.pos.x, e.pos.z);
      if (d < (p.type === 'purple' ? 2.6 : 1.6) && !p.hitSet.has(e)) {
        p.hitSet.add(e);
        damageEnemy(e, p.dmg, p.dir.clone().multiplyScalar(p.type === 'purple' ? 4 : 8), 5);
        if (p.type !== 'purple') dead = true;
      }
    }
    if (dead) {
      spawnSparks(p.m.position.x, p.m.position.y, p.m.position.z, 16, p.color);
      scene.remove(p.m);
      projectiles.splice(i, 1);
    }
  }
}

function updateBeams(dt) {
  for (let i = beams.length - 1; i >= 0; i--) {
    const b = beams[i];
    b.life -= dt;
    b.m.material.opacity = Math.min(0.85, b.life * 2);
    for (const e of enemies.slice()) {
      const rel = new THREE.Vector3(e.pos.x - b.origin.x, 0, e.pos.z - b.origin.z);
      const along = rel.dot(b.dir);
      if (along > 0 && along < 46) {
        const perp = rel.clone().sub(b.dir.clone().multiplyScalar(along)).length();
        if (perp < b.radius + 1.4) {
          const last = b.hitCd.get(e) || 0;
          if ($.time - last > 0.22) {
            b.hitCd.set(e, $.time);
            damageEnemy(e, b.dps * 0.22, b.dir.clone().multiplyScalar(3), 2);
          }
        }
      }
    }
    if (b.life <= 0) {
      scene.remove(b.m);
      beams.splice(i, 1);
    }
  }
}

function updateRings(dt) {
  for (let i = rings.length - 1; i >= 0; i--) {
    const r = rings[i];
    r.life += dt;
    r.r = 1 + (r.maxR - 1) * Math.min(1, r.life / 0.45);
    r.m.scale.setScalar(r.r);
    r.m.material.opacity = 0.9 * (1 - r.life / 0.5);
    if (r.dmg > 0) {
      for (const e of enemies.slice()) {
        if (!r.hitSet.has(e) && U.dist2d(r.x, r.z, e.pos.x, e.pos.z) < r.r + 1) {
          r.hitSet.add(e);
          const away = new THREE.Vector3(e.pos.x - r.x, 0, e.pos.z - r.z).normalize().multiplyScalar(r.launch * 0.4);
          damageEnemy(e, r.dmg, away, r.launch);
        }
      }
    }
    if (r.life > 0.5) {
      scene.remove(r.m);
      rings.splice(i, 1);
    }
  }
}

function updateSlashes(dt) {
  for (let i = slashes.length - 1; i >= 0; i--) {
    const s = slashes[i];
    s.life -= dt;
    s.m.material.opacity = s.life * 4;
    s.m.scale.setScalar(1 + (1 - s.life / 0.25) * 0.25);
    if (s.life <= 0) {
      scene.remove(s.m);
      slashes.splice(i, 1);
    }
  }
}

function updatePulls(dt) {
  for (let i = pulls.length - 1; i >= 0; i--) {
    const p = pulls[i];
    p.t += dt;
    p.m.scale.setScalar(1 + Math.sin(p.t * 20) * 0.2);
    for (const e of enemies.slice()) {
      const d = U.dist2d(p.x, p.z, e.pos.x, e.pos.z);
      if (d < p.radius) {
        const to = new THREE.Vector3(p.x - e.pos.x, 0, p.z - e.pos.z).normalize().multiplyScalar(16 * dt);
        e.vx += to.x; e.vz += to.z;
        if (p.t - (e.pullTick || 0) > 0.25) {
          e.pullTick = p.t;
          damageEnemy(e, p.dmgPerTick, new THREE.Vector3(), 0);
        }
      }
    }
    if (p.t >= p.dur) {
      scene.remove(p.m);
      pulls.splice(i, 1);
    }
  }
}

function updateSparks(dt) {
  for (let i = sparkPool.length - 1; i >= 0; i--) {
    const s = sparkPool[i];
    s.life -= dt;
    const pos = s.pts.geometry.attributes.position;
    for (let k = 0; k < s.n; k++) {
      s.vel[k * 3 + 1] -= 20 * dt;
      pos.array[k * 3] += s.vel[k * 3] * dt;
      pos.array[k * 3 + 1] += s.vel[k * 3 + 1] * dt;
      pos.array[k * 3 + 2] += s.vel[k * 3 + 2] * dt;
    }
    pos.needsUpdate = true;
    s.pts.material.opacity = s.life / 0.7;
    if (s.life <= 0) {
      scene.remove(s.pts);
      sparkPool.splice(i, 1);
    }
  }
}

// ---------------------------------------------------------------- player update
const keys = {};
let lastW = 0;

function updatePlayer(dt) {
  // cooldowns
  player.cds.x = Math.max(0, player.cds.x - dt);
  player.cds.c = Math.max(0, player.cds.c - dt);
  player.cds.r = Math.max(0, player.cds.r - dt);
  player.ki = Math.min(100, player.ki + 14 * dt);
  player.lockT = Math.max(0, player.lockT - dt);
  player.invulnT = Math.max(0, player.invulnT - dt);
  player.parryT = Math.max(0, player.parryT - dt);
  player.blockT = Math.max(0, player.blockT - dt);
  player.dashT = Math.max(0, player.dashT - dt);

  if (player.charging) {
    player.chargeP = Math.min(1.5, player.chargeP + dt);
    if (Math.floor(player.chargeP * 10) % 2 === 0) AU.charge(player.chargeP / 1.5);
    player.aura.scale.setScalar(4 + player.chargeP * 6);
    if (keys['c'] === false) { MOVES.style4Release(); player.aura.scale.set(4, 4, 1); }
    return;
  }

  // jump physics
  if (keys[' '] && player.onGround) {
    player.vy = 13;
    player.onGround = false;
    AU.noise(0.08, 0.08, true);
  }
  if (!player.onGround) {
    player.vy -= 30 * dt;
    player.y += player.vy * dt;
    if (player.y <= 0) { player.y = 0; player.vy = 0; player.onGround = true; }
  }

  // movement
  let mx = 0, mz = 0;
  if (keys['w']) mz -= 1;
  if (keys['s']) mz += 1;
  if (keys['a']) mx -= 1;
  if (keys['d']) mx += 1;
  const moving = (mx || mz) && player.lockT <= 0.1;
  if (moving) {
    const len = Math.hypot(mx, mz);
    mx /= len; mz /= len;
    const cy = Math.cos($.camYaw), sy = Math.sin($.camYaw);
    const wx = mx * cy + mz * sy;
    const wz = -mx * sy + mz * cy;
    const sp = player.dashT > 0 ? 26 : 10.5;
    player.pos.x += wx * sp * dt;
    player.pos.z += wz * sp * dt;
    const targetYaw = Math.atan2(wx, wz);
    player.yaw = U.angLerp(player.yaw, targetYaw, 10 * dt);
  }

  // dash afterimages
  if (player.dashT > 0) {
    player.trailT -= dt;
    if (player.trailT <= 0) {
      player.trailT = 0.04;
      const ghost = player.g.clone();
      ghost.traverse((o) => { if (o.material && o.material.color) o.material = o.material.clone(); });
      scene.add(ghost);
      setTimeout(() => scene.remove(ghost), 160);
    }
    player.invulnT = Math.max(player.invulnT, 0.1);
  }

  const rr = U.dist2d(player.pos.x, player.pos.z, 0, 0);
  if (rr > 46) { player.pos.x *= 46 / rr; player.pos.z *= 46 / rr; }

  player.g.position.copy(player.pos);
  player.g.position.y = player.y;
  player.g.rotation.y = player.yaw;

  // procedural poses
  const P = player.parts;
  const run = $.time * 12;
  if (moving) {
    P.legL.rotation.x = Math.sin(run) * 0.9;
    P.legR.rotation.x = -Math.sin(run) * 0.9;
    P.armL.rotation.x = -Math.sin(run) * 0.7;
    P.armR.rotation.x = Math.sin(run) * 0.7;
    P.body.rotation.x = 0.12;
  } else {
    P.legL.rotation.x = P.legR.rotation.x = 0;
    P.armL.rotation.x = Math.sin($.time * 2) * 0.06;
    P.armR.rotation.x = -Math.sin($.time * 2) * 0.06;
    P.body.rotation.x = 0;
  }
  if (player.lockT > 0) { P.armR.rotation.x = -2.4; P.armR.rotation.z = -0.4; }
  if (player.blockT > 0) { P.armL.rotation.x = -1.9; P.armR.rotation.x = -1.9; }

  // scarf verlet physics
  const neck = new THREE.Vector3(
    player.pos.x - Math.sin(player.yaw) * 0.25,
    player.y + 2.0,
    player.pos.z - Math.cos(player.yaw) * 0.25
  );
  const wind = -Math.sin(player.yaw) * (1.4 + (moving ? 2 : 0.4));
  let prev = neck;
  for (let i = 0; i < player.scarf.length; i++) {
    const s = player.scarf[i];
    const vx = (s.x - s.px) * 0.94;
    const vy = (s.y - s.py) * 0.94;
    const vz = (s.z - s.pz) * 0.94;
    s.px = s.x; s.py = s.y; s.pz = s.z;
    s.x += vx + wind * dt * (1 + i * 0.25);
    s.y += vy - 2.2 * dt;
    s.z += vz;
    s.x = U.lerp(s.x, prev.x - Math.sin(player.yaw) * 0.24, 0.5);
    s.y = U.lerp(s.y, prev.y - 0.16, 0.5);
    s.z = U.lerp(s.z, prev.z - Math.cos(player.yaw) * 0.24, 0.5);
    prev = { x: s.x, y: s.y, z: s.z };
    s.m.position.set(s.x, s.y, s.z);
    s.m.rotation.y = player.yaw + Math.sin($.time * 6 + i) * 0.2;
  }
}

// ---------------------------------------------------------------- camera
function updateCamera(dt) {
  const targetYaw = player.yaw;
  $.camYaw = U.angLerp($.camYaw, targetYaw, 2.2 * dt);
  const dist = 9.5, h = 4.6;
  const cx = player.pos.x - Math.sin($.camYaw) * dist;
  const cz = player.pos.z - Math.cos($.camYaw) * dist;
  camera.position.x = U.lerp(camera.position.x, cx, 5 * dt);
  camera.position.y = U.lerp(camera.position.y, h, 5 * dt);
  camera.position.z = U.lerp(camera.position.z, cz, 5 * dt);
  const look = player.pos.clone().add(new THREE.Vector3(0, 2.2, 0));
  camera.lookAt(look);
  if ($.shake > 0) {
    $.shake = Math.max(0, $.shake - dt * 1.8);
    camera.position.x += U.rand(-1, 1) * $.shake;
    camera.position.y += U.rand(-1, 1) * $.shake * 0.6;
    camera.position.z += U.rand(-1, 1) * $.shake;
  }
}

// ---------------------------------------------------------------- UI helpers
let bannerT = 0;
function showBanner(main, jp, cssColor) {
  U.el('bannerMain').textContent = main;
  U.el('bannerJp').textContent = jp || '';
  const b = U.el('banner');
  b.style.color = cssColor || '#fff';
  b.classList.add('show');
  bannerT = 1.1;
}
function showCenter(txt) {
  const c = U.el('centerMsg');
  c.textContent = txt;
  c.classList.add('show');
  setTimeout(() => c.classList.remove('show'), 1800);
}

const dock = U.el('styleDock');
STYLES.forEach((s, i) => {
  const d = document.createElement('div');
  d.className = 'slot' + (i === 0 ? ' active' : '');
  d.innerHTML = `<span class="key">${i + 1}</span><div class="nm">${s.name}</div><div class="cd"></div>`;
  dock.appendChild(d);
});

function updateHud(dt) {
  U.el('hpFill').firstElementChild.style.width = Math.max(0, player.hp / player.maxHp * 100) + '%';
  U.el('kiFill').firstElementChild.style.width = player.ki + '%';
  U.el('scoreTxt').textContent = 'SCORE ' + $.score;
  const comboEl = U.el('combo');
  comboEl.textContent = '×' + $.combo;
  comboEl.style.opacity = $.combo > 1 ? 1 : 0;
  $.comboT -= dt;
  if ($.comboT <= 0) $.combo = 0;
  bannerT -= dt;
  if (bannerT <= 0) U.el('banner').classList.remove('show');
  const slots = dock.children;
  if (slots[player.style]) {
    const cd = slots[player.style].querySelector('.cd');
    const max = 9;
    cd.style.setProperty('--cd', (Math.max(player.cds.c, player.cds.x) / max * 100) + '%');
  }
}

// ---------------------------------------------------------------- flow
function startIntro() {
  $.state = 'intro';
  U.el('title').classList.add('hidden');
  U.el('intro').classList.add('on');
  $.introT = 0;
  AU.ensure();
  AU.bgm($.quality.bgm);
}

const INTRO_TEXTS = [
  [0.4, 'THE VEIL BETWEEN WORLDS SHATTERED.'],
  [3.6, 'Six legendary styles bleed into one city —'],
  [6.8, 'curses. ghouls. kaiju. ki. gods. delinquents.'],
  [10.0, 'You are KAITO. The last stylist.'],
];
let introTextIdx = 0;

function updateIntro(dt) {
  $.introT += dt;
  const t = $.introT;
  // camera path
  const kf = [
    { t: 0,   px: 0,   py: 26, pz: 46, lx: 0, ly: 4, lz: 0 },
    { t: 4,   px: 34,  py: 9,  pz: 20, lx: 0, ly: 2, lz: 0 },
    { t: 8,   px: -32, py: 7,  pz: 18, lx: 0, ly: 3, lz: 0 },
    { t: 12,  px: 0,   py: 4.4, pz: 9,  lx: 0, ly: 2.4, lz: 6 },
  ];
  let a = kf[0], b = kf[1];
  for (let i = 0; i < kf.length - 1; i++) {
    if (t >= kf[i].t && t <= kf[i + 1].t) { a = kf[i]; b = kf[i + 1]; break; }
  }
  const k = U.clamp((t - a.t) / (b.t - a.t), 0, 1);
  const sm = k * k * (3 - 2 * k);
  camera.position.set(U.lerp(a.px, b.px, sm), U.lerp(a.py, b.py, sm), U.lerp(a.pz, b.pz, sm));
  camera.lookAt(U.lerp(a.lx, b.lx, sm), U.lerp(a.ly, b.ly, sm), U.lerp(a.lz, b.lz, sm));

  if (introTextIdx < INTRO_TEXTS.length && t >= INTRO_TEXTS[introTextIdx][0]) {
    const el = U.el('introText');
    el.style.opacity = 1;
    el.textContent = INTRO_TEXTS[introTextIdx][1];
    setTimeout(() => { el.style.opacity = 0; }, 2400);
    introTextIdx++;
  }
  U.el('namecard').style.opacity = t > 9.8 ? 1 : 0;

  if (t > 13) beginFight();
}

function beginFight() {
  introTextIdx = 0;
  U.el('intro').classList.remove('on');
  U.el('namecard').style.opacity = 0;
  U.el('hud').classList.remove('hidden');
  $.state = 'fight';
  showCenter('ROUND 1 — FIGHT!');
  AU.boom();
  startWave(1);
}

function gameOver() {
  $.state = 'over';
  U.el('hud').classList.add('hidden');
  U.el('finalScore').textContent = $.score;
  U.el('finalWave').textContent = $.wave;
  U.el('over').classList.remove('hidden');
}

function clearWorldFx() {
  for (const e of enemies.slice()) scene.remove(e.g);
  enemies.length = 0;
  for (const p of projectiles) scene.remove(p.m);
  projectiles.length = 0;
  for (const b of beams) scene.remove(b.m);
  beams.length = 0;
  for (const r of rings) scene.remove(r.m);
  rings.length = 0;
  for (const s of slashes) scene.remove(s.m);
  slashes.length = 0;
  for (const p of pulls) scene.remove(p.m);
  pulls.length = 0;
  for (const c of chunks) scene.remove(c.m);
  chunks.length = 0;
  for (const s of sparkPool) scene.remove(s.pts);
  sparkPool.length = 0;
}

function resetGame() {
  clearWorldFx();
  player.hp = player.maxHp = 100;
  player.ki = 100;
  player.pos.set(0, 0, 6);
  player.y = 0; player.vy = 0; player.onGround = true;
  player.style = 0;
  player.cds = { x: 0, c: 0, r: 0 };
  player.charging = false; player.lockT = 0; player.parryT = 0;
  $.score = 0; $.combo = 0; $.wave = 0; intermission = 0;
  setPlayerStyle(0);
  U.el('over').classList.add('hidden');
  U.el('hud').classList.remove('hidden');
  $.state = 'fight';
  startWave(1);
}

// ---------------------------------------------------------------- input
addEventListener('keydown', (ev) => {
  const k = ev.key.toLowerCase();
  if (k === ' ') ev.preventDefault();
  if (k === 'enter') ev.preventDefault();
  AU.ensure();
  try { window.focus(); if (canvas.focus) canvas.focus(); } catch (e) {}

  if ($.state === 'title' && (k === 'enter' || k === ' ')) { startIntro(); return; }
  if ($.state === 'intro' && (k === 'enter' || k === ' ')) { $.introT = 99; return; }
  if ($.state === 'over' && (k === 'enter' || k === ' ')) { resetGame(); return; }

  if (k === 'escape' && ($.state === 'fight' || $.state === 'paused')) {
    $.state = $.state === 'fight' ? 'paused' : 'fight';
    U.el('pause').classList.toggle('hidden', $.state === 'fight');
    return;
  }
  if ($.state !== 'fight') return;

  if (!keys[k] && k === 'w') {
    if ($.time - lastW < 0.28 && player.style === 3) MOVES.style4Teleport();
    lastW = $.time;
  }
  keys[k] = true;

  if (k >= '1' && k <= '6') setPlayerStyle(parseInt(k, 10) - 1);
  if (k === 'z') MOVES.comboZ();
  if (k === 'x') doStyleX();
  if (k === 'c') doStyleC();
  if (k === 'r' && player.style === 0) MOVES.style1R();
  if (k === 'q' && player.lockT <= 0) { player.blockT = 0.5; }
  if (k === 'shift' && player.dashT <= 0 && player.ki >= 8) {
    player.ki -= 8;
    player.dashT = 0.22;
    AU.noise(0.1, 0.1, true);
  }
  if (k === 'm') { $.quality.bgm = !$.quality.bgm; AU.bgm($.quality.bgm); U.el('optBgm').value = $.quality.bgm ? '1' : '0'; }
});

addEventListener('keyup', (ev) => {
  const k = ev.key.toLowerCase();
  keys[k] = false;
  if (k === 'c' && player.charging) MOVES.style4Release();
});

addEventListener('pointerdown', () => {
  AU.ensure();
  try { window.focus(); if (canvas.focus) canvas.focus(); } catch (e) {}
  if ($.state === 'title') startIntro();
});

// settings
U.el('optScale').addEventListener('change', (e) => { $.quality.scale = parseFloat(e.target.value); applySize(); });
U.el('optOutline').addEventListener('change', (e) => {
  $.quality.outlines = e.target.value === '1';
  outlineMeshes.forEach((m) => { m.visible = $.quality.outlines; });
});
U.el('optRays').addEventListener('change', (e) => { $.quality.rays = e.target.value === '1'; rays.visible = $.quality.rays; });
U.el('optShadow').addEventListener('change', (e) => {
  $.quality.shadows = e.target.value === '1';
  sun.castShadow = $.quality.shadows;
});
U.el('optBgm').addEventListener('change', (e) => { $.quality.bgm = e.target.value === '1'; AU.bgm($.quality.bgm); });
U.el('btnResume').addEventListener('click', () => {
  $.state = 'fight';
  U.el('pause').classList.add('hidden');
});
U.el('btnRetry').addEventListener('click', () => resetGame());

// ---------------------------------------------------------------- main loop
const clock = new THREE.Clock();

function loop() {
  requestAnimationFrame(loop);
  const dt = Math.min(0.05, clock.getDelta());
  $.time += dt;

  // ambient motion (always)
  clouds.forEach((c, i) => {
    c.position.x += dt * (0.6 + i * 0.1);
    if (c.position.x > 130) c.position.x = -130;
  });
  rays.children.forEach((r, i) => { r.rotation.y = 0.5 + i * 0.1 + Math.sin($.time * 0.4 + i) * 0.05; });
  sky.position.copy(camera.position);

  if ($.state === 'intro') updateIntro(dt);
  if ($.state === 'fight') {
    updatePlayer(dt);
    updateEnemies(dt);
    updateWave(dt);
    updateProjectiles(dt);
    updateBeams(dt);
    updateRings(dt);
    updateSlashes(dt);
    updatePulls(dt);
    updateHud(dt);
    updateCamera(dt);
  } else if ($.state === 'title') {
    // idle cinematic orbit behind the title
    const a = $.time * 0.06;
    camera.position.set(Math.sin(a) * 42, 20, Math.cos(a) * 42);
    camera.lookAt(0, 2, 0);
    updatePlayer(0.0001);   // settle scarf physics on the title screen
  }
  updateChunks(dt);
  updateSparks(dt);

  renderer.render(scene, camera);
}
loop();
