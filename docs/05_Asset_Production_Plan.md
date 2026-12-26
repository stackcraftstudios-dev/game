# THE GREEN AFTER — Asset Production Plan (v1.0, Milestone 1)

> PBR metal/rough everywhere. Textures: **BaseColor (sRGB)**, **Normal**, **ORM packed (Occlusion=R, Roughness=G, Metallic=B)**, Emissive packed separately, Height where parallax is used. 4K hero / 2K props / 1K clutter. Trim sheets + atlases wherever possible.

---

## 1. NAMING & IMPORT CONVENTIONS

| Type | Pattern | Import settings |
|---|---|---|
| Static mesh | `SM_<Category>_<Name>_<Var>` — `SM_Prop_Barrel_01` | Nanite on (opaque), Collision: custom (per asset table), Lightmap: none (Lumen), Nanite fallback ≤ 1,000 tris |
| Skel mesh | `SKM_<Char>_<Outfit>` | SkinCache on, 4 influence max for crowd, 8 for cast |
| Geometry collection | `GC_<Name>` | Geometry Collections from SM; damage threshold per zone table (Tech Arch §3.3) |
| Texture | `T_<Asset>_<Map>` — `T_Barrel_01_BC` / `_N` / `_ORM` / `_E` | BC: sRGB on; N/ORM/Height: sRGB **off**, compress: masks=BC5 (N) / masks=BC7 (ORM) |
| Material instance | `MI_<Asset>_<Variant>` | Parent chain ≤ 2 deep; per-instance scalar params for tint/wear |
| Niagara | `NI_<Effect>_<Var>` | GPU sims for rain/snow/embers; CPU only < 500 particles |
| Anim | `A_<Char>_<Action>` / montage `AM_<Char>_<Event>` | Root motion on for traversal set |

**Texture groups:** `World` (landscape RVT, 512–1K streaming), `Prop`, `Hero`, `Character`, `Decal`. Landscape uses runtime virtual textures — landscape materials never stream as regular textures.

---

## 2. SOURCE PLAN — WHERE EVERYTHING COMES FROM

Exact Fab/Quixel search terms in `backticks`. Licenses: Quixel/Fab standard license covers UE use; Poly Haven CC0; Kenney CC0; Sketchfab only CC-BY/CC0 — verify per model.

### 2.1 Terrain & geology (photogrammetry/scan quality)
| Need | Search terms | Source |
|---|---|---|
| Cliffs/rock sets | `rock cliff mossy temperate`, `granite boulder weathered`, `limestone outcrop` | Megascans via Fab |
| Salt flat crust | `salt flat cracked earth`, `desiccated mud cracks` | Megascans |
| Cave/mine rock | `cave rock interior`, `sandstone tunnel` | Megascans |
| Scree/rubble | `gravel pile`, `scree slope`, `rubble concrete debris` | Megascans |
| Ground materials | `mossy forest floor`, `meadow grass landscape`, `mud wet rutted`, `snow packed trail`, `cracked asphalt`, `gravel shoulder road`, `salt pan` | Megascans + Poly Haven (`aerial_grass_rock`, `snow_02`, `muddy_grass_ground`) |

### 2.2 Trees & vegetation (8 species minimum)
Species-accurate per biome table in World Blockout §2:

| Species (in-world role) | Search terms | Source plan |
|---|---|---|
| Quaking Aspen (Vale groves, white trunks) | `aspen tree pack`, `populus tremuloides` | Fab (SpeedTree aspen packs exist) or Megascans individual trees |
| White Oak (Greenway giants) | `oak tree mature speedtree` | Fab SpeedTree `Oak` series |
| Longleaf Pine (Greenway east, fire ecology) | `pine tree tall speedtree` | Fab SpeedTree pine |
| Silver Birch (floodline margins) | `birch tree cluster` | Megascans/Fab |
| Red Maple (autumn tint pockets) | `maple tree seasonal` | Fab |
| Eastern Redbud (meadow accent, spring pink) | `redbud tree flowering` | Fab/Megascans |
| Willow (floodline waterline) | `willow tree river` | Fab |
| Dead Snag + fallen logs (all forests, 3% of stands) | `dead tree snag`, `fallen log mossy`, `stump weathered` | Megascans |

Requirements per species: trunk+branch **Nanite** mesh, leaf cards with 2 wind phases (vertex anim material: `WPO` trunk sway 0.5° + leaf flutter), **season tint** via per-instance color (PCG random 0.85–1.15 luminance + biome hue), **impostor** far LOD (built via UE Impostor Baker) at 400 m, billboard card 2× res 1024. Undergrowth: `fern cluster`, `bush shrub understory`, `grass clump meadow`, `wildflower mix`, `moss patch rock`, `mushroom cluster dead wood` (Megascans/Fab).

