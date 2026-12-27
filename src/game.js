// Core game orchestrator: state machine, hero/enemy logic, 48-move combat,
// AI, wave survival, camera, cinematic intro, and the fixed-timestep loop.
import * as THREE from 'three';
import { CONFIG, STYLES, MOVES, LORE, PALETTE } from './config.js';
import { Character, buildBoss } from './character.js';
import { sfx, startBGM, stopBGM } from './audio.js';
import { clamp, dist2D } from './util.js';

export class Game {
  constructor({ scene, camera, renderer, ui, world, effects, input, scarf }) {
    this.scene = scene; this.camera = camera; this.renderer = renderer;
    this.ui = ui; this.world = world; this.fx = effects; this.input = input; this.scarf = scarf;

    this.state = 'title';
    this.perf = 0; this.camAngle = 0; this.shake = 0; this.hitstop = 0;
    this.wave = 0; this.score = 0; this.bestCombo = 0; this.combo = 0; this.comboT = 0;
    this.breather = 0; this.spawnQueue = []; this.spawnT = 0;
    this.cineT = 0; this.cineIdx = -1;
    this.enemies = []; this.snaps = []; this.snapT = 0;
    for (let i = 0; i < CONFIG.SNAPSHOT_DEEP; i++) this.snaps.push([]);
    this.dashRecent = 0;

    // Hero
    this.heroChar = new Character({ body: PALETTE.heroBody, hair: PALETTE.heroHair, scale: 1, scarf: PALETTE.heroScarf });
    scene.add(this.heroChar.root);
    this.hero = {
      hp: 100, maxhp: 100, ki: 100, ult: 0, style: 0,
      vel: new THREE.Vector3(), grounded: true, iframe: 0, block: false,
      buffs: {}, cds: {}, comboStep: 0, atkT: 0, charge: 0, charging: false, dead: false,
      pos: this.heroChar.root.position,
    };
    this.heroChar.root.position.set(0, 0, 8);

    this._v1 = new THREE.Vector3(); this._v2 = new THREE.Vector3(); this._v3 = new THREE.Vector3();
    this.registerInput();
  }

  // ---------- input ----------
  registerInput() {
    this.input.onKeyDown((k) => {
      this.perf = performance.now() / 1000;
      if (k === '`') { this.toggleCheat(); return; }
      if (this.state === 'title' && (k === 'ENTER' || k === ' ')) { this.startCine(); return; }
      if (this.state === 'cine' && (k === 'ENTER' || k === ' ')) { this.endCine(); return; }
      if (this.state === 'over' && k === 'ENTER') { this.restart(); return; }
      if (k === 'ESCAPE') {
        if (this.state === 'play') this.pause(); else if (this.state === 'pause') this.resume();
        return;
      }
      if (this.state !== 'play') return;
      const h = this.hero;
      if (k >= '1' && k <= '6') { h.style = parseInt(k) - 1; this.ui.buildDock(h.style); this.ui.banner(STYLES[h.style], '#ffc37a'); sfx('cast'); return; }
      this.input.pushHistory(k, this.perf);
      const rec = (s) => this.input.recentCount(s, 1.4, this.perf);
      if (k === 'X' && h.style === 0 && rec('Z') >= 2) { this.castMove(0, 7); return; }
      if (k === 'Z') {
        if (h.style === 2 && rec('Z') >= 3) { this.castMove(2, 7); return; }
        if (h.style === 5 && rec('Z') >= 4) { this.castMove(5, 7); return; }
        if (h.style === 3 && this.dashRecent > 0) { this.castMove(3, 7); return; }
        this.lightCombo(); return;
      }
      if (k === 'W' && rec('W') >= 2) {
        if (h.style === 4) { this.castMove(4, 7); return; }
        if (h.style === 3) { this.castMove(3, 3); return; }
      }
      const map = { X: 0, R: 1, C: 2, V: 3, G: 4, T: 5, B: 6 };
      if (map[k] !== undefined) this.castMove(h.style, map[k]);
      if (k === 'Q' && h.style === 1) this.castMove(1, 7);
    });
  }

  toggleCheat() { document.getElementById('cheat').classList.toggle('hidden'); }
  pause() { this.state = 'pause'; document.getElementById('pause').classList.remove('hidden'); }
  resume() { this.state = 'play'; document.getElementById('pause').classList.add('hidden'); }

