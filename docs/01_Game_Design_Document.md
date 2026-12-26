# THE GREEN AFTER — Game Design Document (v1.0, Milestone 1)

> Project code: `GA` · Engine: UE 5.4+ · Target: 60 FPS @ 1440p (RTX 3070) · Rating: T–M

---

## 1. HIGH CONCEPT

**Logline.** A young cartographer maps a world that ended, and discovers the map is a weapon: whoever controls the old infrastructure controls the Reset.

**Fantasy.** *I am the first person in 30 years to walk, drive and climb across a reclaimed civilization — and my sketchbook is turning it back into a place people remember.*

**Why it's fun (the 4 pillars):**

| # | Pillar | What it means in practice |
|---|--------|--------------------------|
| P1 | **The world behaves** | Physics is not garnish — ragdolls, vehicles, destructibles and falling trees are the verbs. Every obstacle is a physics object you can exploit. |
| P2 | **Beauty of the reclaimed earth** | Photoreal nature devouring civilization. Every vista is composed; the camera work does the selling. |
| P3 | **The map is the story** | Juno's cartography is the core UI and the core mechanic: exploring literally draws the world onto her field map, and factions want what her map reveals. |
| P4 | **You don't go alone** | Wren, the radio, and settlements react to your choices. Trust is a resource you spend. |

**Anti-pillars (what we are NOT):** not a looter-shooter, no base building, no hunger-thirst busywork, no open-world checklist bloat (POIs are dense with authored content, not icons).

---

## 2. CORE LOOP

```
        ┌──────────────────────────────────────────────────────┐
        ▼                                                      │
   EXPLORE  ──►  DISCOVER (story beat / POI / landmark)        │
        │                                                      │
        ▼                                                      │
   SURVEY (map mechanic — landmark sightlines ink the map)     │
        │                                                      │
        ▼                                                      │
   OVERCOME ──► drive / traverse / stealth / combat / puzzle   │
        │                                                      │
        ▼                                                      │
   GATHER ──► salvage, fuel, materials (physics scavenging)    │
        │                                                      │
        ▼                                                      │
   UPGRADE ──► skills, vehicle, gear, Wren's truck rig         │
        │                                                      │
        └──────────► PUSH NARRATIVE FORWARD (chapter beacon) ───┘
```

Loop cadence: **every 90–120 s** a beat (POI/story/physics toy), **every 20–30 min** a beacon (save + vendor + story), **every 45–60 min** a chapter milestone or set piece.

---

## 3. CAMERA, CONTROLS, FEEL

| Parameter | Value |
|---|---|
| Default camera | 3rd-person shoulder, boom length 2.2 m (combat) / 3.6 m (exploration) / 6.5 m (vehicle), shoulder offset +40 cm |
| FOV | 70° base, player-adjustable 60–100°; 78° while sprinting (lerp 1.5 s) |
| First person | Opt-in for driving and aiming (hold `RMB` + toggle in settings); no crosshair in TP except aim mode |
| Look | Mouse 1.0× (configurable), pad 300°/s with 0.25 expo curve, aim-down-sight 0.55× zoom |
| Camera physics | Boom uses spring interpolation; heavy impacts (ragdoll events > 800 N) trigger 1-frame positional kick + FOV punch (scale user-adjustable, accessibility slider 0–200%) |
| Motion feel | Motion blur toggleable (default on, 1.2 px), film grain toggleable, DOF only in cutscenes/photo mode |

**Input map (default KBM / pad):** Move `WASD`/LS · Sprint `Shift`/L3 · Vault/climb contextual `Space`/A · Crouch `C`/B(hold) · Survey (map raise) `M`/RS-click · Interact `E`/X · Weapon wheel `Q`/LB · Aim `RMB`/LT · Fire `LMB`/RT · Flashlight `F`/D-pad-up · Vehicle: enter/exit `F`/X, handbrake `Space`/A, horn `H`.

---

## 4. MECHANICS — SPEC SHEET (numbers, not vibes)

### 4.1 Traversal