**100k+ instanced forests:** HISM via PCG graphs (Tech Arch §3.4). Per-cell budgets in World Blockout §7.

### 2.3 Buildings & cities
| Need | Search terms | Source |
|---|---|---|
| Modular building kits (downtown) | `modular building kit city`, `skyscraper modular facade` | Fab (e.g., "Modular City Building" packs) + custom trim sheet |
| Brick row houses (Old Town/Residential) | `brick apartment building modular`, `brownstone facade` | Fab |
| Industrial/refinery | `industrial modular kit factory`, `oil refinery pipes`, `grain silo` | Fab + Megascans details |
| Sheds/barns/bungalows (Vale, towns) | `barn wooden modular`, `cabin log`, `suburban house kit` | Fab, Kenney `city-kit` as blockout provenance |
| Window parallax interiors | (custom material) 24 interior cubemap photos | **Poly Haven HDRIs + own photo plates** for parallax masks |
| Subway/metro kit | `subway station modular`, `tunnel concrete segments` | Fab |

City trim sheet: one **4K master trim** (concrete, brick, glass frames, curbs, gutter, vents) + per-neighborhood `MI` tint — keeps 46 mid-rises in ~6 materials.

### 2.4 Vehicles (12 drivable + traffic dressing)
Silhouette-first, hard-surface modeling in Blender; reference boards per class. LOD0 ≤ 120k tris (Nanite), LOD via Nanite automatic; interior cabin for hero vehicles only (Ró gets full interior + Wren's clutter kit).

| Vehicle | Real-world reference | Priority |
|---|---|---|
| Pilgrim pickup ("Ró") | 1970s F-series × Cheyenne | Hero — M2 |
| Meridian Courier sedan | 2010s econobox | M2 (traffic needs it) |
| Goliath semi | US conventional cab | M3 (Ch.11 boss base) |
| Kestrel motorcycle | dual-sport 450 | M3 |
| Trailhead off-roader | 80s Toyota Hilux lineage | M3 |
| Skiff-M boat | 16 ft aluminum jet skiff | M3 (Ch.5) |
| Van / Bus / Ambulance / Fire truck / Tractor / Buggy | municipal fleet mix | M3–M4 |
| Traffic dressing cars (4 shells) | generic 90s–00s | M3, low LOD |

Chaos vehicle setup shares one **tire/suspension config library**; bodies differ by mass/chassis curves (GDD §4.3 table).

### 2.5 Characters
- **MetaHuman Creator:** Juno (19, hazel eyes, dirt-scuffed cheek shader variant), Wren (24, locs, toolbelt), Reyes (48, silver temples, wool coat), Amara (41), Sable (27, scarred knuckles), Marisol (63). Runtime hair: **hair cards** (MetaHuman grooms converted) — strands only in cutscene close-ups.
- **Clothing:** Marvelous Designer → Alembic → Chaos Cloth for outerwear on cast; trims via ZBrush sculpts. 20 NPC models = 5 MetaHuman bases × outfit variations + 10 bespoke crowd outfits (worn workwear palette).
- Skin: 4K albedo + cavity/detail normal + SSS profile per skin tone set; eye/lash from MetaHuman defaults.
- Rigs: MetaHuman rig + custom **Juno gameplay rig layer** (IK feet, IK hands, survey/book poses, vehicle entry, climbing).

### 2.6 Props library (≥ 300 unique — breakdown)
| Category | Count | Examples / search terms |
|---|---|---|
| Street furniture | 70 | hydrant, traffic light (3 states), bus stop, mailbox, parking meter, bench, bin ×3 — `street props pack city`, `traffic light usa` |
| Interior dwell | 90 | furniture sets, kitchenware, beds, shelves — `apartment furniture pack`, `kitchen props` |
| Forest/nature | 60 | stumps, rocks, bird nests, trail blazes — Megascans |
| Industrial | 50 | barrels (5), crates (6), pipes, valves, forklift, pallets — `industrial props pack`, `oil barrel rusted` |
| Scavenger/settlement | 30 | tarps, rope bridges, camp kits, solar panels, jerry cans — `survival camp props` |
| Signature/misc | 30 | radio stations, survey beacons, Juno's map table, Wren's toolbox, booth props |

### 2.7 Weapons/tools & gadgets
Vesper, Longeye, Mule, Whisper crossbow, tranq pistol, pipe wrench, machete, stun baton, Molotov, pipe bomb, trip mine + **gear**: field satchel (backpack w/ flap physics), flashlight (diesgetic handheld), map & compass (physical in-hand), winch hook, camera (photo mode). Each: 1K–2K, ≤ 25k tris, first-person + third-person poses.

### 2.8 Audio asset list
| Set | Count | Plan |
|---|---|---|
| Foley footsteps | 12 surfaces × 8 actions × wet/dry | record + SFX library; MetaSounds blend |
| Vehicles | 3 engines layered (pickup/bike/semi) | engine loop capture + Synth tool pitch-shift per RPM |
| Weather | rain, storm, wind, snow hush, fog breeze | field recordings + NI-tied beds |
| Ambiences | 7 biomes, day/night variants | 2-layer (bed + stochastic events) |
| Weapons/impacts | 40 sets | record + processed layers |
| Music | 12 cues + 4 vertical layers | adaptive: MetaSounds director (Tech Arch §6) |
| Voice | cast (5 principals) + 30 NPC barks + 2 radio DJs | studio record, 48 kHz |

### 2.9 VFX (Niagara)
Rain GPU (250k), snow, embers/ash (Ch.5), dust motes, leaf shed bursts, smoke plumes, fire cones (set piece), impact decals + debris bursts (GC events), god-ray dust, waterfall mist, vehicle skid/dust/exhaust layers, muzzle flashes, blood-less impact puffs (T-rated), dam flood spray.

---

## 3. BUDGETS (LOD/poly/texture)

| Asset class | LOD0 tris (Nanite) | Textures | Screen size rule |
|---|---|---|---|
| Hero tree | 60–120k (Nanite) | 2K atlas (bark/leaf) | imposter ≥ 400 m |
| Rock/cliff hero | 80k | 2–4K | HLOD merge ≥ 1.5 km |
| Building modular piece | 20–40k | shared trim 4K | per-neighborhood ≤ 8 materials |
| Vehicle | ≤ 120k (+ interior 30k) | 2K + 4K hero | ≤ 350 m LOD switch (imposter 700 m) |
| Prop | 500–8,000 | 1K (2K first-person) | texture pool slot 4 MB |
| Character (cast) | 60–80k + groom | 4K face / 2K body | |
| Crowd NPC | 8k | 512 shared atlas | swap to ultra-low at 120 m |

**VRAM math guardrail:** 4K BC1 ≈ 10.7 MB, BC7 ≈ 21 MB, BC5 normal ≈ 21 MB → hero asset full set ≈ 60 MB; keep resident hero set ≤ 40 assets per streamed region ⇒ ≤ 2.4 GB region resident, streaming pool 6 GB (High).

## 4. PRODUCTION PLAN (26 weeks → vertical slice at W12)

| Weeks | Work |
|---|---|
| W1–2 | Blockout the slice arenas in-engine (valley, highway stretch, Meridian edge), grey-box traversal + vehicle handling passes |
| W3–5 | Terrain tooling: landscape tiles, RVT stack, road spline system v1, PCG graphs v1 |
| W6–8 | Character: MetaHuman cast, movement set (locomotion/vault/climb), **active ragdoll v1** |
| W9–10 | Vehicle: Ró playable, surface grip, fuel, damage v1 |
| W11–12 | **Vertical slice assembly:** Ch.1–3 flow, Convoy Run set piece, HUD v1, save v1 → internal playtest gate |
| W13–18 | World: full 8×5 km terrain + roads; Meridian city kit placement; Mass crowd/traffic v1 |
| W19–22 | Narrative: Ch.4–9 levels, cutscenes, radio system, choice flags through quests |
| W23–24 | Set pieces 2–4 (Fireline, Rooftop, Dam), skill trees, economy |
| W25–26 | Act III + endings, optimization pass (profiling checklist), slice re-test with M4 test plan |

**Team-shape assumption (for the plan):** 1 tech designer (me/systems), 2 environment artists, 1 character artist, 1 animator, 1 audio designer (contract), 1 narrative designer. Solo-dev path: double timeline, cut Mass AI to 1 prototype cell.

## 5. UNAVAILABLE-ASSET FALLBACKS
If a specific pack is unaffordable/missing: use Megascans equivalents (same biome tags), Kenney kits as blockout→placeholder art pipeline (naming intact so swap is 1:1), Poly Haven HDRIs for parallax interiors, and capture own photo plates for facade textures (licensed, ours). Never block systems work on art: every asset ships with a **grey-box twin** with same names/collision so code and levels proceed.
