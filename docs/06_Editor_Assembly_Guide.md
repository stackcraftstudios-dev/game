# THE GREEN AFTER — Editor Assembly Guide (Milestone 2 companion)

> Turn this source tree into a playable project in UE **5.4.x**. Every step is concrete; asset names match the code's expectations exactly. Estimated first-pass time: **1.5–2 hours** for steps 1–7, then the slice arenas as needed.

---

## 1. Prereqs & build

1. **UE 5.4.x** (Epic Games Launcher, binary build), **Visual Studio 2022 17.8+** with "Game development with C++" workload, .NET 6.
2. Right-click `GreenAfter.uproject` → **Generate Visual Studio project files**.
3. Open the solution → Development Editor / Win64 → **Build**. First build ≈ 6–10 min.
   - If `EngineAssociation` mismatches your launcher (e.g. you have 5.4.4), edit `"EngineAssociation": "5.4"` in the `.uproject` accordingly.
4. Launch the editor. The C++ character already moves with WASD once inputs exist (step 4).

**Known point-release API risks** (if your 5.4.x minor version differs):
- `UTireConfig::SetFrictionScale` — if missing, set the `FrictionScale` UPROPERTY directly.
- `UHierarchicalInstancedStaticMeshComponent::RemoveInstance` — stable in 5.4; if your version differs, remove via `UFoliageInstancedStaticMeshComponent` wrapper.
- Chaos vehicle field names (`FWheelSetup`, `FSuspensionSetup`) shifted in 5.5+; this project targets 5.4 naming.

## 2. Editor maps & World Partition

1. **File → New Level → Open World** template → save as `/Game/Maps/World/L_Meridian`.
2. Select World Settings → World Partition → **Cell size: 51200** (512 m), **Loading range: 76800** (768 m). Enable **HLOD layer** (HLOD1 at 1,500 m, HLOD2 at 4,000 m per Tech Arch 4).
3. In **Window → World Partition → Data Layers**: create `DL_Act1`, `DL_Act2`, `DL_Act3`, `DL_NightCity`, `DL_Flooded`, `DL_MeridianOccupied`, `DL_MeridianFreed`, `DL_WinterSpine` (names match docs/03 §4).
4. Add **Landscape** per docs/04 (4 × 2 km² tiles, 1009×1009, 2 m quads). Assign the 8-layer material (grass/dirt/mud/rock/sand/snow/asphalt/gravel) and a **Runtime Virtual Texture** covering landscape + roads.
5. Project Settings → Maps: set **Editor Startup Map** and **Game Default Map** to `L_Meridian` (or the slice maps in §10).

## 3. Physical materials & surfaces (tire grip)

Create these `PhysicalMaterial` assets in `/Game/Materials/Surfaces/` and register each on its landscape paint layer / road spline:

| Asset | Friction (GDD 4.3) | SurfaceType tag |
|---|---|---|
| PM_Asphalt | 1.05 | SurfaceAsphalt |
| PM_AsphaltWet | 0.72 | SurfaceAsphaltWet |
| PM_Concrete | 0.95 | SurfaceConcrete |
| PM_Gravel | 0.78 | SurfaceGravel |
| PM_Dirt | 0.70 | SurfaceDirt |
| PM_Mud | 0.50 | SurfaceMud |
| PM_Snow | 0.32 | SurfaceSnow |
| PM_Grass | 0.62 | SurfaceGrass |

`UGAVehicleEffectsComponent` reads `PhysMaterial->GetName()` → looks it up in the **SurfaceFriction** TMap (set per-vehicle on BP_GAVehicle), so names must match the asset names in this table.

## 4. Enhanced Input assets (exact list)

Create in `/Game/Input/`:

**IA_* assets** (Input Action), value types:
| Asset | Type | Triggers/Modifiers |
|---|---|---|
| IA_Move | Axis2D (Vector2) | WASD keys + gamepad LS (Swizzle: YXZ, Negate Y) |
| IA_Look | Axis2D | Mouse XY + RS (Swizzle, Negate Y for pad) |
| IA_Sprint | Digital(bool) | Shift (Hold) / L3 |
| IA_Traversal | Digital(bool) | Space / A |
| IA_Crouch | Digital(bool) | C / B |
| IA_Interact | Digital(bool) | E / X |
| IA_Survey | Digital(bool) | Mouse Right hold / LT — **Hold trigger**, release fires Completed |
| IA_Flashlight | Digital(bool) | F / D-pad Up |
| IA_Map | Digital(bool) | M / RS click |

**IMC_IM_Default** (Input Mapping Context): add all nine mappings above, priority 0.

Then open **BP_GACharacter** (step 5) and assign `DefaultMappingContext` + all `IA_*` properties (Details → GA|Input). This is mandatory — the C++ binds only if the asset references exist.

## 5. Character blueprint