| Action | Numbers |
|---|---|
| Walk / Run / Sprint | 175 / 300 / 520 cm/s. Sprint costs stamina 12/s |
| Stamina | 100 pool; regen 18/s after 1.2 s idle; sprint disabled < 10 |
| Jump | Apex ≈ 70 cm, air control 0.4× |
| Vault | Obstacle height 80–140 cm, speed preserved; 140–260 cm = climb ledge (2.1 s); > 260 cm = no-go (find route) |
| Climb | Animated moveset on tagged `GA_Climbable` surfaces; IK foot placement on slopes ≤ 45° |
| Swim | Surface 250 cm/s, dive 180 cm/s; breath 25 s base (+8 s per Explorer rank); surfacing above 8 m depth = no barotrauma (T-rated) |
| Rope/zipline | Attach `GA_RopeAnchor` actors; zipline speed 9 m/s, jump-off allowed; physics rope for swing anchors (verlet 8 segments) |
| Fall damage | Safe ≤ 4 m; 4–6 m sprain + 12 dmg; 6–10 m fracture + 25 dmg; > 10 m = ragdoll + 25→120 dmg ramp (velocity-based piecewise, implemented in `GAImpactLibrary::FallDamageFromSpeed`) |
| Vehicles / boats | See 4.3; glider (Ch. 8 unlock) glide ratio 1:4, deploy from ≥ 12 m height |

### 4.2 Stealth & combat

**Weapons (5 + melee + non-lethal).** Damage vs. 100 HP Trooper:

| Weapon | Body | Head | Mag | Interval | Range | Notes |
|---|---|---|---|---|---|---|
| Vesper pistol (scav) | 24 | ×2.2 | 7 | 0.35 s | 45 m | 2× spread while moving |
| Longeye rifle (bolt) | 38 | ×2.4 | 5 | 1.6 s | 220 m | Scope sway from stamina |
| Mule pump shotgun | 9×9 pellets | ×1.8 | 6 | 0.85 s | 8→14 m falloff | Pellets are physics projectiles |
| Whisper crossbow | 55 | ×2.0 | 1 | 2.5 s | 60 m | **Silent**, bolts retrievable 80% |
| Tranq pistol | 12 + sleep 20 s | ×1 | 3 | 0.9 s | 30 m | Non-lethal; enemies wake with +alert |
| Pipe wrench / machete | 30 / 22 | ×1.5 | — | 0.9 / 0.5 s | melee | Heavy hits stagger; ragdoll knockdown on sprinting hit |
| Stun baton | 18 + 4 s stun | — | 6 charges | 0.7 s | melee | Non-lethal route option |

TTK targets (player taking rifle fire): **Normal 1.8 s, Hard 1.1 s, Survivor 0.8 s.** Player deals ×1.0/×1.15/×1.3 inverse. Enemy health: Scout 60, Trooper 100, Heavy 220 (2 armor plates that **break off as physics props** at 0 plate HP — knock them off ledges for instakills).

