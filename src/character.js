// Articulated humanoid built from a joint hierarchy so we get real 3D characters
// with procedural skeletal animation (idle, run cycle, attack swings, hit react, death).
import * as THREE from 'three';
import { toon, addOutline } from './util.js';
import { easeInOut, damp } from './util.js';

const SKIN = 0xffd9b3;

export class Character {
  constructor({ body, hair, scale = 1, scarf = 0xef4444 }) {
    this.bodyColor = body;
    this.t = 0;
    this.phase = Math.random() * 6;
    this.attack = null;
    this.hitReact = 0;
    this.charging = false;
    this.dead = false;

    const root = new THREE.Group();
    const j = this.j = {};

    // hips
    j.hips = new THREE.Group(); j.hips.position.y = 1.0; root.add(j.hips);
    const pelvis = new THREE.Mesh(new THREE.BoxGeometry(0.5, 0.5, 0.3), toon(body));
    pelvis.position.y = -0.05; pelvis.castShadow = true; j.hips.add(pelvis); addOutline(pelvis, 1.06);

    // spine -> torso
    j.spine = new THREE.Group(); j.spine.position.y = 0.15; j.hips.add(j.spine);
    const torso = new THREE.Mesh(new THREE.BoxGeometry(0.55, 0.7, 0.32), toon(body));
    torso.position.y = 0.35; torso.castShadow = true; j.spine.add(torso); addOutline(torso, 1.07);

    j.chest = new THREE.Group(); j.chest.position.y = 0.7; j.spine.add(j.chest);

    // head
    j.head = new THREE.Group(); j.head.position.y = 0.15; j.chest.add(j.head);
    const head = new THREE.Mesh(new THREE.BoxGeometry(0.5, 0.5, 0.5), toon(SKIN));
    head.position.y = 0.32; head.castShadow = true; j.head.add(head); addOutline(head, 1.08);
    const hairMesh = new THREE.Mesh(new THREE.BoxGeometry(0.58, 0.32, 0.58), toon(hair));
    hairMesh.position.y = 0.6; j.head.add(hairMesh);

    // arms (shoulder -> upper -> elbow -> lower -> hand)
    j.shoulderL = this._limb(j.chest, -0.38, 0.6, true);
    j.shoulderR = this._limb(j.chest, 0.38, 0.6, false);
    j.elbowL = j.shoulderL.children[1];
    j.elbowR = j.shoulderR.children[1];
    // legs (thigh -> knee -> lower -> foot)
    j.thighL = this._leg(j.hips, -0.16);
    j.thighR = this._leg(j.hips, 0.16);
    j.kneeL = j.thighL.children[1];
    j.kneeR = j.thighR.children[1];

    root.scale.setScalar(scale);
    this.root = root;
    // hand meshes: elbow group children = [lower-arm mesh, hand mesh]
    this.handR = j.elbowR.children[1];
    this.handL = j.elbowL.children[1];
  }

  _limb(parent, x, y, isLeft) {
    const sh = new THREE.Group(); sh.position.set(x, y, 0); parent.add(sh);
    const up = new THREE.Mesh(new THREE.BoxGeometry(0.18, 0.5, 0.18), toon(this.bodyColor));
    up.position.y = -0.25; up.castShadow = true; sh.add(up); addOutline(up, 1.05);
    const el = new THREE.Group(); el.position.y = -0.5; sh.add(el);
    const lo = new THREE.Mesh(new THREE.BoxGeometry(0.16, 0.5, 0.16), toon(this.bodyColor));
    lo.position.y = -0.25; lo.castShadow = true; el.add(lo); addOutline(lo, 1.05);
    const hand = new THREE.Mesh(new THREE.BoxGeometry(0.18, 0.18, 0.18), toon(SKIN));
    hand.position.y = -0.5; el.add(hand);
    return sh;
  }

  _leg(parent, x) {
    const th = new THREE.Group(); th.position.set(x, -0.05, 0); parent.add(th);
    const up = new THREE.Mesh(new THREE.BoxGeometry(0.22, 0.5, 0.22), toon(0x2b2b3d));
    up.position.y = -0.25; up.castShadow = true; th.add(up); addOutline(up, 1.05);
    const kn = new THREE.Group(); kn.position.y = -0.5; th.add(kn);
    const lo = new THREE.Mesh(new THREE.BoxGeometry(0.2, 0.5, 0.2), toon(0x2b2b3d));
    lo.position.y = -0.25; lo.castShadow = true; kn.add(lo); addOutline(lo, 1.05);
    const foot = new THREE.Mesh(new THREE.BoxGeometry(0.22, 0.16, 0.4), toon(0x1a1a24));
    foot.position.set(0, -0.5, 0.1); kn.add(foot);
    return th;
  }

  setFacing(angleY) { this.root.rotation.y = angleY; }
  get position() { return this.root.position; }

