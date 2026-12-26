# THE GREEN AFTER — World Blockout Plan (v1.0, Milestone 1)

> World: **8 km (X, east) × 5 km (Y, north) = 40 km²**, origin (0,0) at southwest corner. Coordinates below in meters. Seamlessly streamed via World Partition — zero loading screens.

---

## 1. REGION MAP (ASCII blockout)

```
Y
5000 ┌───────────────┬──────────────────────┐
     │ THE SPINE     │  GREENWAY FOREST     │
     │ (mountain,    │  (old-growth,        │
     │  dam, snow)   │   densest canopy)    │
3800 ├──────┬────────┴──────┬───────────────┤
     │CROSS-│  ASHFALL VALE │  GREENWAY     │
     │ROADS │  (home valley)│  EAST (meadow)│
2600 ├──────┴───┬───────────┴───┬───────────┤
     │ SALTFLATS │  MERIDIAN     │ FLOODLINE │
     │ & REFINERY│  BELT (city)  │ (wetlands,│
     │           │  downtown+old │  flooded  │
     │           │  town)        │  suburbs) │
1300 ├───────────┴──────┬────────┴───────────┤
     │  SALTFLATS SOUTH │  FLOODLINE SOUTH   │
  0  └──────────────────┴────────────────────┘
     0        2000      4000       6000     8000  X
```

## 2. BIOME / DISTRICT TABLE (7 districts ≥ 6 required)

| # | District | Area | Palette (key words) | Terrain height | Signature | Chapters |
|---|---|---|---|---|---|---|
| 1 | **Ashfall Vale** | 4.0 km² (center 2,600,3,200) | warm green/gold, woodsmoke | 40–120 m | tutorial valley, settlement, relay tower set piece | Ch.1, 3 |
| 2 | **Greenway Forest** (+ East meadow) | 9.0 km² | deep green, god-rays, moss | 45–240 m | old-growth 100k+ trees, fire towers, ch.5 fire | Ch.4, 5 |
| 3 | **Meridian Belt** | 6.0 km² (center 4,200,1,800) | teal/sodium, glass + rust | 30–60 m plateau | downtown skyscrapers, old town, subway, crowds | Ch.2(edge), 6, 7, 12 |
| 4 | **Saltflats & Refinery** | 6.5 km² | bleach/sepia, cracked white earth | 28–45 m | refinery maze, Ghost Traffic interstate loop | Ch.9, 11 |
| 5 | **Floodline** | 6.0 km² | blue-green, water haze | 22–60 m | flooded suburbs (water at 22 m), boathouses, seed vault | Ch.5, 8, 10 |
| 6 | **The Spine** | 6.0 km² (northwest) | cyan/ice, granite | 240–620 m | mountain pass, dam, snow biome, hypothermia | Ch.8, 10 |
| 7 | **Crossroads County** | 2.5 km² | amber farmland | 35–90 m | Granger's Cross town, farm fields, windbreaks | Ch.2, 6, side stories |

**Terrain tiles:** 4 × (2 km² landscape, 1009×1009 @ 2 m/quad), height blend layers: grass, dirt, mud, rock, sand, snow, asphalt, gravel + RVT. Material layers auto-mapped by slope (rock > 35°), altitude (snow > 480 m in Spine), moisture noise (mud near water), road proximity (gravel shoulders within 3 m of dirt tracks).

## 3. ROAD NETWORK (~210 km total, all spline-driven)