  // ---------- flow ----------
  startCine() {
    this.state = 'cine'; this.cineT = 0; this.cineIdx = -1;
    document.getElementById('title').classList.add('hidden');
    document.getElementById('cine').classList.remove('hidden');
    document.getElementById('hud').classList.remove('hidden');
    this.ui.buildDock(0);
    startBGM();
  }
  endCine() {
    if (this.state !== 'cine') return;
    this.state = 'play';
    document.getElementById('cine').classList.add('hidden');
    document.getElementById('nameCard').classList.add('hidden');
    this.ui.banner('ROUND 1 — FIGHT!', '#fde68a');
    this.startWave(1);
  }
  startWave(n) {
    this.wave = n; this.spawnQueue = [];
    const count = 4 + 2 * n;
    for (let i = 0; i < count; i++) this.spawnQueue.push(false);
    if (n % 3 === 0) this.spawnQueue.push(true);
    this.spawnT = 0; this.ui.banner('WAVE ' + n, '#ffc37a');
  }
  nextWave() { this.breather = 2.6; this.hero.hp = Math.min(this.hero.maxhp, this.hero.hp + 20); this.ui.banner('+20 HP — NEXT WAVE', '#a7f3d0'); }
  gameOver() {
    this.state = 'over';
    document.getElementById('overStats').innerHTML =
      `Score: <b>${this.score}</b><br>Wave reached: <b>${this.wave}</b><br>Best combo: <b>${this.bestCombo}</b><br>Shades banished: ${this.score}`;
    document.getElementById('over').classList.remove('hidden');
    stopBGM();
  }
  restart() {
    for (const e of this.enemies) this.scene.remove(e.mesh);
    this.enemies = [];
    Object.assign(this.hero, { hp: 100, ki: 100, ult: 0, dead: false, buffs: {}, cds: {} });
    this.hero.vel.set(0, 0, 0); this.hero.pos.set(0, 0, 8);
    this.score = 0; this.combo = 0; this.bestCombo = 0; this.wave = 0;
    this.heroChar.root.visible = true;
    document.getElementById('over').classList.add('hidden');
    document.getElementById('pause').classList.add('hidden');
    this.state = 'play'; startBGM(); this.startWave(1);
  }

  // ---------- combat helpers ----------
  nearestEnemy() {
    let best = null, bd = 1e9;
    for (const e of this.enemies) { if (e.dead) continue; const d = dist2D(this.hero.pos, e.mesh.position); if (d < bd) { bd = d; best = e; } }
    return best;
  }
  facingDir() { return this._v3.set(Math.sin(this.heroChar.root.rotation.y), 0, Math.cos(this.heroChar.root.rotation.y)); }
  aoeDamage(pos, radius, dmg, dir, power, up, color) {
    for (const e of this.enemies) {
      if (e.dead) continue;
      if (dist2D(pos, e.mesh.position) <= radius) {
        this._v1.copy(e.mesh.position).sub(pos).normalize();
        this.damageEnemy(e, dmg, this._v1, power || 6, up || 4, { color });
      }
    }
  }
  coneDamage(dmg, range, arc, color) {
    const f = this.facingDir().clone();
    for (const e of this.enemies) {
      if (e.dead) continue;
      this._v1.copy(e.mesh.position).sub(this.hero.pos);
      const d = this._v1.length(); if (d > range) continue;
      this._v1.normalize();
      if (this._v1.dot(f) > Math.cos(arc / 2)) this.damageEnemy(e, dmg, this._v1, 5, 3, { color, lifesteal: true });
    }
  }
  rayDamage(pos, dir, len, width, dmg, color) {
    let hit = false;
    for (const e of this.enemies) {
      if (e.dead) continue;
      this._v1.copy(e.mesh.position).sub(pos);
      const along = this._v1.dot(dir);
      if (along < 0 || along > len) continue;
      this._v2.copy(dir).multiplyScalar(along);
      const perp = this._v1.sub(this._v2).length();
      if (perp < width) { this.damageEnemy(e, dmg, dir, 8, 5, { color }); hit = true; }
    }
    return hit;
  }
  stunAll(dur, radius) {
    for (const e of this.enemies) {
      if (e.dead) continue;
      if (!radius || dist2D(this.hero.pos, e.mesh.position) <= radius) e.stun = Math.max(e.stun, dur);
    }
  }

