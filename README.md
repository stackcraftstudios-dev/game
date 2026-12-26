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

## Play the browser game — SHONEN OVERDRIVE

A complete anime arena brawler (separate from the UE5 project) lives in `anime-brawler/`:

- **Play now:** the **LIVE PREVIEW** link in this session, or download `Releases/SHONEN_OVERDRIDE...` → see below
- Six styles with signature attacks: Jujutsu Kaisen (Blue/Red/Hollow Purple), Tokyo Ghoul (Kagune), Kaiju No. 8 (Smash/Cannon), DBZ (Ki volley/**Kamehameha**/Instant Transmission), Record of Ragnarok (Sky Eater/Divine Reflection), Tokyo Revengers (**Mikey's Kick**/Time Leap)
- Cel-shade + outlines, god rays, soft shadows, ACES tone map, physics ragdoll chunks, verlet scarf, cinematic intro, wave survival, synth audio
- Quality menu incl. "Upscaler (DLSS-style)" (resolution scale — the honest browser equivalent; NVIDIA DLSS cannot run in a browser)
- Design brief: [docs/07_Anime_Browser_Game_Prompt.md](docs/07_Anime_Browser_Game_Prompt.md)
- Offline download: `Releases/SHONEN_OVERDRIVE_browser_v1.zip` (unzip → double-click `index.html`)

## Download & play the UE5 project (setup kit)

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
