# THE GREEN AFTER

Third-person, open-world, photorealistic action-adventure built in **Unreal Engine 5.4+** (C++ + Blueprints).
*A cinematic, story-driven adventure across a fully textured, living world of real forests, working roads and believable cities, where every body, vehicle and object obeys physics.*

**One-line pitch:** Juno, a 19-year-old cartographer, sets out to map the old world after a pre-collapse transmission promises *"Reset is possible. Come to Meridian."*

| | |
|---|---|
| Engine | Unreal Engine 5.4+ (Nanite, Lumen, World Partition, Chaos, Mass AI, MetaSounds) |
| Perspective | Third person (optional first person for driving/aiming) |
| Platform | PC — 60 FPS at 1440p on RTX 3070-class |
| Session | 10–15 h campaign; 45–90 min vertical slice (Ch. 1–3) |
| Rating | Mature (T–M), no gratuitous content |
| Tone | Epic, hopeful, wonder-filled — big set pieces, sweeping vistas, companionship |

## Documentation set

| # | Document | Status |
|---|----------|--------|
| 1 | [Game Design Document](docs/01_Game_Design_Document.md) | ✅ Milestone 1 |
| 2 | [Narrative Bible](docs/02_Narrative_Bible.md) | ✅ Milestone 1 |
| 3 | [Technical Architecture](docs/03_Technical_Architecture.md) | ✅ Milestone 1 |
| 4 | [World Blockout Plan](docs/04_World_Blockout_Plan.md) | ✅ Milestone 1 |
| 5 | [Asset Production Plan](docs/05_Asset_Production_Plan.md) | ✅ Milestone 1 |
| 6 | [Runtime code](Source/) — character + active ragdoll, Chaos vehicle, road spline + foliage damage, day-night/weather, save, squad AI, HUD (~3,900 lines C++) | ✅ Milestone 2 |
| 7 | [Editor Assembly Guide](docs/06_Editor_Assembly_Guide.md) — exact steps to assemble the slice (Ch. 1–3: city + forest + highway + ragdoll set piece) | ✅ Milestone 2 |
| 8 | Test plan, bug list, optimization notes, 6-month roadmap | ⏳ Milestone 3 |

## Download & play (setup kit)

1. Download the latest kit: **`Releases/GreenAfter_SetupKit_v0.2.zip`** (or Code → Download ZIP on GitHub).
2. Windows: install **UE 5.4** + **VS 2022 (Game development with C++)**, unzip, run `setup\Setup-GreenAfter.bat -AutoSetup -Launch`.
3. Follow `PLAY-QUICKSTART.md` — grey-box slice playable in under an hour; packaging your own `.exe` comes after content assembly (`docs/06`).

## Repository layout

```
Source/          C++ runtime code — Core (character, health, survey), Physics (active ragdoll,
                 impacts), Vehicles (Chaos pawn, fuel, effects), World (road spline, landmarks,
                 foliage damage), Systems (world state, save, day-night, weather), AI (perception,
                 squads, noise), UI (HUD base)
Config/          DefaultEngine.ini / DefaultGame.ini / DefaultInput.ini overrides
Content/         (built locally in UE — never committed; see .gitignore)
docs/            Design, narrative, tech, world, asset documents + editor assembly guide
```