  damageEnemy(e, dmg, dir, power, up, opts) {
    if (e.dead) return; opts = opts || {};
    let mult = 1;
    if (this.hero.buffs.frenzy) mult *= 1.6;
    if (this.hero.buffs.overdrive) mult *= 1.4;
    if (this.hero.buffs.kaio) mult *= 1.3;
    const final = dmg * mult;
    if (opts.lifesteal) this.hero.hp = Math.min(this.hero.maxhp, this.hero.hp + final * 0.3);
    e.hp -= final; e.hitFlash = 0.12; e.char.hit();
    this.combo++; this.comboT = 2.5; this.bestCombo = Math.max(this.bestCombo, this.combo);
    this.hero.ult = Math.min(100, this.hero.ult + final * 0.35);
    this.hero.ki = Math.min(100, this.hero.ki + final * 0.08);
    if (dir && power) { e.vel.x += dir.x * power; e.vel.z += dir.z * power; e.vel.y += (up || 0); e.stun = Math.max(e.stun, 0.35); e.launch = (up || 0) > 4; }
    this.fx.sparks(e.mesh.position, opts.color || 0xffd97a, 6, 7); sfx('hit');
    if (e.hp <= 0) {
      e.dead = true;
      const pts = e.char.scatterPoints();
      this.fx.chunks(pts, e.boss, e.boss ? 0x3f6212 : 0x4c1d95);
      this.score += e.boss ? 500 : 100;
      if (e.boss) { this.ui.banner('BOSS DOWN! +500', '#fde68a'); }
      this.ui.dmgPop('+' + (e.boss ? 500 : 100));
    } else this.ui.dmgPop(Math.round(final) + '');
  }
  damageHero(dmg, dir) {
    const h = this.hero; if (h.iframe > 0 || h.dead) return;
    let mult = 1;
    if (h.buffs.harden) mult *= 0.25;
    if (h.buffs.domain) mult *= 0.5;
    if (h.block && h.grounded) mult *= 0.3;
    if (h.buffs.counter || h.buffs.read) { mult = 0; this.ui.banner('COUNTER!', '#7dd3fc'); sfx('block'); }
    h.hp -= dmg * mult; this.combo = 0; this.shake = Math.max(this.shake, 0.25); sfx('hit');
    if (dir) { h.vel.x += dir.x * 4; h.vel.z += dir.z * 4; }
    if (h.hp <= 0) { h.hp = 0; h.dead = true; this.heroChar.root.visible = false; this.gameOver(); }
  }

  lightCombo() {
    const h = this.hero; if (h.atkT > 0) return;
    h.atkT = 0.32; h.comboStep = (h.comboStep + 1) % 3;
    const dmg = [8, 8, 15][h.comboStep];
    this.heroChar.triggerAttack('slash', 0.32);
    setTimeout(() => { if (this.state === 'play') this.aoeDamage(h.pos, 4.5, dmg, null, 6, 3, 0xffffff); sfx('slash'); }, 60);
  }

