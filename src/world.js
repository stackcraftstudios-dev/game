// Builds the arena: gradient sky dome, procedural asphalt ground with lane paint,
// ring of per-window-lit buildings, cherry trees, a torii gate, glowing lanterns,
// corner portals, additive god-ray shafts and drifting cloud billboards.
import * as THREE from 'three';
import {
  toon, addOutline, asphaltTexture, windowTexture, skyTexture, glowTexture, cloudTexture, toonRamp,
} from './util.js';
import { PALETTE as P } from './config.js';

export function buildWorld(scene) {
  const refs = { clouds: [], lanterns: [], portals: [] };

  // ---- Sky dome (gradient, no fog) ----
  const sky = new THREE.Mesh(
    new THREE.SphereGeometry(220, 24, 16),
    new THREE.MeshBasicMaterial({ map: skyTexture(), side: THREE.BackSide, fog: false })
  );
  scene.add(sky);

  // ---- Ground ----
  const ground = new THREE.Mesh(
    new THREE.PlaneGeometry(200, 200),
    new THREE.MeshToonMaterial({ map: asphaltTexture(), gradientMap: toonRamp })
  );
  ground.rotation.x = -Math.PI / 2;
  ground.receiveShadow = true;
  scene.add(ground);

  // ---- Buildings ----
  const winTexs = [windowTexture('facade_plum.jpg', '#33224a'), windowTexture('facade_indigo.jpg', '#2a2350'), windowTexture('facade_violet.jpg', '#241c44')];
  for (let i = 0; i < 24; i++) {
    const a = (i / 24) * Math.PI * 2;
    const r = 64 + Math.random() * 14;
    const w = 10 + Math.random() * 10;
    const h = 14 + Math.random() * 28;
    const b = new THREE.Mesh(
      new THREE.BoxGeometry(w, h, w),
      new THREE.MeshToonMaterial({ map: winTexs[i % 3], gradientMap: toonRamp })
    );
      b.position.set(Math.cos(a) * r, h / 2, Math.sin(a) * r);
    b.lookAt(0, h / 2, 0);
    b.castShadow = true; b.receiveShadow = true;
    scene.add(b); addOutline(b, 1.02);
  }

  // ---- Cherry trees ----
  for (let i = 0; i < 12; i++) {
    const a = (i / 12) * Math.PI * 2;
    tree(Math.cos(a) * 52, Math.sin(a) * 52);
  }
  function tree(x, z) {
    const g = new THREE.Group();
    const tr = new THREE.Mesh(new THREE.CylinderGeometry(0.25, 0.4, 4, 6), toon(0x5b3a29));
    tr.position.y = 2; tr.castShadow = true; g.add(tr);
    for (let i = 0; i < 3; i++) {
      const f = new THREE.Mesh(new THREE.SphereGeometry(2.2 - i * 0.4, 8, 6), toon(0xf9a8d4));
      f.position.set((Math.random() - 0.5) * 1.6, 4.4 + i * 0.9, (Math.random() - 0.5) * 1.6);
      f.castShadow = true; g.add(f); addOutline(f, 1.05);
    }
    g.position.set(x, 0, z); scene.add(g);
  }

  // ---- Torii gate ----
  (function torii() {
    const g = new THREE.Group();
    const m = toon(0xd43a2f);
    const p1 = new THREE.Mesh(new THREE.CylinderGeometry(0.5, 0.6, 10, 8), m); p1.position.set(-4, 5, 0);
    const p2 = p1.clone(); p2.position.x = 4;
    const t1 = new THREE.Mesh(new THREE.BoxGeometry(12, 0.8, 1), m); t1.position.y = 10.4;
    const t2 = new THREE.Mesh(new THREE.BoxGeometry(9, 0.6, 0.8), m); t2.position.y = 8.2;
    const mid = new THREE.Mesh(new THREE.BoxGeometry(0.7, 3, 0.7), m); mid.position.y = 9;
    [p1, p2, t1, t2, mid].forEach((x) => { x.castShadow = true; g.add(x); });
    g.position.set(0, 0, -52); scene.add(g);
  })();

  // ---- Lanterns ----
  const gt = glowTexture();
  for (let i = 0; i < 10; i++) {
    const a = (i / 10) * Math.PI * 2;
    const lx = Math.cos(a) * 44, lz = Math.sin(a) * 44;
    const pole = new THREE.Mesh(new THREE.CylinderGeometry(0.12, 0.12, 3.4, 6), toon(0x333344));
    pole.position.set(lx, 1.7, lz); scene.add(pole);
    const bulb = new THREE.Mesh(new THREE.SphereGeometry(0.45, 8, 6), new THREE.MeshBasicMaterial({ color: 0xffd97a }));
    bulb.position.set(lx, 3.6, lz); scene.add(bulb);
    const spr = new THREE.Sprite(new THREE.SpriteMaterial({ map: gt, transparent: true, opacity: 0.85, blending: THREE.AdditiveBlending, depthWrite: false }));
    spr.scale.set(7, 7, 1); spr.position.copy(bulb.position); scene.add(spr);
    refs.lanterns.push(spr);
  }

  // ---- Corner portals ----
  [[38, 38], [-38, 38], [38, -38], [-38, -38]].forEach((p) => {
    const ring = new THREE.Mesh(
      new THREE.TorusGeometry(2.2, 0.3, 8, 20),
      new THREE.MeshBasicMaterial({ color: 0xa855f7 })
    );
    ring.position.set(p[0], 2.4, p[1]); ring.rotation.x = Math.PI / 2; scene.add(ring);
    refs.portals.push(ring);
  });

  // ---- God-ray shafts + clouds ----
  const god = new THREE.Group(); scene.add(god);
  for (let i = 0; i < 7; i++) {
    const gp = new THREE.Mesh(
      new THREE.PlaneGeometry(6 + Math.random() * 8, 70),
      new THREE.MeshBasicMaterial({ color: P.sun, transparent: true, opacity: 0.10, blending: THREE.AdditiveBlending, side: THREE.DoubleSide, depthWrite: false })
    );
    gp.position.set(-50 + i * 16, 32, -30 + Math.random() * 20); gp.rotation.z = 0.35; god.add(gp);
  }
  const ct = cloudTexture();
  for (let i = 0; i < 10; i++) {
    const sp = new THREE.Sprite(new THREE.SpriteMaterial({ map: ct, transparent: true, opacity: 0.7, depthWrite: false }));
    sp.scale.set(60 + Math.random() * 40, 18 + Math.random() * 10, 1);
    sp.position.set(-90 + Math.random() * 180, 55 + Math.random() * 25, -60 + Math.random() * 120);
    god.add(sp); refs.clouds.push(sp);
  }

  return {
    portals: refs.portals,
    update(dt, t) {
      for (const sp of refs.clouds) { sp.position.x += dt * 1.2; if (sp.position.x > 110) sp.position.x = -110; }
      for (let i = 0; i < refs.portals.length; i++) {
        refs.portals[i].rotation.z += dt * 1.5;
        refs.portals[i].scale.setScalar(1 + Math.sin(t * 3 + i) * 0.12);
      }
      for (let i = 0; i < refs.lanterns.length; i++) {
        refs.lanterns[i].material.opacity = 0.7 + Math.sin(t * 2 + i) * 0.15;
      }
    },
  };
}