| Road | Class | Path (key waypoints) | Length |
|---|---|---|---|
| **I-9 Old Interstate** | Interstate | runs SW→NE: (400,300) → (2,400,900) → (4,100,1,400) city ring → (6,900,3,600) → Spine tunnel (7,400,4,300) | 14.2 km |
| **County 12** | Two-lane | Vale (2,600,3,200) → Crossroads (1,800,2,800) → Meridian north gate (4,000,2,300) | 6.8 km |
| **Ridge Track** | Dirt | Greenway fire-tower loop, service roads off C-12 | 5.4 km |
| **Meridian grid streets** | City | 12×10 blocks, 80 m blocks, 16 m streets, 2 diagonals (avenues) | 38 km |
| **Causeway** | Bridge | Meridian → Floodline over drowned highway (1,300 m bridge) | 1.3 km |
| **Spine Pass** | Mountain road | switchbacks 6% grade, avalanche fences, ends at **Meridian Dam** (5,600,4,600) | 4.1 km |
| **Refinery loops** | Industrial | salt road + rail spur along Saltflats | 3.9 km |
| **Railway (dead)** | Rail | I-9 parallel, rusted rails, one derailed freight set piece near (3,000,1,100) | 16 km |

Infrastructure props on splines: guard rails (interstate/mountain), signage (numbered county routes = Juno's first map references), power lines (poles every 45 m along C-12 & refinery), 4 gas stations, 3 rest stops, 7 billboards, pothole decals auto-scattered by PCG with wear density ∝ road class.

## 4. CITIES & TOWNS

**Meridian (downtown + old town + waterfront):**
- Downtown core (4,100–4,900, 1,500–2,100): 8 towers 120–240 m (2 enterable at detail LOD — Archive spire & transit hub), 46 mid-rises 40–80 m, street grid with sidewalks/crosswalks/lights; neighborhoods: **Financial (skyscrapers), Residential Row (brownstones), Industrial Spur (SW edge), Old Town (2,900,1,500 — 3–5 floor brick, festival lanterns, the Understudy theater), Waterfront Docks (E edge, cranes, Ghost Traffic berth)**.
- Enterable buildings ≥ 25% (all story buildings + shops + metro mezzanines); rest get **window parallax interior** material (parallax-occlusion fake rooms).
- Subway: one 2-line loop, 6 entrances (2 flooded — the Seed Vault depot), caved-in section in old town.
- Mass AI: crowds daytime 120/cell, traffic 20/cell, streetlamps/windows ignite at NightFactor > 0.4.

**Towns (5):**
| Town | Loc | Pop | Identity | Chapter |
|---|---|---|---|---|
| Ashfall Vale | (2,600,3,200) | 220 | garden valley, Juno's home | 1, 3 |
| Granger's Cross | (1,800,2,800) | 90 | farm crossroads, grain elevator, barter hub | 2 |
| Farrow Neck | (6,200,1,400) | 140 | stilt town over floodline, boat culture | 5 |
| Rust Harbor | (7,200,2,000) | 110 | salvage docks, Sable's crew, lighthouse | 4, side 3 |
| Sentinel Pass | (5,600,4,200) | 60 | dam wardens' huts, winter gear vendor | 8 |

## 5. POI MASTER LIST (34 authored; landmark ★ = surveyable)

| ID | POI | Coord (m) | Type | Tie |
|---|---|---|---|---|
| ★1 | Ashfall Relay Tower | (2,540,3,310) | landmark/radio | Ch.1 |
| 2 | Vale Homestead | (2,600,3,180) | story | Ch.1, 3 |
| 3 | Elias's Locked Satchel Cache | (2,900,3,450) | cache | side 1 |
| ★4 | Granger Grain Elevator | (1,790,2,810) | landmark/vendor | Ch.2 |
| 5 | I-9 Wreckage Field | (2,150,1,000) | salvage | Ch.2 |
| ★6 | Meridian North Gate Checkpoint | (4,020,2,300) | military | Ch.2 |
| 7 | Roadside Clinic (Amara) | (3,900,2,350) | story | Ch.2 |
| ★8 | Fire Tower Greenway | (1,400,4,100) | landmark | Ch.4 |
| 9 | Sixes Camp (Sable) | (1,650,3,900) | camp | Ch.4 |
| 10 | Beacon Graveyard (stripped relays) | (2,100,4,300) | mystery | Ch.4→6 |
| 11 | Farrow Neck Marina | (6,150,1,380) | boats | Ch.5 |
| 12 | Flooded School Gym | (6,400,1,700) | interior | side 5 |
| ★13 | Greenhouse Spire (Meridian Ag Zone) | (4,700,1,600) | story | Ch.6 |
| 14 | Seed Vault Subway Depot | (3,300,1,900) | interior | side 5 |
| ★15 | Archive Spire (downtown, 240 m) | (4,500,1,800) | landmark/story | Ch.7, 12 |
| 16 | Transit Hub (enterable tower #2) | (4,420,1,740) | interior | Ch.7 |
| 17 | Rooftop Run Route (parapets) | (4,400–4,600,1,750–1,850) | set piece | Ch.7 |
| ★18 | Meridian Dam | (5,600,4,600) | landmark/story | Ch.8, 9 |
| 19 | Dam Warden Camp | (5,580,4,180) | camp | Ch.8 |
| 20 | Refinery Complex | (900,1,900) | combat/set piece | Ch.9 |
| 21 | Salt Cathedral (salt mine entrance) | (1,100,2,200) | interior | side 1 |
| 22 | Voice Sanctuary (radio farm) | (3,050,4,400) | story | Ch.10 |
| 23 | The Iron Herd's Yard | (1,500,1,500) | vehicle boss | Ch.11 |
| 24 | Meridian Gate Plaza | (4,480,1,780) | finale | Ch.12 |
| 25 | Rust Harbor Lighthouse | (7,280,2,060) | side 3 |
| 26 | Theater Understudy | (2,940,1,520) | side 7 |
| 27 | Herd Road Corridor | (2,000–3,000, 3,500) | wildlife | side 4 |
| 28 | Ghost Traffic Loop (I-9) | (4,100,1,400)±ring | physics toy | side 6 |
| 29 | Ferryman's Reservoir Skiff | (6,000,2,600) | winch salvage | side 8 |
| 30 | Tunnel I-9 Spine Bore | (7,400,4,300) | chokepoint | Ch.10 |
| 31 | Derailed Freight | (3,000,1,100) | rail set piece | Ch.6 |
| 32 | Orchards of Crossroads | (1,650,2,600) | farmland | side 4 |
| ★33 | Sentinel Ridge Fire Tower | (5,000,4,500) | landmark | Ch.8 |
| 34 | Quiet Memorial Wall (Meridian) | (4,460,1,810) | story | Ch.7, 12 |

## 6. WILDLIFE & AMBIENT LIFE

| Zone | Populations | Behavior notes |
|---|---|---|
| Vale/Greenway | deer herds (8–14), foxes, songbirds, trout in Vale creek | flee radius 25 m noise / 12 m sight; herd road side quest |
| Meridian | pigeons, dogs (packs of 2–4, territorial barks), crows at rooftops | dogs can be befriended (food item) — track POI for player |
| Floodline | herons, frogs (night chorus), carp in streets | fishing spots (photo + small game) |
| Saltflats | ground squirrels, buzzards circling thermals | buzzards = POI locators (mark carcasses = loot) |
| Spine | mountain goats (ledge physics fun), ravens | goat scat → hot springs (warmth sites) |

## 7. STREAMING & PERFORMANCE PLAN FOR THE BLOCKOUT

- Cell size 512 m; the 40 km² world = 160 cells; always-loaded "spine" actors (roads logic, quest markers) in a separate AlwaysLoaded layer.
- Trees budget: Greenway 100k+ instances total across cells (≈ 2.5k per forest cell), imposter LOD 400 m+, HLOD1 at 1.5 km merges into single-mesh clusters.
- River/water: Water plugin zones only in Floodline + Spine streams; buoyancy proxies for boat routes only (no per-triangle water sim).
- Occlusion: precomputed visibility per city cell (dense interiors), HW occlusion elsewhere.
- Test route for streaming hitches: Granger's Cross → Meridian north gate (drives farm→city transition + first Mass cells).