  castMove(style, slot) {
    const def = MOVES[style][slot]; const key = style * 8 + slot;
    const h = this.hero;
    if (h.dead || this.state !== 'play') return false;
    if (h.cds[key] > 0) return false;
    if (h.ki < def.ki) { this.ui.banner('NOT ENOUGH KI', '#7dd3fc'); return false; }
    if (def.ult && h.ult < 40) { this.ui.banner('ULT METER LOW — DEAL DAMAGE', '#f0abfc'); return false; }
    h.ki -= def.ki; h.cds[key] = def.cd; if (def.ult) h.ult = Math.max(0, h.ult - 40);
    this.ui.banner(def.n + '!', '#ffc37a'); sfx(def.ult ? 'ult' : 'cast');
    const f = this.facingDir().clone();
    const hp = this.heroChar.root.position.clone(); hp.y = 1.4;
    this.heroChar.handWorld(this._v1); const hand = this._v1.clone();
    let e;
    switch (style * 8 + slot) {
      // CURSE
      case 0: this.fx.field(this.hero.pos, 0x38bdf8, 12, 3, 'attract'); this.fx.ring(this.hero.pos, 0x38bdf8, 12); this.heroChar.triggerAttack('cast', 0.5); break;
      case 1: this.fx.ring(this.hero.pos, 0xef4444, 11); this.aoeDamage(this.hero.pos, 11, 30, null, 14, 9, 0xef4444); this.shake = 0.4; this.heroChar.triggerAttack('lunge', 0.4); break;
      case 2: this.fx.fireProj(hand, f, 26, 75, 0xa855f7, 0, true); this.fx.beam(hp, f, 20, 0xa855f7, 0.5); this.heroChar.triggerAttack('cast', 0.5); break;
      case 3: h.buffs.infinity = 2; this.fx.field(this.hero.pos, 0x38bdf8, 5, 2, 'stagger'); this.heroChar.triggerAttack('cast', 0.4); break;
      case 4: this.fx.fireProj(hand, f, 20, 18, 0x38bdf8, 2.2); this.fx.fireProj(hand, this._v2.set(-f.z, 0, f.x), 20, 18, 0x38bdf8, 2.2); this.heroChar.triggerAttack('cast', 0.4); break;
      case 5: h.buffs.domain = 6; this.fx.field(this.hero.pos, 0xa78bfa, 10, 6, 'domain'); this.heroChar.triggerAttack('cast', 0.4); break;
      case 6: this.stunAll(3); this.aoeDamage(this.hero.pos, 16, 40, null, 4, 2, 0xa855f7); this.fx.field(this.hero.pos, 0x1e1b4b, 16, 3, 'void'); this.heroChar.triggerAttack('cast', 0.6); break;
      case 7: this.heroChar.triggerAttack('punch', 0.4); for (let i = 0; i < 3; i++) setTimeout(() => { this.aoeDamage(this.hero.pos, 5, 20, null, 10, 6, 0x111111); sfx('boom'); }, i * 140); break;
      // GHOUL
      case 8: this.heroChar.triggerAttack('slash', 0.4); this.coneDamage(12, 7, 1.4, 0x84cc16); setTimeout(() => this.coneDamage(12, 7, 1.4, 0x84cc16), 80); setTimeout(() => this.coneDamage(12, 7, 1.4, 0x84cc16), 160); break;
      case 9: e = this.nearestEnemy(); if (e) { this._v1.copy(e.mesh.position).sub(this.hero.pos).normalize(); e.vel.addScaledVector(this._v1, -14); e.stun = Math.max(e.stun, 1.2); } this.heroChar.triggerAttack('lunge', 0.4); break;
      case 10: this.fx.ring(this.hero.pos, 0x84cc16, 8); this.aoeDamage(this.hero.pos, 8, 25, null, 10, 7, 0x84cc16); this.heroChar.triggerAttack('spin', 0.5); break;
      case 11: this.heroChar.triggerAttack('cast', 0.5); for (let i = 0; i < 8; i++) { const a = i / 8 * Math.PI * 2; this.fx.fireProj(hand, this._v2.set(Math.cos(a), 0, Math.sin(a)), 18, 14, 0x84cc16, 0, true); } break;
      case 12: e = this.nearestEnemy(); if (e && e.hp < e.maxhp * 0.25) { this.damageEnemy(e, 9999, null, 0, 0, { color: 0xef4444, lifesteal: true }); this.ui.banner('EXECUTED!', '#ef4444'); } else if (e) this.damageEnemy(e, 15, null, 4, 2, { color: 0xef4444, lifesteal: true }); this.heroChar.triggerAttack('slash', 0.4); break;
      case 13: h.buffs.counter = 4; this.heroChar.triggerAttack('cast', 0.4); break;
      case 14: h.buffs.frenzy = 8; h.buffs.lifesteal = 8; this.heroChar.triggerAttack('cast', 0.4); break;
      case 15: this.fx.field(this.hero.pos, 0x84cc16, 6, 4, 'wall'); h.buffs.wall = 4; this.heroChar.triggerAttack('cast', 0.4); break;
      // KAIJU
      case 16: this.fx.ring(this.hero.pos, 0xfacc15, 13); this.aoeDamage(this.hero.pos, 13, 20, null, 12, 8, 0xfacc15); this.shake = 0.5; this.heroChar.triggerAttack('lunge', 0.4); break;
      case 17: h.buffs.harden = 4; this.heroChar.triggerAttack('cast', 0.3); break;
      case 18: this.fx.beam(hp, f, 30, 0xf97316, 1.6); this.rayDamage(hp, f, 30, 2.2, 40, 0xf97316); this.shake = 0.3; this.heroChar.triggerAttack('beam', 0.6); break;
      case 19: this.fx.ring(this.hero.pos, 0x84cc16, 9); this.aoeDamage(this.hero.pos, 9, 22, null, 13, 6, 0x84cc16); this.heroChar.triggerAttack('spin', 0.5); break;
      case 20: this.fx.beam(hp, f, 40, 0x22d3ee, 0.3); this.rayDamage(hp, f, 40, 1.2, 50, 0x22d3ee); sfx('beam'); this.heroChar.triggerAttack('beam', 0.6); break;
      case 21: this.stunAll(2, 20); this.ui.banner('KAIJU ROAR!', '#facc15'); sfx('roar'); this.heroChar.triggerAttack('cast', 0.5); break;
      case 22: this.fx.ring(this.hero.pos, 0xf97316, 16); this.aoeDamage(this.hero.pos, 16, 35, null, 14, 10, 0xf97316); h.buffs.speed = 6; this.heroChar.triggerAttack('spin', 0.5); break;
      case 23: e = this.nearestEnemy(); if (e) { this._v1.copy(e.mesh.position).sub(this.hero.pos).normalize(); this.damageEnemy(e, 35, this._v1, 16, 10, { color: 0xfacc15 }); for (let i = 0; i < 6; i++) this.fx.sparks(e.mesh.position, 0x78716c, 2, 5); } this.heroChar.triggerAttack('lunge', 0.4); break;
      // SAIYAN
      case 24: for (let i = 0; i < 3; i++) this.fx.fireProj(hand, this._v2.set(f.x + (Math.random() - 0.5) * 0.6, 0, f.z + (Math.random() - 0.5) * 0.6), 22, 16, 0xfde047, 2.2); this.heroChar.triggerAttack('cast', 0.4); break;
      case 25: h.buffs.kaio = 6; this.heroChar.triggerAttack('cast', 0.3); break;
      case 26: h.charging = true; h.charge = 0; this.ui.banner('CHARGING...', '#fde047'); this.heroChar.triggerAttack('cast', 0.2); break;
      case 27: e = this.nearestEnemy(); if (e) { this.hero.pos.copy(e.mesh.position); this.hero.pos.x -= Math.sin(this.heroChar.root.rotation.y) * 2; this.hero.pos.z -= Math.cos(this.heroChar.root.rotation.y) * 2; this.hero.vel.set(0, 0, 0); this.fx.ghost(this.heroChar.root); sfx('tele'); } this.heroChar.triggerAttack('cast', 0.3); break;
      case 28: this.fx.fireProj(hand, f, 30, 30, 0xfde047, 0, true); this.heroChar.triggerAttack('cast', 0.4); break;
      case 29: this.stunAll(1.5, 14); this.fx.field(this.hero.pos, 0xfde047, 14, 1, 'blind'); this.heroChar.triggerAttack('cast', 0.4); break;
      case 30: this.fx.ring(this.hero.pos, 0x38bdf8, 20); this.aoeDamage(this.hero.pos, 20, 150, null, 6, 4, 0x38bdf8); this.shake = 0.6; this.heroChar.triggerAttack('cast', 0.6); break;
      case 31: this.hero.vel.copy(f).multiplyScalar(28); this.heroChar.triggerAttack('lunge', 0.4); for (let i = 0; i < 3; i++) setTimeout(() => { this.aoeDamage(this.hero.pos, 6, 15, null, 8, 5, 0xfde047); this.fx.ghost(this.heroChar.root); }, i * 120); break;
      // VALKYRIE
      case 32: this.fx.fireProj(hand, f, 24, 55, 0xe2e8f0, 0, true); this.heroChar.triggerAttack('slash', 0.4); break;
      case 33: h.buffs.dodge = 5; this.heroChar.triggerAttack('cast', 0.3); break;
      case 34: h.buffs.parry = 4; this.heroChar.triggerAttack('cast', 0.4); break;
      case 35: { const hb = this.fx.fireProj(hand, f, 26, 25, 0xe2e8f0, 0, true); if (hb) setTimeout(() => { if (hb.active) hb.vel.multiplyScalar(-1); }, 600); this.heroChar.triggerAttack('cast', 0.4); break; }
      case 36: h.buffs.overdrive = 8; this.heroChar.triggerAttack('cast', 0.3); break;
      case 37: h.buffs.regen = 10; this.heroChar.triggerAttack('cast', 0.3); break;
      case 38: e = this.nearestEnemy(); if (e && e.hp < e.maxhp * 0.35) { this.damageEnemy(e, 9999, null, 0, 0, { color: 0xe2e8f0 }); this.ui.banner('RAGNAROK EXECUTION!', '#fff'); } else if (e) this.damageEnemy(e, 30, null, 8, 5, { color: 0xe2e8f0 }); this.heroChar.triggerAttack('slash', 0.4); break;
      case 39: this.hero.vel.y = 14; this.hero.vel.x += f.x * 10; this.hero.vel.z += f.z * 10; this.heroChar.triggerAttack('lunge', 0.4); setTimeout(() => this.aoeDamage(this.hero.pos, 8, 20, null, 10, 6, 0xe2e8f0), 350); break;
      // DELINQUENT
      case 40: this.hero.vel.copy(f).multiplyScalar(24); this.heroChar.triggerAttack('kick', 0.4); setTimeout(() => this.aoeDamage(this.hero.pos, 5, 25, null, 12, 11, 0xfacc15), 180); break;
      case 41: h.buffs.read = 4; this.heroChar.triggerAttack('cast', 0.3); break;
      case 42: this.timeLeap(); this.heroChar.triggerAttack('cast', 0.3); break;
      case 43: this.heroChar.triggerAttack('spin', 0.5); for (let i = 0; i < 5; i++) setTimeout(() => { this.fx.ring(this.hero.pos, 0xfacc15, 7); this.aoeDamage(this.hero.pos, 7, 8, null, 8, 5, 0xfacc15); }, i * 110); break;
      case 44: e = this.nearestEnemy(); if (e) { this._v1.copy(e.mesh.position).sub(this.hero.pos).normalize(); this.damageEnemy(e, 30, this._v1, 6, 16, { color: 0xfacc15 }); } this.heroChar.triggerAttack('lunge', 0.4); break;
      case 45: this.fx.field(this.hero.pos, 0xfacc15, 12, 5, 'slow'); this.heroChar.triggerAttack('cast', 0.4); break;
      case 46: this.heroChar.triggerAttack('beam', 0.6); for (let i = 0; i < 5; i++) { const off = this._v2.set(f.x * i * 3, 0, f.z * i * 3); this.fx.beam(hp.clone().add(off), f, 18, 0xfacc15, 0.6); this.rayDamage(hp.clone().add(off), f, 18, 1.5, 20, 0xfacc15); } break;
      case 47: this.fx.ring(this.hero.pos, 0xfacc15, 12); this.aoeDamage(this.hero.pos, 12, 30, null, 16, 8, 0xfacc15); this.heroChar.triggerAttack('spin', 0.5); break;
    }
    return true;
  }

