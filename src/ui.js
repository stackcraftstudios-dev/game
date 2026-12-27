// HUD + screen management. Pure DOM; driven by the Game each frame.
import { STYLES, MOVES, MOVE_KEYS } from './config.js';

export class UI {
  constructor() {
    this.el = {
      hp: document.getElementById('hpFill'),
      ki: document.getElementById('kiFill'),
      ult: document.getElementById('ultFill'),
      wave: document.getElementById('waveInfo'),
      style: document.getElementById('styleName'),
      combo: document.getElementById('combo'),
      banner: document.getElementById('banner'),
      dmg: document.getElementById('dmg'),
      dock: document.getElementById('dock'),
      bossWrap: document.getElementById('bossWrap'),
      bossFill: document.getElementById('bossFill'),
      fps: document.getElementById('fps'),
    };
    this._bannerTimer = null;
    this._dmgTimer = null;
  }

  buildDock(styleIdx) {
    const d = this.el.dock; d.innerHTML = '';
    const defs = MOVES[styleIdx];
    for (let i = 0; i < 8; i++) {
      const def = defs[i];
      const el = document.createElement('div');
      el.className = 'slot';
      el.innerHTML = `<div class="ring" id="ring${i}"><div class="sw"></div><div class="ic">${i < 7 ? MOVE_KEYS[i] : '★'}</div></div>` +
        `<div class="nm">${def.n}</div><div class="cost">${def.ki ? def.ki + ' KI' : 'ULT'}</div>`;
      d.appendChild(el);
    }
  }

  banner(text, color) {
    const b = this.el.banner;
    b.textContent = text; b.style.color = color || '#fff';
    b.classList.add('show');
    if (this._bannerTimer) clearTimeout(this._bannerTimer);
    this._bannerTimer = setTimeout(() => b.classList.remove('show'), 1100);
  }

  dmgPop(text) {
    const d = this.el.dmg;
    d.textContent = text; d.style.opacity = 1; d.style.transform = 'translate(-50%,-70%)';
    if (this._dmgTimer) clearTimeout(this._dmgTimer);
    this._dmgTimer = setTimeout(() => (d.style.opacity = 0), 350);
  }

  updateHUD(s) {
    this.el.hp.style.width = Math.max(0, s.hp / s.maxhp * 100) + '%';
    this.el.ki.style.width = s.ki + '%';
    this.el.ult.style.width = s.ult + '%';
    this.el.wave.innerHTML = `WAVE ${s.wave}<br>Score ${s.score}<br>Enemies ${s.enemies}<br>Style ${s.style + 1}/6`;
    this.el.style.textContent = STYLES[s.style];
    this.el.combo.textContent = s.combo > 1 ? s.combo + ' HIT COMBO' : '';
    for (let i = 0; i < 8; i++) {
      const ring = document.getElementById('ring' + i);
      if (!ring) continue;
      const cd = s.cds[s.style * 8 + i] || 0;
      const max = MOVES[s.style][i].cd;
      ring.classList.toggle('cd', cd > 0);
      ring.querySelector('.sw').style.setProperty('--p', (cd > 0 ? (cd / max * 100) : 0) + '%');
    }
    if (s.bossFrac != null) {
      this.el.bossWrap.classList.remove('hidden');
      this.el.bossFill.style.width = Math.max(0, s.bossFrac * 100) + '%';
    } else {
      this.el.bossWrap.classList.add('hidden');
    }
  }

  setFps(f) { this.el.fps.textContent = f + ' FPS'; }
  log(m) {
    const el = document.getElementById('cheatLog');
    if (!el) return;
    el.textContent += m + '\n'; el.scrollTop = el.scrollHeight;
  }
}
