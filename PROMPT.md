# PRODUCTION PROMPT — "SHONEN OVERDRIVE v2"
### Anime arena brawler · browser · 48 attacks (8 per style) · copy everything below the line into another AI

> Hand this whole document to the AI as a single message. It is written as an executable spec: numbers, inputs, acceptance tests, and the exact failure modes that break most AI-built games (especially keyboard focus — the #1 bug in iframe/browser previews).

---

## THE PROMPT (copy from here)

You are a senior game engineer + technical artist. Build **SHONEN OVERDRIVE**, a production-quality, browser-playable 3D anime action brawler. Ship **one single self-contained `index.html`** (all CSS/JS inline; the only allowed external reference is the Three.js CDN — and you must still boot if it fails, see §9). No build step, no downloads, no servers. Everything visual is procedural (canvas-generated textures + primitive meshes). Target: 60 FPS on a 2019 mid laptop (Intel i5 / integrated-or-entry GPU), Chrome/Edge/Firefox.

### 0) THE ONE RULE — INPUT MUST NEVER FAIL
The game will run inside preview iframes where keyboard events only arrive after the iframe has focus. Therefore:
- On load: attempt `window.focus()` and focus a focusable canvas (`tabindex="0"`).
- On ANY `pointerdown` anywhere: call focus again.
- Title screen starts on **Enter, Space, AND any click**. All three must work from the very first interaction, without a prior click having happened (guard with a "CLICK ONCE FOR KEYBOARD" hint if `document.hasFocus()` is false).
- Never attach listeners before DOM ready; use capture phase on `window`.
- Wrap the boot in guards: if `THREE` is undefined, show a styled on-screen error, not a black screen. Add a `window.onerror` overlay that prints the message + line number. **A silent black screen is a failed build.**

### 1) ART DIRECTION — "realistic anime" (shinkai dusk × jujutsu-kaisen fight night)
- **Cel shading:** `MeshToonMaterial` with a 3-step gradient ramp (NearestFilter `DataTexture`) + rim-light term in a custom onBeforeCompile patch for characters.
- **Outlines:** inverted-hull shells (same geometry, `BackSide`, black, scaled 1.06–1.12) on every character, enemy, key prop. Toggleable.
- **Lighting:** warm sunset key DirectionalLight (0xffc37a, intensity ≈ 2.6, `PCFSoftShadowMap`, 2048 map, tuned frustum), violet hemisphere fill (0x8a7bff/0x2b1b3d), cool rim directional from behind.
- **Post:** ACES filmic tone mapping (exposure 1.05), exponential dusk fog (0x2b1b3d, 0.0075), bloom-lite (additive glow sprites on emissives — no postprocessing passes that cost > 1.5 ms).
- **God rays:** 4–6 additive shaft planes (gradient canvas texture, DoubleSide, depthWrite false) fanned from the sun + 9 drifting cloud billboards. Toggleable.
- **HD look:** procedural 1024² ground texture (asphalt grain, cracks, crosswalk, lane paint), 512² building texture (per-window lit variation: warm #ffd27a / cool #7ab8ff at 35%), emissive paper lanterns + vending machine props, gradient sky dome shader (horizon #ff8543 → mid #732e6b → zenith #1a1440).
- **Environment:** circular arena (r=46 m playable, hard clamp) with a ring of procedural towers, cherry trees (trunk + 3 icosahedron canopies), a torii gate, lantern glow sprites, puddle decals that brighten during "rain" ambience.

### 2) PHYSICS (no physics library — hand-rolled is fine and preferred)
- Fixed-timestep update (accumulator, 120 Hz sim / render interpolation optional), gravity −30 m/s², ground plane + arena clamp.
- Knockback = velocity-change impulses on hit; friction decay `v *= (1 - 4·dt)`; airborne enemies fall with ground bounce 0.42.
- **Ragdoll death scatter:** on kill, spawn 6 chunks (16 for boss) with radial+impulse velocity, angular spin, ground bounce, life 1.6–2.6 s, scale-out fade.
- **Verlet scarf** on the hero: 9 chained points, damping 0.94, wind + player-velocity coupling, constraint-relaxed toward neck each frame (the cloth-feel signature).
- Force fields: attractor (pull 16 m/s² within radius), repulsor (push), expanding toroidal shockwaves (hit once per enemy), homing projectiles (dir lerp 2.2/s), beams (cylinder + per-0.22 s tick damage via perpendicular-distance test), arc slashes (torus segment, centered arc geometry — rotate by `π/2 − arc/2` before laying horizontal).
- **Time-rewind:** ring-buffer snapshots of enemy positions/HP every 0.12 s (22 deep ≈ 2.6 s) for the time-leap move.
- Object pooling for sparks/projectiles/rings; zero per-frame allocations in hot loops.

### 3) COMBAT SYSTEM — 6 STYLES × 8 MOVES (48 total)
**Global controls:** `WASD` move · mouse-look optional · `Space` jump · `Shift` dash (0.22 s, i-frames, afterimage ghosts) · `Q` block (0.5 s, −70% dmg) · `Z` light 3-hit combo (8/8/15, step window 1.2 s) · style switch `1–6` · moves on `X C R V G T` · ultimate on `B` (needs full ULT meter, builds from damage dealt/taken, 100 pts) · style-specific chords noted.
**Energy (KI):** 100, regen 14/s, spent per move. Cooldowns per move (listed). Facing auto-locks to nearest enemy ≤ 30 m on attacks. Every attack shows an **anime banner** (styled callout + kanji, per-style color) and a synthesized SFX (WebAudio: noise bursts, pitch slides, sub-booms — no audio files).

#### STYLE 1 — CURSE ARTS (Jujutsu Kaisen — Gojo-inspired) · violet
| In | Move | Cost/CD | Spec |
|---|---|---|---|
| X | **Lapse: Blue** 蒼 | 25 / 3 s | Attraction vortex at aim point: pulls all enemies ≤ 9 m at 16 m/s², 6 dmg/0.25 s, 0.9 s |
| R | **Reversal: Red** 赫 | 20 / 4 s | Repulsion ring r=8 m: 30 dmg, launch 10 |
| C | **Hollow Purple** 虚茜 | 45 / 9 s | Piercing orb (no despawn on hit), 75 dmg/Hit, r=2.6 m kill zone + 6 m pull aura, screen shake 0.5 |
| V | **Infinity** 無限 | 30 / 12 s | 2 s aura: incoming melee staggers the attacker 1.2 s, ranged damage −100% |
| G | **Twin Blues** 双蒼 | 35 / 8 s | Two orbs orbit 3 m around hero for 5 s, homing into enemies, 20 dmg each pass |
| T | **Simple Domain** 簡易領域 | 25 / 14 s | Zone r=7 m, 5 s: damage taken −50% inside |
| B | **ULT — Unlimited Void** 無量空処 | meter | All enemies in 12 m frozen 3 s (stun state) + 40 dmg; world desaturates via fog color shift |
| chord | Black Flash flash-step | Z,Z→X within 0.3 s | Next hit ×3 dmg, black-red spark burst (technique, no cooldown, skill expression) |

#### STYLE 2 — GHOUL (Tokyo Ghoul — rinkaku) · crimson
| In | Move | Cost/CD | Spec |
|---|---|---|---|
| X | **Kagune Lash** 紅喰 | 25 / 2.5 s | 3-tick cone (6 m, 50°): 10 dmg/tick, heals 1.5/tick landed |
| R | **Tentacle Grasp** 捕縛 | 20 / 6 s | Pulls the nearest enemy to melee range, 15 dmg + 0.8 s stun |
| C | **Rinkaku Bloom** 赫束爆 | 45 / 8 s | Spin AoE ring r=7 m: 40 dmg, launch 12 |
| V | **Kakuhou Burst** 液爆 | 30 / 7 s | Spike nova (8 projectiles radial): 14 dmg each |
| G | **Cannibalize** 捕食 | 15 / 10 s | Execute: enemies < 25% HP within 3 m die instantly, +25 HP per kill |
| T | **Mask Stance** 顔 | 20 / 10 s | 4 s counter-stance: next melee hit taken is parried (attacker −20 dmg, staggered) |
| B | **ULT — Half-Kakuja Frenzy** 狂化 | meter | 8 s: +60% dmg, +40% speed, red aura, lifesteal 20%; drains 5 HP/s after |
| chord | Kagune Wall: hold Q 0.4 s | — | Projects 3 s barrier that eats one projectile wave |

#### STYLE 3 — KAIJU (Kaiju No. 8) · lime
| In | Move | Cost/CD | Spec |
|---|---|---|---|
| X | **Kaiju Smash** 怪獣拳 | 25 / 3 s | 0.2 s windup → ground shockwave r=10 m: 35 dmg, launch 9, shake 0.6 |
| R | **Hide Hardening** 硬質化 | 25 / 12 s | 3 s: damage −75%, melee reflect 8 dmg |
| C | **Monster Cannon** 怪獣砲 | 45 / 9 s | Wide chest beam (46 m, r=1.6, 1.6 s): 30 dps |
| V | **Tail Whip** 旋尾 | 30 / 6 s | 360° sweep r=5 m: 22 dmg, knockback 14 |
| G | **Bio-Axis Sniper** 生軸 | 35 / 8 s | Hitscan railgun: first enemy in aim line, 70 dmg, thin beam trail |
| T | **Kaiju Roar** 咆哮 | 20 / 10 s | Cone 15 m: enemies flee (reverse seek) 2 s + 10 dmg |
| B | **ULT — Molt Burst** 脱皮 | meter | Sheds armor: nova r=12 (60 dmg, launch 15) + 6 s +40% speed, brief invulnerability 0.5 s |
| chord | Fortitude Combo: Z,Z,Z | — | Finisher headbutt: 25 dmg + armor chips fly as physics chunks |

#### STYLE 4 — SAIYAN (Dragon Ball Z — Goku) · orange
| In | Move | Cost/CD | Spec |
|---|---|---|---|
| X | **Ki Volley** 気弾 | 25 / 2.5 s | 3 homing blasts (0.12 s apart): 18 dmg each |
| R | **Kaio-ken** 界王拳 | 0 / 14 s | 6 s: +50% dmg, +30% speed, red aura; drains 3 HP/s |
| C | **Kamehameha** かめはめ波 | 30 / 9 s | HOLD C up to 1.5 s (grow + rising pitch), release sweeping beam 46 m: 55–125 dmg by charge |
| V | **Instant Transmission** 瞬間移動 | 15 / 5 s | Teleport behind nearest enemy (or `W,W` chord), next hit +40% dmg window 1 s |
| G | **Destructo Disc** 気円斬 | 35 / 7 s | Piercing flat disc projectile, 50 dmg, cuts through all enemies |
| T | **Solar Flare** 太陽拳 | 20 / 12 s | Flash: enemies ≤ 12 m lose targeting 2.5 s (state: blinded, wander) |
| B | **ULT — Spirit Bomb** 元気玉 | meter | 2 s charge (arena lights dim) → giant sphere descends r=10: 150 dmg AoE |
| chord | Afterimage Rush: Z while dashing | — | Dash-cancel melee: 20 dmg, teleport 3 m |

#### STYLE 5 — VALKYRIE (Record of Ragnarok — Lu Bu / Adam) · gold
| In | Move | Cost/CD | Spec |
|---|---|---|---|
| X | **Sky Eater** 天蒐斬 | 25 / 3 s | 0.26 s windup → 11 m crescent arc: 55 dmg, launch 6, shake 0.5 |
| R | **Adam's Eyes** 神眼 | 30 / 12 s | 5 s perfect-dodge: auto-dodge (i-frames + sparkle) every incoming hit |
| C | **Divine Reflection** 神反射 | 35 / 12 s | 1.2 s parry: reflected hit deals 60 dmg back, gold flash |
| V | **Halberd Throw** 投槍 | 30 / 6 s | Throw weapon 18 m (boomerang, returns): 30 dmg out + back |
| G | **Volund Overdrive** 神武 | 25 / 10 s | 6 s: +30% attack speed, weapon glow (emissive ramp) |
| T | **Battle Hymn** 戦歌 | 20 / 14 s | 3 s regen 5 HP/s + minor stamina of dash refresh |
| B | **ULT — Ragnarok Final Blow** 終焉一撃 | meter | Execution dash through the nearest enemy: if target < 35% HP → instant kill cinematic slash; else 90 dmg |
| chord | Vault Sieze: V near wall | — | Wall-pole vault kick (if no wall: normal throw) |

#### STYLE 6 — DELINQUENT (Tokyo Revengers — Mikey) · rose
| In | Move | Cost/CD | Spec |
|---|---|---|---|
| X | **Mikey's Kick** 無敵の一撃 | 25 / 2.8 s | Dash-in up to 8 m → launcher: 24 dmg, launch 14 (airborne juggle state) |
| R | **Invincible Read** 先読み | 25 / 10 s | 3 s stance: auto-counter the next melee hit (40 dmg + stagger) |
| C | **Time Leap** 時間逆行 | 40 / 14 s | Rewinds all enemies to their position/HP 2.5 s ago (+20 HP heal to hero) |
| V | **Cyclone Kick** 嵐蹴 | 30 / 7 s | 360° multi-kick: 5×10 dmg over 0.5 s in r=4 m, final hit launches |
| G | **Crane Counter** 鶴蹴 | 25 / 8 s | High launcher on nearest: 30 dmg, launch 18, extends air-juggle window |
| T | **Commander's Aura** 総長 | 20 / 12 s | 4 s: enemies within 8 m move −40% speed (intimidation field) |
| B | **ULT — Toman Charge** 東卍突撃 | meter | 5 phantom squad members dash the arena in a line: 120 dmg total per enemy hit, rose-white trail |
| chord | Idle Fury: Z,Z,Z,Z | — | 4th jab is a spin knockback 18 dmg |

**Damage/HP tuning:** hero 100 HP; Shade 34 + 7/wave; boss 380 + 40/wave; enemy melee 9 (boss 16); wave-clear +20 HP. Combo counter (×multiplier on score, resets after 3 s). Score: damage + kill bonuses (shade 100, boss 1000).

### 4) GAME FLOW — "proper intros"
1. **Title:** logo (gradient text), subtitle, animated background scene (slow camera orbit of the arena), controls card, focus hint, PRESS ENTER.
2. **Cinematic intro (12–14 s, skippable):** letterbox bars slide in, 3–4 camera keyframes (orbit high → street-level push-in → behind-hero), lore text slides every ~3 s, name card ("KAITO — the last stylist") at t≈10 s, ends **"ROUND 1 — FIGHT!"**.
3. **Waves:** portals at 4 corners spawn Shades (4 + 2/wave, 0.55 s apart); boss every 3rd wave (big silhouette + banner "KAIJU BOSS INCOMING"); 2.6 s breather between waves with "WAVE CLEAR +20 HP".
4. **Pause (Esc):** Upscaler (100/75/66% resolution scale), Outlines, God rays, Shadows, BGM toggles, style guide overlay. Resume/Restart.
5. **Game over:** score, wave, best-combo, restart on Enter/click.
6. **Attack banners:** skewed italic callout + kanji subtitle, per-style color, 1.1 s, scale-in pop.

### 5) ENEMIES & AI
- **Shade:** float-bob, seek → windup (0.5 s, scale pulse telegraph + arm raise) → lunge (13 m/s) → recover. State machine, no pathfinding needed (open arena). Blinded/frozen/stunned/launched states must all be interruptible and visually distinct (tint, wobble, spin).
- **Kaiju Boss:** 2.6× scale, 3 attacks (smash shockwave r=6, roar knockback, charge line), enrage < 30% HP (speed ×1.3). Boss HP bar on screen top when active.
- All states expose **hit reactions**: hurt-flash emissive pulse, knockback, launch/stun, and ragdoll death.

### 6) UI/HUD (HTML/CSS overlay, never block canvas focus)
HP + KI bars (top-left), style name, wave/score (top-right), combo counter, **style dock: 6 slots with cooldown radial** (conic-gradient), boss bar, banner layer, letterbox bars, vignette, hit-flash div. Fonts: system stack (no downloads). All overlays `pointer-events:none` except menus.

### 7) AUDIO (WebAudio only)
Synthesized: hit (noise burst + square thud), slash, boom (sub sine 70→30 Hz + noise), charge (rising saw), beam, UI blip. BGM: pentatonic loop (kick every 4 steps, hats, arps) — toggle with M and in settings. Master gain 0.5, create context lazily on first input (autoplay policy).

### 8) PERFORMANCE BUDGET
≤ 120 draw calls typical; ≤ 150k triangles; no per-frame `new` in hot loops; spark/projectile pooling; shadow map single source; devicePixelRatio cap 2; `requestAnimationFrame` with delta clamp 50 ms. Provide a quality menu and degrade gracefully: at < 40 FPS measured over 3 s, auto-drop resolution scale one step (and show a one-line notice).

### 9) ROBUSTNESS (acceptance gates — test ALL before shipping)
1. Open file directly (`file://`) AND via `http://localhost` — both boot. If Three.js is loaded from CDN and fails, show styled error + instructions (never black screen).
2. **Enter/Space/Click all start the game with zero prior interaction;** keyboard works after exactly one click inside the canvas; hint appears when `document.hasFocus()` is false.
3. All **48 moves fire** with correct banner, cost, cooldown radial, damage, and SFX (make a debug menu: `\`` opens a cheat panel granting meter/energy + listing moves).
4. No console errors during a 5-minute automated-ish play loop (spawn waves, switch styles, fire everything).
5. `window.onerror` overlay works (temporarily throw to verify, then remove the test throw).
6. Pause/Resume/Restart cycle clean; world FX cleared on restart (projectiles, beams, rings, slashes, chunks, sparks, enemies).
7. FPS ≥ 55 with 12 enemies + boss on integrated graphics at default quality.
8. Every state transition: title→intro→fight→pause→over→restart — no dead states.

### 10) LEGAL/CONTENT
Style names and moves are transformative homages (mechanics names like "Hollow Purple" as descriptive short phrases); do NOT reproduce character likenesses, logos, images, or audio from the source anime. Original characters + procedural assets only.

### 11) DELIVERABLE
One `index.html` (inline JS/CSS, Three.js via CDN with fallback message) + a short README section as an HTML comment at the top of the file (controls, settings, troubleshooting). Before finishing, self-review against §9 and fix everything that fails — do not ship with known broken input.

## END OF PROMPT

---

## ONE-PARAGRAPH VERSION (quick paste — same spec, single block)

```
Build SHONEN OVERDRIVE, a production-quality, browser-playable 3D anime action arena brawler delivered as ONE self-contained index.html (all CSS/JS inline; Three.js via CDN with a styled on-screen fallback error — never a black screen; everything else procedural: canvas-generated 1024px textures, primitive meshes, zero downloads, no build step, no server) that holds 60 FPS on a 2019 mid laptop; art direction "realistic anime dusk": cel shading via MeshToonMaterial with a 3-step gradient ramp + inverted-hull BackSide black outlines (toggleable) on every character and key prop, warm sunset key light 0xffc37a with PCFSoft 2048 shadow maps, violet hemisphere fill + cool rim light, ACES filmic tone mapping (exposure 1.05), exponential dusk fog (0x2b1b3d, 0.0075), additive god-ray shaft planes + drifting cloud billboards (toggleable), procedural asphalt ground with crosswalk and lane paint, buildings with per-window lit variation, cherry trees, a torii gate, emissive lantern glow sprites, and a gradient sky dome; physics: fixed-timestep sim, gravity −30 m/s², arena clamp r=46, velocity-change knockback with friction decay, launch/stun states, ragdoll death scatter (6 chunks, 16 for boss, with spin/ground-bounce/fade), a 9-point verlet scarf on the hero (damping 0.94, wind-coupled), homing projectiles (direction lerp 2.2/s), sweeping beams with 0.22 s tick ray damage via perpendicular distance, expanding shockwave rings (hit once per enemy), attractor/repulsor force fields, 0.12 s enemy position snapshots (22 deep) for time rewind, pooled sparks/projectiles and zero per-frame allocations; combat has 6 styles switched with keys 1–6, EIGHT moves each (48 total) with KI (100, regen 14/s), per-move cooldowns on a radial style dock, an ultimate meter fed by damage, and an anime attack banner + synthesized WebAudio SFX for every cast: CURSE ARTS (Jujutsu Kaisen): X Lapse: Blue pull vortex (25 KI/3 s), R Reversal: Red repulsion ring 30 dmg launch, C Hollow Purple piercing orb 75 dmg, V Infinity 2 s melee-stagger aura, G Twin Blues orbiting homing orbs, T Simple Domain −50% damage zone, B ULT Unlimited Void 3 s freeze + 40 dmg, chord Z,Z→X Black Flash ×3 hit; GHOUL (Tokyo Ghoul): X Kagune Lash 3-tick cone + lifesteal, R Tentacle Grasp pull + stun, C Rinkaku Bloom spin AoE, V Kakuhou Burst radial spikes, G Cannibalize execute <25% HP, T Mask Stance counter-stance, B ULT Half-Kakuja Frenzy +60% dmg with lifesteal, hold-Q Kagune Wall barrier; KAIJU (Kaiju No. 8): X Kaiju Smash shockwave, R Hide Hardening −75% damage, C Monster Cannon wide beam, V Tail Whip 360° sweep, G Bio-Axis Sniper hitscan railgun, T Kaiju Roar fear/flee, B ULT Molt Burst nova + speed, chord Z,Z,Z headbutt finisher with armor chunks; SAIYAN (Dragon Ball Z): X Ki Volley 3 homing blasts, R Kaio-ken buff with HP drain, C hold-to-charge KAMEHAMEHA sweeping beam 55–125 dmg by charge, V Instant Transmission teleport-behind (also W,W chord), G Destructo Disc piercing disc, T Solar Flare blind, B ULT Spirit Bomb 150 dmg AoE, chord dash+Z afterimage rush; VALKYRIE (Record of Ragnarok): X Sky Eater crescent 55 dmg, R Adam's Eyes auto-perfect-dodge, C Divine Reflection parry reflecting 60 dmg, V Halberd Throw boomerang, G Volund Overdrive attack-speed buff, T Battle Hymn regen, B ULT Ragnarok execution (instant kill <35% HP), wall-vault chord; DELINQUENT (Tokyo Revengers, Mikey): X Mikey's Kick dash-in launcher, R Invincible Read auto-counter, C Time Leap rewinding enemies 2.5 s via snapshots, V Cyclone Kick 5-hit 360°, G Crane Counter high launcher, T Commander's Aura slow-intimidation field, B ULT Toman Charge phantom-squad line attack, chord Z,Z,Z,Z spin knockback; global controls WASD move, Space jump, Shift dash with i-frames + afterimage ghosts, Q block, Z 3-hit light combo (8/8/15), B ultimate; game flow: title screen (gradient logo, slow camera orbit behind it, controls card) → 13-second skippable letterboxed cinematic intro (camera keyframes high-orbit → street-level push-in, lore text slides every ~3 s, name card "KAITO — the last stylist", ends "ROUND 1 — FIGHT!") → wave survival from 4 corner portals spawning float-bobbing Shades (4 + 2 per wave) with telegraphed windup→lunge AI plus a Kaiju boss every 3rd wave (HP bar, 3 attacks, enrage below 30%) with 2.6 s breathers granting +20 HP → Esc pause menu (DLSS-style resolution upscaler 100/75/66% — state honestly that NVIDIA DLSS cannot run in browsers, plus Outlines/God rays/Shadows/BGM toggles) → game over screen with score/wave/best-combo and Enter-to-restart; hero 100 HP, Shade 34+7/wave, boss 380+40/wave; robustness is NON-NEGOTIABLE: focus the window/canvas (tabindex=0) on load and on every pointerdown so Enter, Space AND click all start the game even inside preview iframes (show a "CLICK ONCE FOR KEYBOARD" hint when document.hasFocus() is false), wrap boot in a THREE-missing guard and a window.onerror styled overlay (a silent black screen is a failed build), keep overlays pointer-events:none, cap devicePixelRatio at 2, clamp delta at 50 ms, auto-drop one resolution step below 40 FPS, include a backtick cheat panel granting meter/KI for testing all 48 moves, and self-test every acceptance gate (input-first-boot, all moves firing, pause/restart cycle clean, ≥55 FPS with 12 enemies) before shipping; use only transformative homage names — never reproduce copyrighted likenesses, images, or audio from the source anime.
```
