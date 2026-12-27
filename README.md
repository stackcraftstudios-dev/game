# SHONEN OVERDRIVE — Neon Ward

A 3D anime arena brawler built with **Three.js**. You play **KAITO**, the last
stylist, defending the Neon Ward against waves of Shades pouring out of violet
rifts. Six combat styles, 48 moves, one survivor.

## Play it (no install, no server, works offline)

**Double-click `shonen-overdrive.html`.** That single file contains everything:
Three.js, all game code, every texture, and every sound. It runs from your
hard drive with no internet connection, no Unreal Engine, and no other software.

- Needs a modern browser with WebGL: Chrome, Edge, or Firefox.
- The file is about **25 MB**, so the first load takes a few seconds while the
  sounds decode. The title screen appears right away.
- Press **ENTER** to start, **ENTER** again to skip the intro, then fight.

## What's inside the bundle

| Path | What it is |
|---|---|
| `shonen-overdrive.html` | **The game.** Single self-contained file (Three.js + code + assets embedded). |
| `assets/textures/` | 2048 px textures: asphalt, three lit-window facades, dusk sky, glow, clouds. |
| `assets/audio/` | 13 sound effects plus a 96-second stereo music loop (44.1 kHz WAV). |
| `src/` | Game source as ES modules (for editing). |
| `index.html` + `styles.css` | Modular entry page. Needs a local server (see below). |
| `tools/gen_assets.py` | Regenerates every texture and sound from scratch (deterministic). |
| `build-single.js` | Rebuilds `shonen-overdrive.html` from the source and assets. |

### Editing / running the modular version
ES modules can't load from `file://`, so serve the folder over HTTP:

```bash
python3 -m http.server 8000     # Windows: py -m http.server 8000
# open http://localhost:8000
```

### Rebuilding everything
```bash
pip install pillow numpy          # only needed for asset generation
python3 tools/gen_assets.py       # writes assets/ (about 35 MB)
node build-single.js              # writes shonen-overdrive.html (about 25 MB)
```

If an asset is missing, the game falls back to procedurally generated textures
and synthesized sounds, so it still runs.

## Controls

| Input | Action |
|---|---|
| WASD | Move (camera-relative) |
| SPACE | Jump |
| SHIFT | Dash (i-frames) |
| Z | Light combo (3 hits) |
| X / R / C / V / G / T / B | Skills 1–7 of the current style |
| 1–6 | Switch combat style |
| Q | Block |
| ESC | Pause |
| ` (backtick) | Debug / cheat panel |
| ENTER | Start / skip intro / restart |

Style chords: **Z,Z→X** (Black Flash), **Z×3** (Molt Burst), **Z×4** (Toman Charge),
**W,W** (Ragnarok / Instant Transmission), **dash→Z** (Afterimage Rush),
**Q** in Ghoul style (Kagune Wall).

## The six styles (48 moves)

1. **CURSE ARTS**: Lapse: Blue, Reversal: Red, Hollow Purple, Infinity, Twin Blues, Simple Domain, *ULT: Unlimited Void*, Black Flash
2. **GHOUL**: Kagune Lash, Tentacle Grasp, Rinkaku Bloom, Kakuhou Burst, Cannibalize, Mask Stance, *ULT: Half-Kakuja*, Kagune Wall
3. **KAIJU**: Kaiju Smash, Hide Hardening, Monster Cannon, Tail Whip, Bio-Axis Sniper, Kaiju Roar, *ULT: Molt Burst*, Headbutt
4. **SAIYAN**: Ki Volley, Kaio-ken, KAMEHAMEHA, Instant Transmission, Destructo Disc, Solar Flare, *ULT: Spirit Bomb*, Afterimage Rush
5. **VALKYRIE**: Sky Eater, Adam's Eyes, Divine Reflection, Halberd Throw, Volund Overdrive, Battle Hymn, *ULT: Ragnarok*, Wall-Vault
6. **DELINQUENT**: Mikey's Kick, Invincible Read, Time Leap, Cyclone Kick, Crane Counter, Commander's Aura, *ULT: Toman Charge*, Spin Knockback

Skills cost **KI** (regenerates; earned by dealing damage). ULTs cost the
**ULT meter** (also earned by dealing damage). Every 3rd wave a **Kaiju Boss**
spawns, and it enrages below 30% HP.

## Project structure

```
shonen-overdrive.html — single offline build (double-click to play)
index.html            — modular entry: import map + UI overlay
styles.css            — anime-dusk cel-shaded UI
src/main.js           — renderer, lights, loop, focus, asset/sound loading, self-tests
src/game.js           — state machine, hero/enemy logic, 48-move combat, AI, waves, camera, cinematic
src/config.js         — tuning constants, STYLES, MOVES (6×8), LORE, PALETTE
src/character.js      — articulated joint-hierarchy character + procedural animation + boss builder
src/world.js          — arena: sky dome, asphalt, lit buildings, cherry trees, torii, lanterns, portals, god-rays, clouds
src/effects.js        — pooled projectiles / sparks / rings / beams / fields / ghosts / ragdoll chunks
src/scarf.js          — 9-point verlet scarf, wind-coupled, neck-anchored
src/audio.js          — sampled SFX + music loop, with a synth fallback for every sound
src/input.js          — keyboard + key-history chord detection
src/ui.js             — HUD, ability dock, banners, damage pops
src/util.js           — toon ramp, inverted-hull outlines, texture loading, math helpers
assets/               — generated textures + audio (see tools/gen_assets.py)
tools/gen_assets.py   — deterministic asset generator (original, synthesized content)
build-single.js       — packs everything into shonen-overdrive.html
vendor/               — Three.js r128 (MIT): UMD build for the single file, ESM build for src/
```

## Tech notes

- **Graphics:** MeshToonMaterial 3-step ramp + inverted-hull outlines, warm sunset
  key light, violet hemisphere fill, ACES tone mapping, exponential fog, additive
  god-ray planes, 2048 px textures (procedural fallbacks if an asset is missing).
- **Physics:** fixed-timestep (60 Hz) simulation with clamped delta, gravity,
  knockback/launch/stun, verlet scarf, multi-chunk ragdoll death scatter,
  homing projectiles, sweeping beams, shockwave rings, attractor/repulsor fields,
  position snapshots for Time Leap.
- **Audio:** 13 sampled effects with slight pitch variation, plus a 96-second
  looping music bed. Every sound has a synthesized fallback.
- **Performance:** pooled VFX (no per-frame allocation), DPR capped at 2,
  resolution scale and outline/shadow toggles in the debug panel (`).
- **Honest note:** NVIDIA DLSS cannot run in a browser. This build uses ACES tone
  mapping and cel shading instead.

## License

Code: MIT (see `LICENSE`). Three.js: MIT (Three.js Authors). Assets are
generated from original code in `tools/gen_assets.py`. All character and place
names are transformative homages. No copyrighted likenesses, images, or audio
are reproduced.
