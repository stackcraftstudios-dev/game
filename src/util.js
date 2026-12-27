// Shared rendering helpers: cel-shaded toon materials, inverted-hull outlines,
// procedural canvas textures, and small math utilities.
import * as THREE from 'three';

// 3-step gradient ramp for MeshToonMaterial (cel banding).
const rampData = new Uint8Array([90, 90, 90, 255, 170, 170, 170, 255, 255, 255, 255, 255]);
export const toonRamp = new THREE.DataTexture(rampData, 3, 1, THREE.RGBAFormat);
toonRamp.magFilter = THREE.NearestFilter;
toonRamp.minFilter = THREE.NearestFilter;
toonRamp.needsUpdate = true;

export function toon(color) {
  return new THREE.MeshToonMaterial({ color, gradientMap: toonRamp });
}

// Inverted-hull outline: a slightly larger BackSide black copy.
export function addOutline(mesh, scale) {
  const h = new THREE.Mesh(
    mesh.geometry,
    new THREE.MeshBasicMaterial({ color: 0x000000, side: THREE.BackSide })
  );
  h.scale.setScalar(scale || 1.06);
  h.position.copy(mesh.position);
  h.rotation.copy(mesh.rotation);
  if (mesh.parent) mesh.parent.add(h);
  h.userData.isOutline = true;
  h.renderOrder = (mesh.renderOrder || 0) - 1;
  return h;
}

// Asset lookup. In the single-file build the assets are embedded as data URIs in
// window.__SO_EMBED__ (works from file://). Otherwise we load ./assets/<rel> over http.
export function assetURL(rel) {
  const emb = (typeof window !== 'undefined' && window.__SO_EMBED__) || null;
  if (emb && emb[rel]) return emb[rel];
  return 'assets/' + rel;
}

// Swap a texture's source image for a high-res file once it loads.
// The procedural canvas stays on screen until then, and remains if the file is missing.
export function upgradeTexture(tex, rel) {
  const img = new Image();
  img.onload = () => { tex.image = img; tex.needsUpdate = true; };
  img.onerror = () => { /* keep procedural fallback */ };
  img.src = assetURL('textures/' + rel);
  return tex;
}

export function makeTex(draw, rx, ry) {
  const c = document.createElement('canvas');
  c.width = c.height = 1024;
  draw(c.getContext('2d'));
  const t = new THREE.CanvasTexture(c);
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.repeat.set(rx || 1, ry || 1);
  t.anisotropy = 4;
  return t;
}

export function asphaltTexture() {
  return upgradeTexture(makeTex((g) => {
    g.fillStyle = '#3a3a44';
    g.fillRect(0, 0, 1024, 1024);
    for (let i = 0; i < 9000; i++) {
      g.fillStyle = 'rgba(' + (40 + Math.random() * 40 | 0) + ',' + (40 + Math.random() * 40 | 0) + ',' + (50 + Math.random() * 40 | 0) + ',0.5)';
      g.fillRect(Math.random() * 1024, Math.random() * 1024, 3, 3);
    }
    g.fillStyle = 'rgba(255,255,255,0.85)';
    for (let x = 60; x < 1024; x += 120) g.fillRect(x, 430, 70, 170);
    g.fillStyle = '#facc15';
    g.fillRect(0, 120, 1024, 14);
    g.fillRect(0, 880, 1024, 14);
    g.fillStyle = 'rgba(255,255,255,0.7)';
    for (let y = 200; y < 1024; y += 90) g.fillRect(500, y, 14, 50);
  }, 8, 8), 'asphalt.jpg');
}

export function windowTexture(rel, base) {
  return upgradeTexture(makeTex((g) => {
    g.fillStyle = base;
    g.fillRect(0, 0, 1024, 1024);
    for (let y = 30; y < 1000; y += 70)
      for (let x = 30; x < 1000; x += 70) {
        const lit = Math.random() < 0.45;
        g.fillStyle = lit ? (Math.random() < 0.5 ? '#ffd97a' : '#a5f3fc') : '#1e1b3a';
        g.fillRect(x, y, 44, 44);
      }
  }, 1, 1), rel);
}

export function skyTexture() {
  return upgradeTexture(makeTex((g) => {
    const gr = g.createLinearGradient(0, 0, 0, 1024);
    gr.addColorStop(0, '#1e1040');
    gr.addColorStop(0.45, '#6d28d9');
    gr.addColorStop(0.72, '#ff7a3c');
    gr.addColorStop(1, '#ffc37a');
    g.fillStyle = gr;
    g.fillRect(0, 0, 1024, 1024);
  }, 1, 1), 'sky.jpg');
}

export function glowTexture() {
  return upgradeTexture(makeTex((g) => {
    const r = g.createRadialGradient(512, 512, 0, 512, 512, 512);
    r.addColorStop(0, 'rgba(255,200,120,1)');
    r.addColorStop(0.4, 'rgba(255,140,60,0.5)');
    r.addColorStop(1, 'rgba(255,120,40,0)');
    g.fillStyle = r;
    g.fillRect(0, 0, 1024, 1024);
  }, 1, 1), 'glow.webp');
}

export function cloudTexture() {
  return upgradeTexture(makeTex((g) => {
    g.clearRect(0, 0, 1024, 1024);
    for (let i = 0; i < 26; i++) {
      const x = 150 + Math.random() * 724, y = 420 + Math.random() * 180, r = 60 + Math.random() * 110;
      const rg = g.createRadialGradient(x, y, 0, x, y, r);
      rg.addColorStop(0, 'rgba(255,180,200,0.35)');
      rg.addColorStop(1, 'rgba(255,180,200,0)');
      g.fillStyle = rg;
      g.beginPath();
      g.arc(x, y, r, 0, 7);
      g.fill();
    }
  }, 1, 1), 'cloud.webp');
}

export function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
export function lerp(a, b, t) { return a + (b - a) * t; }
export function easeOut(t) { return 1 - (1 - t) * (1 - t); }
export function easeInOut(t) { return t < 0.5 ? 2 * t * t : 1 - Math.pow(-2 * t + 2, 2) / 2; }
export function dist2D(a, b) { const dx = a.x - b.x, dz = a.z - b.z; return Math.sqrt(dx * dx + dz * dz); }
export function damp(cur, target, lambda, dt) { return lerp(cur, target, 1 - Math.exp(-lambda * dt)); }