  timeLeap() {
    const idx = Math.max(0, this.snaps.length - 21);
    for (const e of this.enemies) {
      if (e.dead) continue;
      const s = this.snaps[idx][this.enemies.indexOf(e)];
      if (s) e.mesh.position.copy(s);
    }
    this.ui.banner('TIME LEAP!', '#facc15'); sfx('tele');
  }

  // ---------- enemies ----------
  spawnEnemy(isBoss) {
    const char = isBoss ? buildBoss() : new Character({ body: PALETTE.enemyBody, hair: PALETTE.enemyHair, scale: 1 });
    const portal = this.world.portals[Math.floor(Math.random() * 4)];
    char.root.position.set(portal.position.x, 0, portal.position.z);
    this.scene.add(char.root);
    const hp = isBoss ? CONFIG.BOSS_BASE_HP(this.wave) : CONFIG.ENEMY_BASE_HP(this.wave);
    const e = { char, mesh: char.root, hp, maxhp: hp, vel: new THREE.Vector3(), stun: 0, launch: false, windup: 0, atkCd: 0, boss: !!isBoss, dead: false, enraged: false };
    this.enemies.push(e);
    this.fx.sparks(char.root.position, 0xa855f7, 10, 6);
    if (isBoss) document.getElementById('bossWrap').classList.remove('hidden');
    return e;
  }

