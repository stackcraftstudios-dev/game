# THE PROMPT — "SHONEN OVERDRIVE" (anime browser brawler, reusable design brief)

> This is the master prompt for the game shipped in `anime-brawler/`. Copy the block below into any AI/dev brief to regenerate or extend the game.

---

## COPY-PASTE MEGA PROMPT

```
Build a browser-playable 3D anime action brawler called "SHONEN OVERDRIVE", single-page,
no install, 60 FPS on a mid laptop. Engine: Three.js (WebGL). All assets procedural
(canvas-generated textures, primitive meshes) — zero external downloads.

ART DIRECTION — "realistic anime" (shinkai dusk x jujutsu kaisen):
- Cel shading: MeshToonMaterial with 3-step gradient ramp + rim light term.
- Outlines: inverted-hull (BackSide black shells) on every character and key prop.
- Lighting: warm sunset key light (PCFSoft shadow maps, 2048), purple-blue fill,
  ACES filmic tone mapping, exponential dusk fog.
- God rays: additive volumetric shaft planes fanned from the sun + drifting cloud sprites.
- HD look: 1024px procedural textures (asphalt + crosswalks, building windows with
  lit variation, cherry blossoms), emissive lanterns/vending machines, sky gradient dome.
- Quality menu: Upscaler (resolution scale 100/75/66% — DLSS-style, browser-honest),
  Outlines / God rays / Shadows / Bloom-lite toggles, pixel-ratio cap.

PHYSICS:
- Gravity + ground plane, knockback impulses, dash i-frames, jump.
- Verlet-chain scarf (physics-driven cloth feel) on the hero.
- Enemies float-bob, lunge with telegraphed wind-ups; deaths scatter into 5+ physical
  chunks with velocity, spin, ground bounce, and fade.
- Projectiles (arcing ki blasts), sweeping beams with per-frame ray damage,
  radial pull (attractor) and push (repulsor) force fields, expanding shockwave rings.

COMBAT — SIX LEGENDARY STYLES (keys 1-6, each with light combo + 2 signature moves):
1. CURSE ARTS (Jujutsu Kaisen): X = "Lapse: Blue" (pull), R = "Reversal: Red" (push),
   C = HOLLOW PURPLE (piercing orb, massive damage, screen shake).
2. GHOUL (Tokyo Ghoul): X = Kagune Lash (4-tentacle cone, multi-hit, lifesteal),
   C = Rinkaku Bloom (spin AoE).
3. KAIJU (Kaiju No. 8): X = Kaiju Smash (shockwave), C = Monster Cannon (chest beam).
4. SAIYAN (Dragon Ball Z): X = Ki Volley (3 homing blasts),
   C = KAMEHAMEHA (hold to charge — grows, pitch rises — release sweeping beam),
   W-W = Instant Transmission (teleport behind nearest enemy).
5. VALKYRIE (Record of Ragnarok): X = Sky Eater (crescent halberd arc),
   C = Divine Reflection (parry window; reflects a hit for 5x damage — Adam's counter).
6. DELINQUENT (Tokyo Revengers — Mikey): X = Mikey's Kick (dash-in launcher, ragdoll
   enemies airborne), C = Commander's Time Leap (rewind enemies ~2.5 s, heal self).
Global: Z light combo, Shift dash, Space jump, Q block. Energy + per-move cooldowns.

GAME FLOW — "proper intros":
- Title screen with logo, controls, PRESS ENTER.
- Cinematic intro: letterbox bars, 12 s camera dolly/orbit, lore text slides, name card,
  skippable; ends on "ROUND 1 — FIGHT!".
- Anime attack banners: per-style colored callout text ("HOLLOW PURPLE!!") with flash.
- Wave survival: portals spawn Void Shades (4 + 2/wave); Kaiju boss every 3rd wave;
  breather banners between waves; score + combo counter; game-over screen with restart.
- Pause menu: settings + style guide + audio toggle.

AUDIO (WebAudio synth, no files): hit thuds, slash noise, charge sweep, boom sub-drums,
  pentatonic BGM loop toggle.

UI: diegetic HUD — HP, energy, wave, combo, style dock with cooldown radials, all HTML/CSS
over the canvas. Desktop keyboard/mouse required (v1).
```

---

## STYLE → SOURCE MAPPING (compliance table)

| # | Style | Anime | Signature moves implemented | Color |
|---|---|---|---|---|
| 1 | Curse Arts | Jujutsu Kaisen (Gojo) | Blue pull / Red push / Hollow Purple | violet |
| 2 | Ghoul | Tokyo Ghoul (Kaneki/Rize) | Kagune lash / Rinkaku bloom + lifesteal | crimson |
| 3 | Kaiju | Kaiju No. 8 (Kafka) | Smash shockwave / Monster Cannon beam | lime |
| 4 | Saiyan | Dragon Ball Z (Goku) | Ki volley / Kamehameha charge-beam / Instant Transmission | orange |
| 5 | Valkyrie | Record of Ragnarok (Lu Bu/Adam) | Sky Eater arc / Divine Reflection parry | gold |
| 6 | Delinquent | Tokyo Revengers (Mikey) | Signature kick launcher / Time Leap rewind | rose |

## DLSS NOTE (honesty)
NVIDIA DLSS 5 does not exist and DLSS cannot run in a browser (it is driver/hardware-side
upscaling for native apps). The shipped equivalent: **resolution-scale upscaler + ACES
tone mapping + smoothing**, exposed in the pause menu as "Upscaler (DLSS-style)".

## FILES
- `anime-brawler/index.html` — page shell, UI, CSS
- `anime-brawler/game.js` — engine, rendering, combat, physics, waves, audio
- `anime-brawler/vendor/three.min.js` — Three.js r158 (local, no CDN needed)
Run: any static server (or double-click index.html — works from file://).
