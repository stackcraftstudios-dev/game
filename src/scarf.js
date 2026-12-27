// 9-point verlet scarf, wind-coupled, anchored to the hero's neck.
import * as THREE from 'three';
import { toon } from './util.js';

export class Scarf {
  constructor(scene, color = 0xef4444) {
    this.pts = []; this.prev = [];
    for (let i = 0; i < 9; i++) {
      this.pts.push(new THREE.Vector3(0, 2.3, 0));
      this.prev.push(new THREE.Vector3(0, 2.3, 0));
    }
    this.mesh = new THREE.Mesh(new THREE.BoxGeometry(0.22, 0.08, 3.2), toon(color));
    this.mesh.castShadow = true;
    scene.add(this.mesh);
  }
  update(dt, t, anchor) {
    for (let i = 0; i < 9; i++) {
      const p = this.pts[i], pr = this.prev[i];
      const vx = (p.x - pr.x) * 0.94, vy = (p.y - pr.y) * 0.94, vz = (p.z - pr.z) * 0.94;
      pr.copy(p);
      p.x += vx + Math.sin(t * 2 + i) * 0.15 * dt * 8;
      p.y += vy - 2 * dt;
      p.z += vz + Math.cos(t * 1.7 + i) * 0.1 * dt * 8;
      if (i === 0) p.copy(anchor); // pinned to neck
      else {
        const dx = p.x - this.pts[i - 1].x, dy = p.y - this.pts[i - 1].y, dz = p.z - this.pts[i - 1].z;
        const d = Math.sqrt(dx * dx + dy * dy + dz * dz);
        if (d > 0.42) {
          const s = 0.42 / d;
          p.x = this.pts[i - 1].x + dx * s;
          p.y = this.pts[i - 1].y + dy * s;
          p.z = this.pts[i - 1].z + dz * s;
        }
      }
      if (p.y < 0.1) p.y = 0.1;
    }
    this.mesh.position.copy(this.pts[4]);
    this.mesh.lookAt(this.pts[0]);
  }
}