  triggerAttack(type, duration) { this.attack = { type, t: 0, dur: duration || 0.4 }; }
  hit() { this.hitReact = 1; }

  update(dt, o) {
    this.t += dt;
    if (this.dead) return;
    const j = this.j;
    const sp = o.speed01 || 0;
    this.phase += dt * (o.moving ? 5 + sp * 7 : 1.5);
    const amp = 0.5 * Math.max(0.2, sp);
    const swing = Math.sin(this.phase) * amp;

    j.thighL.rotation.x = damp(j.thighL.rotation.x, swing, 10, dt);
    j.thighR.rotation.x = damp(j.thighR.rotation.x, -swing, 10, dt);
    j.kneeL.rotation.x = damp(j.kneeL.rotation.x, Math.max(0, -swing) * 0.8 + 0.05, 10, dt);
    j.kneeR.rotation.x = damp(j.kneeR.rotation.x, Math.max(0, swing) * 0.8 + 0.05, 10, dt);

    const armSwing = -swing * 0.7;
    j.shoulderL.rotation.x = damp(j.shoulderL.rotation.x, armSwing + 0.1, 10, dt);
    j.shoulderR.rotation.x = damp(j.shoulderR.rotation.x, -armSwing + 0.1, 10, dt);
    j.elbowL.rotation.x = damp(j.elbowL.rotation.x, 0.1, 10, dt);
    j.elbowR.rotation.x = damp(j.elbowR.rotation.x, 0.1, 10, dt);

    j.spine.rotation.x = damp(j.spine.rotation.x, Math.sin(this.t * 2) * 0.03, 6, dt);
    j.chest.rotation.y = Math.sin(this.t * 1.3) * 0.05;

    if (this.hitReact > 0) {
      this.hitReact -= dt * 3;
      const h = Math.max(0, this.hitReact);
      j.spine.rotation.x -= 0.4 * h;
      j.chest.rotation.x -= 0.2 * h;
      j.head.rotation.x -= 0.3 * h;
    }

    if (this.attack) {
      this.attack.t += dt;
      const p = Math.min(1, this.attack.t / this.attack.dur);
      this._pose(this.attack.type, easeInOut(p), p);
      if (this.attack.t >= this.attack.dur) this.attack = null;
    }

    if (this.charging) {
      j.shoulderL.rotation.x = -1.4; j.shoulderR.rotation.x = -1.4;
      j.elbowL.rotation.x = -0.4; j.elbowR.rotation.x = -0.4;
      j.spine.rotation.y = 0;
    }
  }

  _pose(type, e, p) {
    const j = this.j;
    switch (type) {
      case 'punch': case 'slash':
        j.shoulderR.rotation.x = -e * 2.2;
        j.elbowR.rotation.x = (1 - e) * 0.8;
        j.shoulderL.rotation.x = 0.3;
        j.spine.rotation.y = e * 0.3;
        break;
      case 'beam': case 'cast':
        j.shoulderR.rotation.x = -1.6; j.elbowR.rotation.x = -0.2;
        j.shoulderL.rotation.x = -1.6; j.elbowL.rotation.x = -0.2;
        j.spine.rotation.y = e * 0.1;
        break;
      case 'kick':
        j.thighR.rotation.x = -e * 1.6;
        j.kneeR.rotation.x = (1 - e) * 1.0;
        j.spine.rotation.x = -0.2 * e;
        break;
      case 'spin':
        j.chest.rotation.y = Math.sin(p * Math.PI * 4) * e * 0.6;
        break;
      case 'lunge':
        j.spine.rotation.x = 0.3 * e;
        j.shoulderR.rotation.x = -1.8 * e;
        break;
      default:
        j.shoulderR.rotation.x = -e * 1.5;
    }
  }

  handWorld(target) {
    this.handR.getWorldPosition(target);
    return target;
  }

  // world positions of major segments, for death scatter
  scatterPoints() {
    const v = new THREE.Vector3();
    const out = [];
    [this.j.chest, this.j.head, this.j.shoulderL, this.j.shoulderR, this.j.thighL, this.j.thighR].forEach((g) => {
      g.getWorldPosition(v);
      out.push(v.clone());
    });
    return out;
  }
}

export function buildBoss() {
  const c = new Character({ body: 0x3f6212, hair: 0x1a2e05, scale: 2.6 });
  const spike = new THREE.Mesh(new THREE.ConeGeometry(0.3, 1.2, 6), toon(0xd9f99d));
  spike.position.y = 3.1; c.root.add(spike); addOutline(spike, 1.05);
  const eye = new THREE.Mesh(new THREE.SphereGeometry(0.09, 6, 6), new THREE.MeshBasicMaterial({ color: 0xff2222 }));
  eye.position.set(0, 2.25, 0.3); c.root.add(eye);
  return c;
}