  // ---------- per-step updates ----------
  updateHero(dt) {
    const h = this.hero;
    h.ki = Math.min(100, h.ki + 14 * dt); this.dashRecent -= dt;
    for (const k in h.cds) if (h.cds[k] > 0) h.cds[k] -= dt;
    for (const b in h.buffs) if (h.buffs[b] > 0) h.buffs[b] -= dt;
    if (h.buffs.kaio > 0) h.hp -= 2 * dt;
    if (h.buffs.regen > 0) h.hp = Math.min(h.maxhp, h.hp + 3 * dt);
    if (h.hp <= 0 && !h.dead) { h.hp = 0; h.dead = true; this.heroChar.root.visible = false; this.gameOver(); }
    h.iframe -= dt; h.atkT -= dt; this.comboT -= dt; if (this.comboT <= 0) this.combo = 0;
    h.block = !!this.input.held('Q');

    if (h.charging) {
      this.heroChar.charging = true;
      h.charge += dt; this.fx.sparks(h.pos, 0xfde047, 2, 4);
      if (h.charge > 1.2) {
        h.charging = false; this.heroChar.charging = false;
        const dmg = 55 + (h.charge / 1.2) * 70; const f = this.facingDir().clone();
        const hp = this.heroChar.root.position.clone(); hp.y = 1.4;
        this.fx.beam(hp, f, 32, 0x38bdf8, 1.2); this.rayDamage(hp, f, 32, 2.5, dmg, 0x38bdf8); sfx('beam'); this.shake = 0.4;
      }
    } else this.heroChar.charging = false;

    const speed = h.buffs.speed > 0 ? 11 : 7.5;
    let mx = 0, mz = 0;
    if (this.input.held('W')) mz -= 1;
    if (this.input.held('S')) mz += 1;
    if (this.input.held('A')) mx -= 1;
    if (this.input.held('D')) mx += 1;
    const len = Math.sqrt(mx * mx + mz * mz);
    let moving = len > 0;
    if (len > 0) {
      mx /= len; mz /= len;
      const ca = this.camAngle;
      const wx = mx * Math.cos(ca) - mz * Math.sin(ca);
      const wz = -mx * Math.sin(ca) - mz * Math.cos(ca);
      h.vel.x += wx * speed * dt * 6; h.vel.z += wz * speed * dt * 6;
      this.heroChar.setFacing(Math.atan2(wx, wz));
    }
    if (this.input.held('SHIFT') && h.grounded && h.iframe <= 0) {
      h.vel.x *= 3; h.vel.z *= 3; h.iframe = 0.35; this.dashRecent = 0.4; this.fx.ghost(this.heroChar.root); sfx('dash');
    }
    if (this.input.held(' ')) { if (h.grounded) { h.vel.y = 11; h.grounded = false; } }
    h.vel.y += CONFIG.GRAV * dt;
    h.pos.addScaledVector(h.vel, dt);
    if (h.pos.y <= 0) { h.pos.y = 0; h.vel.y = 0; h.grounded = true; }
    const d = Math.sqrt(h.pos.x * h.pos.x + h.pos.z * h.pos.z);
    if (d > CONFIG.ARENA_RADIUS) { h.pos.x *= CONFIG.ARENA_RADIUS / d; h.pos.z *= CONFIG.ARENA_RADIUS / d; }
    h.vel.x *= Math.pow(0.001, dt); h.vel.z *= Math.pow(0.001, dt);
    h.pos.y += Math.abs(Math.sin(this.perf * 10)) * 0.08 * (moving ? 1 : 0);
    this.heroChar.update(dt, { moving, speed01: len, grounded: h.grounded, t: this.perf });
  }

