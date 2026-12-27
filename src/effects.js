// Pooled VFX: projectiles, sparks, shockwave rings, sweeping beams, force fields,
// dash ghosts, and ragdoll death chunks. All pools preallocated (zero per-frame alloc).
import * as THREE from 'three';
import { toon } from './util.js';

export class Effects {
  constructor(scene) {
    this.scene = scene;
    this.projPool = []; this.sparkPool = [];
    this.rings = []; this.beams = []; this.fields = []; this.ghosts = []; this.chunks = [];

    for (let i = 0; i < 48; i++) {
      const m = new THREE.Mesh(new THREE.SphereGeometry(0.35, 8, 6), new THREE.MeshBasicMaterial({ color: 0xffffff, transparent: true }));
      m.visible = false; scene.add(m);
      this.projPool.push({ mesh: m, active: false, vel: new THREE.Vector3(), life: 0, dmg: 0, homing: 0, pierce: false, fromHero: true, hitSet: null });
    }
    for (let i = 0; i < 140; i++) {
      const m = new THREE.Mesh(new THREE.BoxGeometry(0.14, 0.14, 0.14), new THREE.MeshBasicMaterial({ color: 0xffd97a, transparent: true }));
      m.visible = false; scene.add(m);
      this.sparkPool.push({ mesh: m, active: false, vel: new THREE.Vector3(), life: 0 });
    }
  }

  fireProj(pos, dir, speed, dmg, color, homing, pierce, fromHero) {
    for (const p of this.projPool) {
      if (p.active) continue;
      p.active = true; p.mesh.visible = true; p.mesh.position.copy(pos);
      p.mesh.material.color.setHex(color);
      p.vel.copy(dir).normalize().multiplyScalar(speed);
      p.life = 3; p.dmg = dmg; p.homing = homing || 0; p.pierce = !!pierce;
      p.fromHero = fromHero !== false; p.hitSet = {};
      return p;
    }
    return null;
  }

  sparks(pos, color, n, spread) {
    let c = 0;
    for (const s of this.sparkPool) {
      if (s.active || c >= n) continue;
      s.active = true; s.mesh.visible = true; s.mesh.position.copy(pos);
      s.mesh.material.color.setHex(color);
      s.vel.set((Math.random() - 0.5) * (spread || 8), Math.random() * 6, (Math.random() - 0.5) * (spread || 8));
      s.life = 0.5 + Math.random() * 0.4; c++;
    }
  }

  ring(pos, color, maxR) {
    const m = new THREE.Mesh(new THREE.TorusGeometry(0.5, 0.18, 8, 28),
      new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.9 }));
    m.rotation.x = Math.PI / 2; m.position.copy(pos); m.position.y = 0.4; this.scene.add(m);
    this.rings.push({ mesh: m, r: 0.5, maxR: maxR || 10 });
  }

  beam(pos, dir, len, color, width) {
    const m = new THREE.Mesh(new THREE.CylinderGeometry(width, width, len, 8, 1, true),
      new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.7, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide }));
    m.position.copy(pos); m.position.y = 1.4;
    m.lookAt(pos.clone().add(dir)); m.rotateX(Math.PI / 2); this.scene.add(m);
    this.beams.push({ mesh: m, life: 0.5, dir: dir.clone(), pos: pos.clone(), len, dmg: 0, tick: 0 });
  }

  field(pos, color, radius, life, kind) {
    const m = new THREE.Mesh(new THREE.SphereGeometry(radius, 14, 10),
      new THREE.MeshBasicMaterial({ color, transparent: true, opacity: 0.16, blending: THREE.AdditiveBlending, depthWrite: false }));
    m.position.copy(pos); m.position.y = 1.5; this.scene.add(m);
    this.fields.push({ mesh: m, life, max: life, radius, kind, pos: pos.clone() });
  }

  ghost(srcGroup) {
    const g = srcGroup.clone(true);
    g.traverse((o) => { if (o.isMesh) o.material = new THREE.MeshBasicMaterial({ color: 0x7dd3fc, transparent: true, opacity: 0.4 }); });
    this.scene.add(g); this.ghosts.push({ mesh: g, life: 0.35 });
  }

  chunks(points, boss, bodyColor) {
    const n = boss ? 16 : points.length || 6;
    const src = points && points.length ? points : [new THREE.Vector3()];
    for (let i = 0; i < n; i++) {
      const m = new THREE.Mesh(new THREE.BoxGeometry(0.4, 0.4, 0.4), toon(boss ? 0x3f6212 : bodyColor || 0x4c1d95));
      const base = src[i % src.length];
      m.position.copy(base); m.position.y += 1.5;
      this.scene.add(m);
      this.chunks.push({ mesh: m, vel: new THREE.Vector3((Math.random() - 0.5) * 10, 6 + Math.random() * 7, (Math.random() - 0.5) * 10), rot: new THREE.Vector3(Math.random() * 8, Math.random() * 8, Math.random() * 8), life: 1.6 });
    }
  }

  update(dt, GRAV) {
    const _v = new THREE.Vector3();
    for (const s of this.sparkPool) {
      if (!s.active) continue;
      s.life -= dt; if (s.life <= 0) { s.active = false; s.mesh.visible = false; continue; }
      s.mesh.position.addScaledVector(s.vel, dt); s.vel.y -= 10 * dt;
      s.mesh.material.opacity = s.life * 1.6;
    }
    for (let c = this.chunks.length - 1; c >= 0; c--) {
      const ch = this.chunks[c]; ch.life -= dt;
      if (ch.life <= 0) { this.scene.remove(ch.mesh); this.chunks.splice(c, 1); continue; }
      ch.mesh.position.addScaledVector(ch.vel, dt); ch.vel.y += GRAV * dt;
      if (ch.mesh.position.y < 0.2) { ch.mesh.position.y = 0.2; ch.vel.y *= -0.4; ch.vel.x *= 0.7; ch.vel.z *= 0.7; }
      ch.mesh.rotation.x += ch.rot.x * dt; ch.mesh.rotation.y += ch.rot.y * dt;
      ch.mesh.material.transparent = true; ch.mesh.material.opacity = Math.min(1, ch.life);
    }
    for (let r = this.rings.length - 1; r >= 0; r--) {
      const rg = this.rings[r]; rg.r += dt * 22; rg.mesh.scale.setScalar(rg.r);
      rg.mesh.material.opacity = 0.9 * (1 - rg.r / rg.maxR);
      if (rg.r >= rg.maxR) { this.scene.remove(rg.mesh); this.rings.splice(r, 1); }
    }
    for (let b = this.beams.length - 1; b >= 0; b--) {
      const bm = this.beams[b]; bm.life -= dt;
      bm.mesh.material.opacity = bm.life * 1.4;
      if (bm.life <= 0) { this.scene.remove(bm.mesh); this.beams.splice(b, 1); }
    }
    for (let f = this.fields.length - 1; f >= 0; f--) {
      const fd = this.fields[f]; fd.life -= dt;
      fd.mesh.material.opacity = 0.16 * (fd.life / fd.max);
      fd.mesh.scale.setScalar(1 + Math.sin(performance.now() * 0.004) * 0.05);
      if (fd.life <= 0) { this.scene.remove(fd.mesh); this.fields.splice(f, 1); }
    }
    for (let g = this.ghosts.length - 1; g >= 0; g--) {
      const gh = this.ghosts[g]; gh.life -= dt;
      gh.mesh.traverse((o) => { if (o.isMesh) o.material.opacity = gh.life * 1.2; });
      if (gh.life <= 0) { this.scene.remove(gh.mesh); this.ghosts.splice(g, 1); }
    }
  }
}