**Cover system:** ~2 m auto-cover snap on tagged surfaces, blind-fire 30% extra spread, peek, vault-over; cover objects destructible → cover degrades dynamically (a Chaos Destruction wall behind you is not cover for long — that's the design joke).

**AI (perception + squad):** sight 30 m / 70° FOV (+15 m in flashlight cone; −40% in rain-fog), hearing radii: gunshot 60 m, sprint footstep 8 m (material-aware), thrown bottle 18 m. Squad ≤ 6 with roles **Anchor / Flanker / Suppressor**; states Patrol → Suspicious (investigate 8 s) → Search (expanding ring around LKP, 45 s) → Combat → Flee/Break. Enemies communicate by shout (voiced): "Contact left!", "Flank the truck!" — audible to the *player*, so AI comms are gameplay intel.

**Physics in combat (P1):** throw bottles/bricks (grab radius 2.5 m, physics projectile) to divert patrols; shoot explosive barrels (radius 4.5 m, 90 dmg); topple shelf stacks onto pursuers; shove enemies off edges with melee sprint-tackle (ragdoll); vehicle ram = ragdoll + 55–110 dmg by impact speed.

### 4.3 Driving (arcade-sim hybrid on Chaos Vehicles)

| Vehicle | Mass | Peak torque | Top speed | Seats | Fuel | Role |
|---|---|---|---|---|---|---|
| **Pilgrim** pickup (hero truck "Ró") | 1,850 kg | 320 Nm @ 3,600 rpm | 148 km/h | 2 | 60 L | Main story vehicle, Wren's rig |
| Meridian Courier sedan | 1,420 kg | 240 Nm | 165 km/h | 4 | 50 L | City traffic car |
| Goliath semi | 7,800 kg | 2,400 Nm | 110 km/h | 2 | 380 L | Set piece / freight missions |
| Kestrel motorcycle | 220 kg | 90 Nm | 175 km/h | 1 | 16 L | Fast scout, fragile |
| Trailhead off-roader | 2,300 kg | 380 Nm | 130 km/h | 4 | 75 L | Mud/snow specialist |
| Skiff-M boat | 900 kg | jet 14 kN | 45 km/h | 4 | 90 L | Floodline + river traversal |
| (+ 6 more: van, bus, ambulance, fire truck, tractor, buggy) | | | | | | Traffic & world dressing |

**Surface grip (TireConfig friction scales):** asphalt 1.05 · wet asphalt 0.72 · concrete 0.95 · gravel 0.78 · dirt 0.70 · mud 0.50 · snow 0.32 · grass 0.62. Suspension: natural frequency 1.8 Hz, damping ratio ζ = 0.7, wheel radius 38 cm (pickup). Tire friction curve: slip 0→1 peak μ, 1→4 linear to 0.85×.

**Fuel:** consumption `L/s = 0.00022 × RPM × loadFactor`; cruise (2,000 rpm, load 0.4) ≈ 8.8 L/100 km for the pickup. Range ~500 km — map is 8×5 km, so fuel matters per-region, not per-trip. Scavenge siphons at abandoned vehicles (`F` to siphon, 6 s, min 3 L), jerry cans (20 L, 18 kg inventory weight).

**Damage:** 5-zone deformation (F/L/R/Rr/Top) via Chaos Geometry Collections; thresholds: fender crunch 12 kN, structural 30 kN, zone failure 55 kN → wheel detachment, hood pop, radiator leak (engine temp gauge, limp mode at 4,000 rpm). Repairs: Wren field-fixes (restore 60% handling, 90 s), garage full repair (scrap cost), repair mini-game (3-step: diagnose noise → pick part → torque bolts on a radial ring, 45 s on success).

### 4.4 Survival-lite (the "wounds" layer, not a hunger sim)

- **Health 100.** No regen. Medkit +60 over 4 s. 
- **Bleeding:** bullets/explosions apply bleed (2 HP/s, 20 s). Bandage (3 s cast) stops it.
- **Sprain** (fall 4–6 m): sprint −25%, jump disabled until Splint (6 s cast).
- **Fracture** (fall 6–10 m, vehicle hits): no sprint/jump until Splint; limp walk 140 cm/s.
- **Hypothermia (The Spine only):** exposure meter; drains health 3 HP/s at zero. Warmth near fires/vehicles (8 m radius), coat upgrade extends meter 90→240 s.
- **Inventory:** weight cap 45 kg (soft: >35 kg = −15% sprint). Grid UI, hotbar 4 slots.
- **Crafting recipes (12):** Bandage (2 cloth) · Splint (2 cloth + 1 wood) · Molotov (bottle + cloth + fuel 0.5 L) · Pipe Bomb (scrap ×3 + charge) · Trip Mine (scrap ×4 + charge) · Fuel Filter (+10% efficiency) · Reinforced Tires (scrap ×6, mud grip 0.50→0.65) · Winch (pulls truck free of mud/crevasses) · Roof Rack (+120 kg cargo) · Bull Bar (ram damage ×1.5, ram self-damage ×0.4) · Sniper Bolts ×5 (scrap ×2) · Firepaste (ignites doors/barricades).

### 4.5 Exploration & cartography — THE SIGNATURE MECHANIC (P3)

- Juno's **field map** is a hand-drawn paper map (`Tab`/`M` raises it in-world — it's a physical object on her lap, Wren comments on your ink).
- **Surveying:** terrain within sightline of a **landmark** (fire towers, spires, ridge tops — 14 in the world) gets inked into the map: contour lines, roads, rivers render with a pencil-sketch shader. Undiscovered areas show blank paper with faint "you are here" pencil mark. 
- Fast travel only to **surveyed radio relays** (5 in the world) — must be climbed and hand-cranked (60 s physics winch) to activate.
- **POIs:** 34 authored sites. Discovered POIs get hand-written annotations (Juno's ink notes react to story state — revisiting the Ch. 6 greenhouse after the betrayal changes her handwriting from neat to slashed).
- **Photo mode:** pause, free cam (30 m orbit), DOF/film controls, 12 filters; photos can be pinned to the map margins.
- Compass strip: shows only *surveyed* markers. Dead-reckoning matters before you survey — this is the "cartographer fantasy."

### 4.6 Progression — 4 skill trees, 3 tiers each

Earn **Insight** (XP): discovery 50 · landmark survey 25 · mission 200–400 · first craft 15 · non-lethal resolution 40. Tiers unlock at chapter milestones (T1 Ch.2, T2 Ch.5, T3 Ch.8). 6 nodes per tree:

| Driver | Survivor | Fighter | Explorer |
|---|---|---|---|
| T1: Soft Suspension (vehicle recovery +30%) | T1: Field Medic (bandage 3→1.5 s) | T1: Steady Hands (sway −25%) | T1: Pathfinding (stamina 100→130) |
| T1: Long Haul (fuel −10%) | T1: Pain Tolerance (bleed 2→1 HP/s) | T1: Quick Draw (holster 0.4→0.15 s) | T1: Cartographer's Eye (survey range +50%) |
| T2: Winch Master (winch 2× speed, +2 winch points) | T2: Splint & Run (splint while sprinting) | T2: Reclaimed Parts (weapon damage +10%) | T2: Free Runner (vault height 140→160 cm) |
| T2: Mud Tires (mud grip 0.50→0.62) | T2: Second Wind (stamina regen +40%) | T2: Silent Step (footstep noise −50%) | T2: Weather Reader (weather radar on map) |
| T3: Heavy Recovery (flip truck without winch, 8 s) | T3: Iron Constitution (fracture → sprain) | T3: Adrenaline (first kill in combat: +50% dmg 10 s) | T3: Old Surveyor (undiscovered POIs appear as "?" within 400 m) |
| T3: Engine Whisper (engine noise −40% for stealth driving) | T3: Last Light (hypothermia immunity 60 s/scene) | T3: Take Them Alive (tranq reload ×2, +40 rep with Voice) | T3: Meridian Cipher (read pre-collapse signage → shortcut intel) |

### 4.7 Economy

- **Scrap** (common) — currency + crafting; **Parts** (uncommon) — vehicle upgrades; **Tokens** per faction: Meridian Scrip, Voice Radio-tokens, Vale Favors. Barter stalls in settlements; sample prices: medkit 12 scrap, fuel can 8, rifle ammo ×10 15, crossbow bolts ×5 9, Bull Bar 30 + 4 parts.
- Reputation −100…+100 with **Meridian Initiative / The Wandering Voice / Ashfall Vale**: gates prices (±25%), quest availability, the ending choice, and Wren's dialogue.

### 4.8 Choices & consequences

- Dialogue wheel (4 sectors: **Pragmatic / Empathic / Bold / Deflect**) with visible flags (`[PRAG+2]` etc. in script; shipped as `GA_ChoiceFlags` on the save).
- Faction reputation changes post-mission screens (diegetic radio call, no popup bars).
- 6 scripted branch points (Ch. 2, 4, 6, 8, 11, 12) write persistent flags consumed by later chapters; 3 endings gated by final choice + reputation + 2 side stories (see Narrative Bible §9).

---

## 5. SET PIECES (6, with tuning)

| # | Chapter | Set piece | Tuning |
|---|---|---|---|
| 1 | Ch. 2 | **Convoy Run** — highway chase through live traffic, physics crashes | 12 NPC vehicles within 300 m window, spawn ahead-despawn behind; collision damage ×1.5; escape via 18° interchange ramp jump (min speed 92 km/h, runway 140 m) |
| 2 | Ch. 5 | **Fireline** — forest fire + storm escape, falling trees | Trees fall on Chaos field triggers with 1.2–4.0 s telegraph (crack audio + tilt); ember/ash volumetrics; 6-min run→drive relay; rain starts mid-escape (grip drops) |
| 3 | Ch. 7 | **Rooftop Requiem** — city rooftop run, collapsing structures | Parapets/AC units GC-fracture on land impact > 3 m/s; 8 checkpoints; crane-swing (physics constraint, 25 m cable) crosses a 30 m gap |
| 4 | Ch. 9 | **Dam Break** — flood surge escape, ragdoll showcase | Surge wall 6 m at 9 m/s; Juno swept = scripted **active-ragdoll** sequence (grab debris QTE-less: timing windows, physically grabbable logs); ends Act II on all-is-lost |
| 5 | Ch. 11 | **Goliath Hunt** — vehicle boss "The Iron Herd" | Armored semi, 3 phases: ram (dodge windows 0.8 s), deploy scout squads (4, ragdoll off the ramp), firewall run; weak points: fuel tank (2×), rear hatch (QTE ram) |
| 6 | Ch. 12 | **Meridian Gate** — multi-phase finale | Phase A siege (ally assault, physics barricades), Phase B spire ascent (rooftop set piece remix), Phase C Archive choice room (no combat, all dialogue) |

---

## 6. UI / UX FLOW

**HUD (minimal, diegetic):** wristwatch (time + weather glyph), compass strip (surveyed markers only), contextual prompt chips, damage vignette + injury icon on the affected limb silhouette. Everything else lives on the map/inventory screens.

**Screens:** Map (paper, ink, pins, photos) → Inventory (grid + crafting) → Skill tree (insight constellation on graph paper — Juno's notebooks) → Radio (3 stations + calls) → Settings. All screens pause in single-player except radio.

**Radial menus:** weapon wheel (LB/Q), emote wheel (photo mode + Wren responses).

**Accessibility:** subtitles 3 sizes + speaker tags + directional captions; colorblind LUTs (protan/deutan/tritan) tested; difficulty sliders (enemy damage, enemy accuracy, puzzle hint timer, QTE auto-succeed); camera shake scale; hold/toggle for all holds; full remap incl. stick swap; high-contrast mode for HUD chips; no essential timed QTEs (they're fail-forward by design).

**Save policy:** autosave on beacons, mission beats, vehicle repairs; 3 rotating slots + quicksave; death reloads last checkpoint (checkpoints = beacon + mission objective start). Save file is versioned (see Tech Arch §7).

---

## 7. PERFORMANCE BUDGET (Ultra @ 1440p, RTX 3070)

| Budget | Target |
|---|---|
| Frame | 16.6 ms: game thread ≤ 5 ms, render thread ≤ 5.5 ms, GPU ≤ 14 ms, RHI ≤ 2 ms |
| Draw calls | ≤ 3,500 (Nanite cluster pipeline carries most geometry) |
| VRAM | ≤ 8 GB at High, ≤ 12 GB Ultra (pool budget enforced via r.Streaming) |
| Physics | ≤ 2.5 ms; ragdoll budget 32 active (oldest freeze → fade at 60 m); Chaos GC fields 4 concurrent |
| Foliage | grass 120 m, trees LOD switch 250 m, impostors 400 m+, HLOD1 1.5 km, HLOD2 4 km |
| Streaming | no hitch > 8 ms during 30 km/h driving; World Partition cell 512 m, preload 1 cell ahead |
| Min spec (30 FPS @ 1080p, RTX 2060 / RX 5700) | FSR Balanced, Lumen SW, foliage −40%, shadow dial 2 |

Scalability presets Low/Medium/High/Ultra map to: shadow quality, Lumen HW/SW, foliage density scalar (1.0/0.8/0.6/0.35), volumetric clouds, TSR/DLSS/FSR mode, texture pool. Upscalers: DLSS 3 / FSR 2 / TSR with dynamic res.

---

## 8. DIFFICULTY & SESSION DESIGN

Presets: **Wanderer / Traveler / Roadhard / Survivor** (dmg taken 0.5/0.75/1.0/1.35, enemy accuracy 0.5/0.75/1.0/1.2, resource drops 1.3/1.1/1.0/0.8). Chapter beacons every 20–30 min guarantee safe save+vendor loops. Vertical slice = Ch. 1–3 ≈ 75–90 min.
