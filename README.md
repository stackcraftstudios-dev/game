# SHONEN OVERDRIVE — Neon Ward

A 3D anime arena brawler built with **Three.js** (ES modules, no build step).
You play **KAITO**, the last stylist, defending the Neon Ward against waves of
Shades pouring out of violet rifts. Six combat styles, 48 moves, one survivor.

## Quick start (download & play)

### ⭐ Option 0 — single file, zero setup (recommended)
Just download **`shonen-overdrive.html`** (one file, ~670 KB) and
**double-click it**. It runs fully offline — no server, no installs, no
Unreal Engine, no other software. Everything (3D models, animations,
effects, characters, attacks, map) is inlined in that one file.

- Needs: any modern browser (Chrome / Edge / Firefox) with WebGL.
- Works from `file://` because Three.js and all game code are inlined as
  classic scripts (no ES-module CORS issues, no external files).
- Press **ENTER** to watch the intro, then fight.

### Option A — download the zip (multi-file project)
1. Download `shonen-overdrive.zip` (or clone this repo).
2. Unzip it anywhere.
3. Open a terminal in the unzipped folder and run:

   ```bash
   python3 -m http.server 8000
   ```

   (Windows: `py -m http.server 8000` — or any static server, e.g. `npx serve .`)
4. Open **http://localhost:8000** in your browser.
5. Press **ENTER** to watch the intro, then fight.

> ⚠️ **Important (multi-file version only):** the modular build uses ES
> modules, so it **cannot** be opened by double-clicking `index.html`
> (`file://` blocks module loading with CORS errors). It must be served over
> HTTP — that's what the command above does. No internet connection is needed
> at runtime: Three.js is vendored in `vendor/`. If you want zero setup, use
> Option 0 (`shonen-overdrive.html`) instead.

### Option B — clone
```bash
git clone https://github.com/stackcraftstudios-dev/game.git
cd game
python3 -m http.server 8000
# open http://localhost:8000
```

## Controls

| Input | Action |
|---|---|
| WASD | Move (camera-relative) |
| SPACE | Jump |
| SHIFT | Dash (i-frames) |
| Z | Light combo (3-hit) |
| X / R / C / V / G / T / B | Skills 1–7 of current style |
| 1–6 | Switch combat style |
| Q | Block |
| ESC | Pause |
| ` (backtick) | Debug / cheat panel |
| ENTER | Start / skip intro / restart |

Style-specific chords: **Z,Z→X** (Black Flash), **Z×3** (Molt Burst),
**Z×4** (Toman Charge), **W,W** (Ragnarok / Instant Transmission),
**dash→Z** (Afterimage Rush), **Q** in Ghoul style (Kagune Wall).

## The six styles (48 moves)

1. **CURSE ARTS** — Lapse: Blue, Reversal: Red, Hollow Purple, Infinity,
   Twin Blues, Simple Domain, *ULT: Unlimited Void*, Black Flash
2. **GHOUL** — Kagune Lash, Tentacle Grasp, Rinkaku Bloom, Kakuhou Burst,
   Cannibalize, Mask Stance, *ULT: Half-Kakuja*, Kagune Wall
3. **KAIJU** — Kaiju Smash, Hide Hardening, Monster Cannon, Tail Whip,
   Bio-Axis Sniper, Kaiju Roar, *ULT: Molt Burst*, Headbutt
4. **SAIYAN** — Ki Volley, Kaio-ken, KAMEHAMEHA, Instant Transmission,
   Destructo Disc, Solar Flare, *ULT: Spirit Bomb*, Afterimage Rush
5. **VALKYRIE** — Sky Eater, Adam's Eyes, Divine Reflection, Halberd Throw,
   Volund Overdrive, Battle Hymn, *ULT: Ragnarok*, Wall-Vault
6. **DELINQUENT** — Mikey's Kick, Invincible Read, Time Leap, Cyclone Kick,
   Crane Counter, Commander's Aura, *ULT: Toman Charge*, Spin Knockback

Skills cost **KI** (regenerates, and is earned by dealing damage).
ULTs cost **ULT meter** (earned by dealing damage). Every 3rd wave a
**Kaiju Boss** spawns — it enrages below 30% HP.

## Project structure

```
shonen-overdrive.html — ⭐ single self-contained offline build (double-click to play)
build-single.js       — rebuilds shonen-overdrive.html from src/ + vendor/three.min.js
index.html            — entry: import map + UI overlay + module boot
styles.css            — anime-dusk cel-shaded UI
src/main.js           — renderer, lights, error guards, loop, focus, self-tests
src/game.js           — state machine, hero/enemy logic, 48-move combat, AI, waves, camera, cinematic
src/config.js         — tuning constants, STYLES, MOVES (6×8), LORE, PALETTE
src/character.js      — articulated joint-hierarchy character + procedural animation + boss builder
src/world.js          — arena: sky dome, asphalt, lit buildings, cherry trees, torii, lanterns, portals, god-rays, clouds
src/effects.js        — pooled projectiles / sparks / rings / beams / fields / ghosts / ragdoll chunks
src/scarf.js          — 9-point verlet scarf, wind-coupled, neck-anchored
src/audio.js          — fully synthesized WebAudio SFX + BGM (no audio assets)
src/input.js          — keyboard + key-history chord detection
src/ui.js             — HUD, ability dock, banners, damage pops
src/util.js           — toon ramp, inverted-hull outlines, procedural canvas textures, math helpers
vendor/three.module.js — Three.js r128 (MIT), vendored so no CDN is needed
```

## Tech notes

- **Graphics:** MeshToonMaterial 3-step ramp + inverted-hull outlines,
  warm sunset key light, violet hemisphere fill, ACES tone mapping,
  exponential fog, additive god-ray planes, procedural canvas textures.
- **Physics:** fixed-timestep (60 Hz) simulation with clamped delta,
  gravity, knockback/launch/stun, verlet scarf, multi-chunk ragdoll
  death scatter, homing projectiles, sweeping beams, shockwave rings,
  attractor/repulsor fields, position snapshots for Time Leap.
- **Performance:** pooled VFX (zero per-frame allocation), capped DPR (≤2),
  resolution scale + outline/shadow toggles in the debug panel (`).
- **Honest note:** NVIDIA DLSS cannot run in a browser. This build uses
  ACES tone mapping + cel shading instead (see pause screen).

## License

Code: MIT (see `LICENSE`). Three.js: MIT (Three.js Authors).
All names are transformative homages — no copyrighted likenesses, images,
or audio are reproduced.