1. In Content Browser: **All classes → AGACharacter → right-click → Create Blueprint subclass** → `BP_GACharacter` at `/Game/Characters/Juno/`.
2. Assign input assets (step 4) + get-up montages when available:
   - `GetUpFaceUp` = AM_GetUp_Front · `GetUpFaceDown` = AM_GetUp_Back (see §6).
3. Add the skeletal mesh (MetaHuman body after §9; any UE mannequin works for grey-box).
4. AnimBP grey-box: State machine Idle/Walk/Run/Sprint + one **AnimNode "Blend Mesh by Physics Blend Weights"** (or leave — the ragdoll still works visually with a plain AnimBP).
5. For traversal montages: bind a function to `OnTraversalStarted` → play `AM_Vault` (ETraversalKind::Vault) / `AM_Climb` (Climb).
6. Set the pawn class: Project Settings → Maps → GlobalDefaultGameMode stays `/Script/GreenAfter.GAGameMode`; either add `DefaultPawnClass="/Game/Characters/Juno/BP_GACharacter.BP_GACharacter_C"` under `[/Script/GreenAfter.GAGameMode]` in `Config/DefaultGame.ini` (uncomment the prepared line), or make `BP_GAGameMode`.

## 6. Physics asset & ragdoll montages

1. Create the physics asset on the character skeleton (or import MetaHuman's). Apply the **joint-limit + mass table** in docs/03 §3.2 (pelvis 12 kg, head 5 kg, calf 3 kg...). Key settings: `Solver Iterations 8` (set in DefaultEngine.ini already), sleep linear 10 cm/s / angular 5 deg/s.
2. Ragdoll collision preset: the code switches the mesh to the built-in **Ragdoll** profile; nothing to configure.
3. **Get-up montages:** animate (or motion-match) `AM_GetUp_Front` and `AM_GetUp_Back`; enable **Root Motion**; the code re-seats the doll under the capsule before playback, so align root-to-pelvis at frame 0.
4. Test: in PIE, type `DamagePawn 50` — the character ragdolls at ≥35 damage and gets up via the face-up/down montage (fallback: instant restore if montages are unassigned).

## 7. HUD widget

1. Create `WBP_HUD` (UserWidget parent **GAHUDWidget** — appears under "All classes").
2. Optional direct-bind widgets (names must match): `HealthBar` (ProgressBar), `StaminaBar`, `InteractPrompt` (TextBlock), `TimeWeatherText`, `CompassText`, `InjuryIcon` (Image).
3. Or implement the `BP_On*` events (health vignette, injury limb silhouettes, ink-splat effect on `BP_OnSurveyedInk`).
4. Project Settings → GAPlayerController: set **HUDClass = WBP_HUD** (Details on BP subclass or DefaultGame.ini `HUDClass=` line under `[/Script/GreenAfter.GAPlayerController]`).

## 8. Vehicle: BP_GAVehicle_Ro ("Ró", GDD 4.3 numbers)

1. Subclass **AGAWheeledVehiclePawn** → `BP_GAVehicle_Ro` at `/Game/Vehicles/Ro/`. Add the pickup SKM/mesh (assets per docs/05 §2.4).
2. On the movement component (Details → Vehicle Movement):
   - **Mass 1850 kg**; 4 wheel setups, bone names `wheel_fl / fr / rl / rr` (matching the physics asset bodies + `WheelBoneNames` default on the Effects component).
   - Wheel radius 38 cm; suspension **Natural Frequency 1.8 Hz**, **Damping Ratio 0.7**.
   - Engine: Max RPM 5200; torque curve keys: `{0:150, 1000:220, 3600:320, 5200:210}` Nm.
   - Transmission: 5 gears ratios `{2.8, 1.9, 1.45, 1.05, 0.85}`, shift time 0.35 s (auto).
   - Differential: RearWheelDrive.
3. Create `UTireConfig` assets (one per surface class or one shared + runtime scaling): the Effects component's **TireConfigs** array (order = wheel order) gets them; set base friction 1.0. Surface tuning flows through the SurfaceFriction map (§3) + wetness multiplier.
4. Enable hit events (the pawn does this in BeginPlay), convert the body to a **Geometry Collection** for deformation (docs/03 §3.3 thresholds), assign `DetachedWheelMesh` (SM wheel) for pop-off.
5. Assign `VehicleId = Ro` on the Fuel component (save system key — must stay stable).
6. Vehicles auto-implement the **Drive** interact prompt; proximity + E enters (camera rig included: 6.5 m boom).

## 9. MetaHuman import (cast)

1. Quixel Bridge/Fab → MetaHuman → Juno/Wren/Reyes/Amara/Sable/Marisol presets → **Download + import** (groom → convert to cards for runtime, strands only for cutscenes).
2. Retarget onto the gameplay skeleton; keep the `pelvis`, `spine_02`, `hand_r`, `wheel_*` socket names the code references (`hand_r` for the flashlight).
3. Clothing: Chaos Cloth asset for outerwear (docs/05 §2.5); do NOT enable cloth on crowd variants.

## 10. Slice arenas (Ch. 1–3 maps)

Create `/Game/Maps/Slice/` levels using the World Partition world as a base or standalone:
- **L_Ch1_Valley**: Ashfall Vale terrain paint + relay tower props. Set piece recipe: physics relay mast (SM + GC) pinned by Chaos constraint → player uses Interact on a `BP_WinchPoint` (implement `IGAInteractable`, run a 60 s timer, apply impulse to free the mast, spawn debris). Place **AGATimeOfDayManager** + **AGAWeatherManager** (storm start: ForceWeather(Storm, 8) from the Sequencer blueprint track), ALALandmark (`LM_AshfallRelay`).
- **L_Ch2_Highway**: I-9 stretch with an `AGARoadSpline` (Width 1480, Interstate PM_Asphalt) + traffic dressing + Convoy Run trigger volumes (spawn 12 vehicles within 300 m window via Level Sequence + Blueprint).
- **L_Ch2_MeridianEdge**: city block dressing + the Ch. 2 Reyes cutscene camera markers.
- Each map: NavMeshBoundsVolume for AI, GameMode override per chapter (ChapterName on AGAGameMode), autosave beacon actors (call `UGASaveSubsystem::Autosave("Beacon")` on overlap).

## 11. AI setup

1. Place **NavMeshBoundsVolume** over play areas.
2. Subclass **AGAEnemyCharacter** per archetype: BP_Enemy_Scout (health 60), BP_Enemy_Trooper (100), BP_Enemy_Heavy (220 + breakable armor).
3. Behavior tree `BT_Enemy` layout (keys already exist: `TargetActor` Object, `LastKnownLocation` Vector, `SquadState` Enum):
   - Selector: [Combat branch — Decorator: SquadState==Combat] → Attack (roles read `UGASquadSubsystem::GetRoleFor`) · [Search branch — ==Search] → `GetSearchRing` MoveTo loop, 45 s · [Suspicious] → MoveTo LKP, dwell 8 s · [Patrol] → route loop.
4. Perception is configured in C++ (sight 30 m/70°, hearing 6 km range shaped by loudness) — do not override in editor.
5. Squad barks: bind `OnSquadBarkedDelegate` to a VO component (LineKey → MetaSounds cue: `ContactSpotted`, `HeardSomething`, `SquadBroken`).

## 12. Day/night, weather, save wiring

1. Drop `AGATimeOfDayManager` into each level: assign `SkyMPC = MPC_Sky` (create the collection with params `SunDirection` (Vector), `SunElevation`, `NightFactor`, `Wetness`, `CloudCoverage`, `WindIntensity`). Materials use Collection Parameters → city lamps/windows gate on NightFactor > 0.4.
2. `AGAWeatherManager`: assign `WeatherMPC` (same collection), `RainSystemAsset` (NI_Rain, user param `User.Rate`), `SnowSystemAsset` (NI_Snow). Weather director overrides: Level Sequencer / quest blueprint calls `ForceWeather(...)`.
3. Save: no setup needed — subsystems auto-register. Beacons call `Autosave("Reason")`; menus call `QuickSave`/`LoadLatest`. Save slots rotate `GA_Autosave0..2` + `GA_Quick` (GDD 6 policy).

## 13. Profiling quickstart (docs/03 §9 checklist)

```
stat unit        · stat fps          · stat chaos
stat foliage     · stat memory       · stat nanite
p.Chaos.DebugDraw 1                  · ProfileCmd: StartFPSChart / StopFPSChart
```
Budget gates: game thread ≤ 5 ms, render ≤ 5.5 ms, GPU ≤ 14 ms, physics ≤ 2.5 ms, no streaming hitch > 8 ms on the Granger's Cross → Meridian gate drive.

## 14. Acceptance test (Milestone 2 exit criteria)

| # | Test | Pass |
|---|---|---|
| 1 | PIE: WASD + sprint drains stamina; < 10 stamina blocks sprint | |
| 2 | Jump/vault 1.2 m crate; climb 2 m ledge; blocked at 3 m wall | |
| 3 | console `DamagePawn 50` → full ragdoll → get-up montage face-up/down correct | |
| 4 | Light hit (`DamagePawn 10`) → arm flinch only, no canned anim | |
| 5 | Enter vehicle (E) → drive on asphalt vs mud → audible/visible grip change; wet multiplier after ForceWeather(Rain) | |
| 6 | Drive into small HISM tree at 40 km/h → instance removed, physics tree falls along velocity | |
| 7 | Vehicle impact > 300 cm/s Δv → zone damage event fires; >1200 → wheel prop detaches | |
| 8 | Hold Survey near a landmark with LOS → OnLandmarkSurveyed fires once; persists after Autosave/LoadLatest | |
| 9 | Time-of-day sweeps 24 h in 45 min; NightFactor gates a test lamp material | |
| 10 | Enemy squad: shoot → flinch; kill one → role reassign; kill two → Broken + bark | |