  updateEnemies(dt) {
    this.snapT += dt;
    if (this.snapT >= CONFIG.SNAPSHOT_DT) {
      this.snapT = 0; const arr = [];
      for (const e of this.enemies) arr.push(e.mesh.position.clone());
      this.snaps.push(arr); if (this.snaps.length > CONFIG.SNAPSHOT_DEEP) this.snaps.shift();
    }
    for (let i = this.enemies.length - 1; i >= 0; i--) {
      const e = this.enemies[i]; if (e.dead) { this.scene.remove(e.mesh); this.enemies.splice(i, 1); continue; }
      e.stun -= dt; e.atkCd -= dt;
      if (e.stun <= 0) {
        const d = dist2D(e.mesh.position, this.hero.pos);
        this._v1.copy(this.hero.pos).sub(e.mesh.position); this._v1.y = 0; this._v1.normalize();
        const spd = e.boss ? (e.enraged ? 4.5 : 3) : 2.2;
        if (e.boss && e.hp < e.maxhp * 0.3 && !e.enraged) { e.enraged = true; this.ui.banner('BOSS ENRAGED!', '#ff5a7a'); }
        if (e.windup > 0) {
          e.windup -= dt; e.mesh.scale.setScalar((e.boss ? 2.6 : 1) * (1 + Math.sin(this.perf * 30) * 0.06));
          if (e.windup <= 0) { e.vel.addScaledVector(this._v1, e.boss ? 16 : 10); e.vel.y = 4; }
        } else if (d > 3.2) {
          e.mesh.position.addScaledVector(this._v1, spd * dt);
          e.char.setFacing(Math.atan2(this._v1.x, this._v1.z));
        } else if (e.atkCd <= 0) {
          e.windup = 0.5; e.atkCd = e.boss ? 1.6 : 1.4;
          const en = e;
          setTimeout(() => { if (!en.dead && this.state === 'play' && dist2D(en.mesh.position, this.hero.pos) < 4.5) this.damageHero(en.boss ? 16 : 9, this._v1.copy(this.hero.pos).sub(en.mesh.position).normalize()); }, 500);
        }
      }
      e.mesh.position.addScaledVector(e.vel, dt); e.vel.y += CONFIG.GRAV * dt;
      if (e.mesh.position.y < 0) { e.mesh.position.y = 0; e.vel.y = 0; }
      const dd = Math.sqrt(e.mesh.position.x * e.mesh.position.x + e.mesh.position.z * e.mesh.position.z);
      if (dd > CONFIG.ARENA_RADIUS) { e.mesh.position.x *= CONFIG.ARENA_RADIUS / dd; e.mesh.position.z *= CONFIG.ARENA_RADIUS / dd; }
      e.mesh.position.y += Math.abs(Math.sin(this.perf * 6 + i)) * 0.15;
      e.char.update(dt, { moving: e.vel.length() > 0.5, speed01: 0.6, grounded: true, t: this.perf });
      if (e.boss) { /* boss bar handled in HUD */ }
      e.hitFlash -= dt;
      if (e.hitFlash > 0) e.mesh.position.y += 0.1;
    }
  }

  updateProjectiles(dt) {
    for (const p of this.fx.projPool) {
      if (!p.active) continue;
      p.life -= dt; if (p.life <= 0) { p.active = false; p.mesh.visible = false; continue; }
      if (p.homing > 0 && p.fromHero) {
        let best = null, bd = 1e9;
        for (const e of this.enemies) { if (e.dead) continue; const dd = p.mesh.position.distanceTo(e.mesh.position); if (dd < bd) { bd = dd; best = e; } }
        if (best) { this._v1.copy(best.mesh.position); this._v1.y += 1.2; this._v1.sub(p.mesh.position).normalize(); p.vel.lerp(this._v1.multiplyScalar(p.vel.length()), 2.2 * dt); }
      }
      p.mesh.position.addScaledVector(p.vel, dt);
      this.fx.sparks(p.mesh.position, p.mesh.material.color.getHex(), 1, 2);
      if (p.fromHero) {
        for (const e of this.enemies) {
          if (e.dead) continue; if (p.hitSet[e.mesh.uuid]) continue;
          if (p.mesh.position.distanceTo(e.mesh.position) < 1.6) {
            this.damageEnemy(e, p.dmg, p.vel.clone().normalize(), 6, 4, {});
            if (!p.pierce) { p.active = false; p.mesh.visible = false; break; }
            p.hitSet[e.mesh.uuid] = 1;
          }
        }
      } else if (p.mesh.position.distanceTo(this.hero.pos) < 1.6) { this.damageHero(p.dmg, null); p.active = false; p.mesh.visible = false; }
    }
    // beam ticks
    for (const bm of this.fx.beams) { bm.tick -= dt; if (bm.tick <= 0) { bm.tick = 0.22; this.rayDamage(bm.pos, bm.dir, bm.len, 1.5, bm.dmg || 0, bm.mesh.material.color.getHex()); } }
  }

