# THE GREEN AFTER — Download & Play Quickstart

**Read this first: why there's no game `.exe` in this kit.**
Unreal Engine 5 games are *packaged* from inside the UE editor after the project's art/level content exists. This repo ships the complete **source code + configs + terrain + scripts** — the engine itself (multi-GB) and the editor-built content (maps, characters) live on your machine. This kit automates everything that can be automated: after one setup run you are **playing the grey-box vertical slice** (movement, active ragdoll, vehicle, falling trees, day/night + weather, survey, saves) in under an hour. Full photoreal slice follows `docs/06` + `docs/05` (asset imports + per-chapter assembly).

---

## What you need (one-time installs)

| Requirement | Where | Notes |
|---|---|---|
| **Unreal Engine 5.4.x** | Epic Games Launcher → UE → Library → `+` → 5.4 | ~35 GB disk |
| **Visual Studio 2022** (Community is fine) | https://visualstudio.microsoft.com | Check workload: **Game development with C++** |
| Windows 10/11 64-bit, 16 GB RAM, DirectX 12 GPU | — | RTX-class GPU for Lumen/nanite settings |

## 3 steps to play

**1. Download & unzip** this kit anywhere (e.g. `C:\Games\GreenAfter`).

**2. Double-click `setup\Setup-GreenAfter.bat`** — or from a terminal, for the full automated path:

```bat
setup\Setup-GreenAfter.bat -AutoSetup -Launch
```

The script:
- Finds your UE 5.4 install (or takes `-UE5Path "C:\Path\UE_5.4"`),
- Verifies VS 2022 + C++ tools,
- Generates project files and **builds the project** (~6–10 min first build),
- Appends `DefaultPawnClass → BP_GACharacter` to `Config/DefaultGame.ini`,
- With `-AutoSetup`, runs `setup/GA_AutoSetup.py` in-editor: creates the **9 Enhanced Input actions + mapping context**, the **8 physical materials** (asphalt 1.05 → snow 0.32), the MPC collection, `BP_GACharacter` (inputs pre-assigned), `BP_GAVehicle_Ro`, and a HUD shell — then prints a `REPORT` listing anything that still needs the manual steps in `docs/06`.

**3. Make a test arena and press Play:**
1. Editor → New Level → **Open World** → save as `/Game/Maps/Slice/L_Ch1_Valley`.
2. **Landscape mode → Import from file** → `Content/Heightmaps/HM_Ch1_Valley.png` → Material: any temp material → **Scale X/Y 400, Z 1.0** (heights are cm). `HM_Ch2_Highway.png` gives you the Ch. 2 corridor.
3. Drop in: `BP_GAVehicle_Ro`, an `ALALandmark`, `AGATimeOfDayManager`, `AGAWeatherManager`, some cubes/crates, `AGARoadSpline` (edit points → **Conform To Landscape** → **Build Road**).
4. If `-AutoSetup` failed, run `setup/GA_AutoSetup.py` via **Tools → Execute Python Script**.
5. **Play (PIE).**

## Controls (grey-box)

| Input | Action |
|---|---|
| `WASD` / mouse | Move / look · `Shift` sprint (drains stamina) · `C` crouch |
| `Space` | Jump / **vault ≤1.4 m / climb ≤2.6 m** (contextual) |
| `E` | Interact — drive vehicle, prompts from `IGAInteractable` actors |
| `F` | Flashlight · hold `RMB` (or `M`) Survey — inks landmarks into the map state |
| `M` | Map screen hook |
| Console `DamagePawn 50` | Full ragdoll + get-up montage · `DamagePawn 10` limb flinch |

## 10-minute physics tour (Pillar 1 in action)

1. Sprint at a 1.2 m crate → vaults with speed preserved.
2. `DamagePawn 50` on a ledge → ragdoll slides down slope, settles, gets up facing correctly.
3. Enter `BP_GAVehicle_Ro`, drive into a small tree ≥35 km/h → the instance is removed and a **live physics tree falls** along your velocity.
4. Hit a wall hard → zone damage event; hits > 12 m/s Δv pop a wheel prop.
5. Run `AGAWeatherManager` → `ForceWeather(Storm)`: grip drops 32% on the road spline; rain Niagara starts.
6. Hold Survey near the landmark → `OnLandmarkSurveyed` fires (ink your HUD/map off that event); `Autosave`/`LoadLatest` persists it.

## What's *not* in the grey-box yet (by design)

MetaHumans, get-up montages, photoreal materials, PCG forests, the city, cutscenes, the full Ch. 1–3 flow. Those are content/editor work — `docs/05` (exact Fab/Quixel search terms + budgets) and `docs/06` (chapter-by-chapter assembly) are the roadmaps. After content exists, **File → Package Project → Windows** produces your own standalone `.exe`.

## Troubleshooting

| Symptom | Fix |
|---|---|
| Build error mentioning `UTireConfig` / `RemoveInstance` | Your 5.4.x minor differs — see the "Known point-release API risks" table in `docs/06` §1 |
| Character T-poses | Expected grey-box; AnimBP comes with MetaHuman import (`docs/06` §9) |
| Vehicle doesn't move | Assign wheel setups + tire configs per `docs/06` §8 (bone names `wheel_fl/fr/rl/rr`) |
| Auto-setup REPORT lists failures | Each failure names its manual step in `docs/06` — nothing else was silently skipped |
| Editor slow on integrated GPU | Settings → Engine Scalability → Medium; disable Lumen HW |

Everything else: `README.md` (docs map), `docs/06_Editor_Assembly_Guide.md` (full assembly + acceptance tests), `docs/01–05` (design bible).