  updateFields(dt) {
    for (const fd of this.fx.fields) {
      if (fd.kind === 'attract') {
        for (const e of this.enemies) {
          if (e.dead) continue;
          this._v1.copy(fd.pos).sub(e.mesh.position); const dd = this._v1.length();
          if (dd < fd.radius && dd > 1) e.mesh.position.addScaledVector(this._v1.normalize(), 6 * dt);
        }
      } else if (fd.kind === 'slow') {
        for (const e of this.enemies) { if (!e.dead && dist2D(fd.pos, e.mesh.position) < fd.radius) e.stun = Math.max(e.stun, 0.1); }
      }
    }
  }

  step(dt) {
    if (this.state === 'play') {
      this.updateHero(dt); this.updateEnemies(dt); this.updateProjectiles(dt); this.updateFields(dt);
      this.fx.update(dt, CONFIG.GRAV);
      const anchor = this._v1.set(this.heroChar.root.position.x, this.heroChar.root.position.y + 2.35, this.heroChar.root.position.z);
      this.scarf.update(dt, this.perf, anchor);
      if (this.spawnQueue.length > 0) {
        this.spawnT -= dt; if (this.spawnT <= 0) { this.spawnT = 0.8; const isB = this.spawnQueue.shift(); const en = this.spawnEnemy(isB); if (isB) this.ui.banner('KAIJU BOSS!', '#ff5a7a'); }
      } else if (this.enemies.length === 0 && !this.hero.dead) {
        if (this.breather > 0) { this.breather -= dt; if (this.breather <= 0) this.startWave(this.wave + 1); } else this.nextWave();
      }
    } else if (this.state === 'title' || this.state === 'cine' || this.state === 'over') {
      this.fx.update(dt, CONFIG.GRAV);
      this.heroChar.update(dt, { moving: false, speed01: 0, grounded: true, t: this.perf });
      const anchor = this._v1.set(this.heroChar.root.position.x, this.heroChar.root.position.y + 2.35, this.heroChar.root.position.z);
      this.scarf.update(dt, this.perf, anchor);
    }
  }

  // ---------- camera ----------
  updateCamera(dt) {
    if (this.state === 'title') {
      this.camAngle += dt * 0.12;
      this.camera.position.set(Math.sin(this.camAngle) * 22, 8, Math.cos(this.camAngle) * 22);
      this.camera.lookAt(0, 2, 0); return;
    }
    if (this.state === 'cine') {
      this.cineT += dt; const t = Math.min(1, this.cineT / 13);
      const r = 30 - 18 * t, hh = 18 - 13 * t, a = -0.6 + t * 1.2;
      this.camera.position.set(Math.sin(a) * r, hh, Math.cos(a) * r + 8);
      this.camera.lookAt(0, 1.5, 0);
      const li = Math.floor(this.cineT / 3);
      if (li !== this.cineIdx) {
        this.cineIdx = li;
        const lore = document.getElementById('lore'), nc = document.getElementById('nameCard');
        if (li < LORE.length) { lore.textContent = LORE[li]; lore.classList.remove('hidden'); nc.classList.add('hidden'); }
        else { lore.classList.add('hidden'); nc.textContent = 'KAITO — the last stylist'; nc.classList.remove('hidden'); }
      }
      if (this.cineT >= 13) this.endCine(); return;
    }
    const target = this._v1.set(this.hero.pos.x, this.hero.pos.y + 3, this.hero.pos.z);
    const back = this._v2.set(Math.sin(this.camAngle) * 11, 6, Math.cos(this.camAngle) * 11);
    this.camera.position.lerp(this._v3.copy(target).add(back), 0.06);
    if (this.shake > 0) { this.camera.position.x += (Math.random() - 0.5) * this.shake; this.camera.position.y += (Math.random() - 0.5) * this.shake; this.shake -= dt * 2; }
    this.camera.lookAt(target);
  }

  updateHUD() {
    let bossFrac = null;
    for (const e of this.enemies) if (e.boss && !e.dead) { bossFrac = e.hp / e.maxhp; break; }
    this.ui.updateHUD({
      hp: this.hero.hp, maxhp: this.hero.maxhp, ki: this.hero.ki, ult: this.hero.ult,
      wave: this.wave, score: this.score, enemies: this.enemies.length, style: this.hero.style,
      combo: this.combo, cds: this.hero.cds, bossFrac,
    });
  }

  // ---------- main loop ----------
  frame(now) {
    this.perf = now / 1000;
    if (this.hitstop > 0) { this.hitstop -= 1 / 60; this.renderer.render(this.scene, this.camera); return; }
    this.acc = (this.acc || 0) + Math.min(CONFIG.DELTA_CLAMP_MS, now - (this.last || now)) / 1000;
    this.last = now;
    let guard = 0;
    while (this.acc >= CONFIG.FIXED_DT && guard < CONFIG.MAX_SUBSTEPS) { this.acc -= CONFIG.FIXED_DT; guard++; this.step(CONFIG.FIXED_DT); }
    this.updateCamera(1 / 60);
    this.updateHUD();
    this.world.update(1 / 60, this.perf);
    this.renderer.render(this.scene, this.camera);
  }
}
