# THE GREEN AFTER — Technical Architecture (v1.0, Milestone 1)

> UE **5.4.x**, C++ (runtime) + Blueprints (content glue). Renderer targets: DX12, Nanite, Lumen, VSM, TSR.

---

## 1. STACK & PLUGINS

| Area | Choice | Notes |
|---|---|---|
| Language | C++18, game module `GreenAfter` (Runtime + Editor modules) | Blueprints for level glue, UI layout, sequencer only |
| Rendering | Nanite (all opaque geo), Lumen (HW if `r.Lumen.HardwareRayLight=1` supported, else SW), Virtual Shadow Maps, TSR + DLSS/FSR plugins | |
| Physics | Chaos: rigid bodies, `PhysicalAnimationComponent` + Control Rig **active ragdoll**, Chaos Vehicles, Chaos Destruction (Geometry Collections + Fields) | Fixed substep 60 Hz |
| World | World Partition + Data Layers, PCG Framework for vegetation/props, Landscape with runtime virtual textures | |
| Characters | MetaHuman identities + custom clothing; Control Rig for full-body IK | |
| AI | Behavior Trees + AIPerception + custom squad coordinator; Mass AI for city crowds/traffic (regional: only in Meridian belt) | |
| Audio | MetaSounds (engine layers, adaptive music), OCIO-free ACES filmic via default, `SoundConcurrency` | |
| Save | Custom `UGASaveGame` + `UGameInstanceSubsystem`, versioned | §7 |

**Enabled plugins:** `Paper2D` off; `ChaosVehicles`, `ChaosCloth`, `ChaosNiagara`, `Water` (extended for floodline), `ModelingToolsEditorMode`, `PCGTools`, `worldpartition` core, `MetaHuman` (if licensed), `EnhancedInput`, `CommonUI`, `GameplayInsights` (dev only).

---

## 2. PROJECT / FOLDER STRUCTURE

```
GreenAfter/
├─ Source/
│  ├─ GreenAfter/                  # primary runtime module
│  │  ├─ GreenAfter.Build.cs
│  │  ├─ Core/        GAGameMode, GACharacter, GAPlayerController, GAInteractable, GASurveyComponent
│  │  ├─ Physics/     GAActiveRagdollComponent, GADestructionManager, GAImpulseLibrary
│  │  ├─ Vehicles/    GAWheeledVehiclePawn, GAVehicleEffectsComponent, GAVehicleFuelComponent
│  │  ├─ World/       GARoadSpline, GAFoliageDamage, GALandmark, GAWorldSettings
│  │  ├─ Systems/     GASaveSubsystem, GATimeOfDayManager, GAWeatherManager, GAChoiceFlags
│  │  ├─ AI/          GAAIController, GASquadCoordinator, GANoiseEmitter
│  │  └─ UI/          GAHUDWidget, GAMapWidget, GARadialWheel
│  └─ GreenAfterEditor/            # editor-only: road builder actions, PCG validation, naming auditor
├─ Content/ (local, gitignored)    # maps, Blueprints, materials, Niagara, MetaSounds, UI
│  ├─ Maps/World/L_Meridian.umap + tile umaps (World Partition grid)
│  ├─ Maps/Slice/  L_Ch1_Valley, L_Ch2_Highway, L_Ch2_MeridianEdge (slice arenas + Sequencer)
│  └─ ...
├─ Config/DefaultEngine.ini, DefaultGame.ini, DefaultInput.ini
└─ docs/
```

**Naming:** `SM_` static mesh, `SKM_` skel mesh, `GC_` geometry collection, `M_`/`MI_` material/instance, `T_` texture, `NI_` Niagara, `AM_` anim montage, `BP_` blueprint, `GA_` gameplay tags. Collision profiles: `GA_Vehicle`, `GA_Ragdoll`, `GA_Character`, `GA_Prop`.

**Gameplay tags (sample):** `State.Ragdolled`, `State.Injured.Fracture`, `Surface.Wet`, `Choice.PRAG`, `Faction.Voice.Ally`, `Mission.Ch6.AmaraExposed`.

---

## 3. CORE CLASSES — KEY CODE

### 3.1 Character: `AGACharacter`

Movement values live on `UCharacterMovementComponent` config in the class (CDO):

```cpp
AGACharacter::AGACharacter()
{
    GetCharacterMovement()->MaxWalkSpeed           = 300.f;   // run
    GetCharacterMovement()->MaxWalkSpeedCrouched  = 160.f;
    GetCharacterMovement()->JumpZVelocity         = 520.f;   // ~70 cm apex
    GetCharacterMovement()->AirControl            = 0.4f;
    GetCharacterMovement()->BrakingDecelerationWalking = 1400.f;
    GetCharacterMovement()->bUseFlatBaseForFloorChecks = true;
    // Enhanced input bindings: Move, Look, Sprint, Vault/Climb, Survey, Interact...
}
```

Traversal state machine (`UGAMovementComponent` extension) resolves each `Space` press: **raycasts** down/forward at 4 heights (80/140/160/260 cm) → `Vault`, `Climb`, `Mantle`, or `Jump`. Climbing uses a `GA_Climbable` trace channel with per-surface max heights.

**Interaction & survey:** `UGASurveyComponent` ticks at 5 Hz; when the player holds `Survey`, it renders landmark sightlines (spline from camera to all `ALALandmark` in 1.5 km with LOS via `FCollisionQueryParams` against the landscape + buildings) and inks map patches into `UGAMapSubsystem`.

### 3.2 Active ragdoll: `UGAActiveRagdollComponent` (the core of Pillar 1)

```cpp
// GAActiveRagdollComponent.h (key API)
UENUM() enum class ERagdollCause : uint8 { Fall, Impact, Explosion, Vehicle, Melee, Scripted, Death };

UCLASS(ClassGroup=(GAPhysics), meta=(BlueprintSpawnableComponent))
class GREENAFTER_API UGAActiveRagdollComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UGAActiveRagdollComponent();
    void EnterRagdoll(ERagdollCause Cause, const FVector& Impulse, const FName& ImpulseBone);
    void ExitRagdollToAnimation();                       // called when get-up montage finishes
    bool IsRagdolled() const { return Mode == ERagdollMode::Ragdolled; }
    /** Partial hit-reaction: physicalize only the bones under BoneName */
    void FlinchAt(const FName& BoneName, float Strength, const FVector& Impulse);

protected:
    virtual void TickComponent(float Dt, ELevelTick, FActorComponentTickFunction*) override;
    void BeginGetUp(); void ApplyGetUpBlend(float Alpha);
    bool SettledEnough() const;                          // avg body speed < threshold
    bool IsFaceUp() const;                               // pelvis-up vs pelvis-down test

    UPROPERTY() TObjectPtr<UPhysicalAnimationComponent> PhysAnim;
    ERagdollMode Mode = ERagdollMode::Animated;
    float RagdollTime = 0.f, SettleTimer = 0.f, GetUpBlend = 0.f;
    UPROPERTY(EditDefaultsOnly, Category="GA|Ragdoll")
    float BlendInTime = 0.35f, SettleSpeed = 25.f, MaxRagdollTime = 12.f;
    UPROPERTY(EditDefaultsOnly, Category="GA|Ragdoll")
    TObjectPtr<UAnimMontage> GetUpFaceUp, GetUpFaceDown;
};
```

```cpp
// GAActiveRagdollComponent.cpp — core paths
void UGAActiveRagdollComponent::EnterRagdoll(ERagdollCause Cause, const FVector& Impulse, const FName& Bone)
{
    if (Mode != ERagdollMode::Animated) return;
    ACharacter* C = Cast<ACharacter>(GetOwner()); if (!C) return;
    USkeletalMeshComponent* Mesh = C->GetMesh();

    Mode = ERagdollMode::Ragdolled; RagdollTime = 0.f; SettleTimer = 0.f;
    Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
    // Drive the simulated pose with animation at a ramped strength so the
    // transition reads as "stumble → collapse", never "pop into doll".
    PhysAnim->SetSkeletalMeshComponent(Mesh);
    PhysAnim->ApplyPhysicalAnimationProfileBelow(TEXT("spine_02"), 0.01f, false, true);
    Mesh->SetSimulatePhysics(true);
    Mesh->AddImpulseToBone(Impulse, Bone, true);
    GetWorld()->GetTimerManager().SetTimerForNextTick([this, Bone, Impulse]{   // ramp strength next tick
        if (PhysAnim) PhysAnim->ApplyPhysicalAnimationProfileBelow(TEXT("spine_02"), 1.0f, false, true);
    });
    C->GetCharacterMovement()->DisableMovement();          // capsule stops driving motion
    C->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    // Flag for AI/quests/camera
    FGameplayTagContainer Tags; Tags.AddTag(GATagLibrary::State_Ragdolled);
    if (auto* ASC = C->FindComponentByClass<UGAAbilitySystemLite>()) ASC->ApplyTags(Tags);
}

void UGAActiveRagdollComponent::TickComponent(float Dt, ELevelTick, FActorComponentTickFunction*)
{
    ACharacter* C = Cast<ACharacter>(GetOwner()); if (!C) return;
    USkeletalMeshComponent* Mesh = C->GetMesh();

    if (Mode == ERagdollMode::Ragdolled)
    {
        RagdollTime += Dt;
        // 1. Camera & capsule follow the pelvis so the player keeps spatial control
        const FTransform Pelvis = Mesh->GetSocketTransform(TEXT("pelvis"));
        C->SetActorLocation(Pelvis.GetLocation() - FVector(0,0,C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f), false,
                            nullptr, ETeleportType::TeleportPhysics);
        // 2. Fall-damage is velocity-based (GDD §4.1); fire once, at the first big impact
        if (!bImpactScored && Mesh->GetPhysicsLinearVelocity(TEXT("spine_02")).Z < -600.f)
            { bImpactScored = true; ScoreFallDamage(); }
        // 3. Alive ragdolls get up once settled; dead ones sleep and count against the budget
        if (C->GetHealth() > 0.f && (SettledEnough() || RagdollTime > MaxRagdollTime)) BeginGetUp();
        else if (RagdollTime > 20.f) Mesh->bEnableUpdateRateOptimizations = true;  // sleep / LOD the doll
    }
    else if (Mode == ERagdollMode::GettingUp)
    {
        GetUpBlend += Dt * (1.f / FMath::Max(0.1f, GetUpBlendTime));
        ApplyGetUpBlend(GetUpBlend);            // 1 → 0: hand the body back to animation
        if (GetUpBlend >= 1.f) ExitRagdollToAnimation();
    }
}

bool UGAActiveRagdollComponent::SettledEnough() const
{
    const USkeletalMeshComponent* Mesh = Cast<ACharacter>(GetOwner())->GetMesh();
    float Avg = 0.f; static const FName Bones[] = { "pelvis","spine_02","head","upperarm_l","upperarm_r","thigh_l","thigh_r" };
    for (const FName& B : Bones) Avg += Mesh->GetPhysicsLinearVelocity(B).Size();
    return (Avg / 7.f) < SettleSpeed;            // 25 cm/s default
}

bool UGAActiveRagdollComponent::IsFaceUp() const
{
    const FVector PelvisUp = Cast<ACharacter>(GetOwner())->GetMesh()->GetSocketTransform(TEXT("pelvis")).GetUnitAxis(EAxis::Z);
    return FVector::DotProduct(PelvisUp, FVector::UpVector) > 0.f;
}

void UGAActiveRagdollComponent::BeginGetUp()
{
    Mode = ERagdollMode::GettingUp; GetUpBlend = 0.f;
    ACharacter* C = Cast<ACharacter>(GetOwner());
    UAnimMontage* M = IsFaceUp() ? GetUpFaceUp : GetUpFaceDown;
    C->GetMesh()->GetAnimInstance()->Montage_Play(M, 1.f,
        EMontagePlayReturnType::MontageLength, 0.f, /*bStopAll*/ true);
}

void UGAActiveRagdollComponent::ApplyGetUpBlend(float Alpha)   // Alpha: 0=simulated → 1=animated
{
    // While the montage plays, pull physics blend weight down under the driving bones,
    // root→leaf order, so the body lifts into the animated pose instead of snapping.
    static const FName Chain[] = { "spine_02","spine_03","clavicle_l","clavicle_r","upperarm_l","upperarm_r",
                                   "thigh_l","thigh_r","calf_l","calf_r","head" };
    for (const FName& B : Chain)
        Cast<ACharacter>(GetOwner())->GetMesh()->SetAllBodiesBelowPhysicsBlendWeight(B, 1.f - Alpha, false);
}

void UGAActiveRagdollComponent::FlinchAt(const FName& BoneName, float Strength, const FVector& Impulse)
{
    // Partial ragdoll: physicalize ONLY the hit limb for ~0.4 s. No canned hit animations.
    USkeletalMeshComponent* Mesh = Cast<ACharacter>(GetOwner())->GetMesh();
    if (Mesh->IsSimulatingPhysics()) return;
    Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
    Mesh->SetAllBodiesBelowSimulatePhysics(BoneName, true, false);
    Mesh->SetAllBodiesBelowPhysicsBlendWeight(BoneName, 1.f, false);
    Mesh->AddImpulseToBone(Impulse * Strength, BoneName, true);
    GetWorld()->GetTimerManager().SetTimer(FlinchTimer, [this, BoneName]{
        if (Mode == ERagdollMode::Animated)
            Cast<ACharacter>(GetOwner())->GetMesh()->SetAllBodiesBelowSimulatePhysics(BoneName, false, false);
    }, 0.4f, false);
}
```

**Joint limits & masses (MetaHuman skeleton, configured in physics asset):**

| Bone | Swing1 | Swing2 | Twist | Mass (kg) |
|---|---|---|---|---|
| pelvis→spine_01 | −20/35 | −25/25 | ±30 | 12 |
| spine chain →spine_03 | −25/45 | −25/25 | ±35 | 8 |
| head/neck | −35/35 | −35/35 | ±60 | 5 |
| clavicle→upperarm | −60/90 | −90/60 | ±45 | 2.5 |
| lowerarm | 0/145 | 0/0 | ±80 | 1.5 |
| hand | −45/45 | −45/45 | ±20 | 0.5 |
| thigh | −45/120 | −30/30 | ±40 | 6 |
| calf | 0/135 | 0/0 | ±10 | 3 |
| foot | −25/45 | −10/10 | ±25 | 1 |
| **Total** | | | | **≈ 75** |

Constraints: X-axis swing limited (no knees bending backwards), `PhysicsType = PhysType_Kinematic` on spine_01 for stability; `Solver Iterations = 8` (project-wide `p.Chaos.Solver.Iterations`); sleep linear 10 cm/s / angular 5 deg/s.

**Ragdoll budget (project setting + component):** max 32 active dolls; registration order LRU — oldest beyond budget gets `bEnableUpdateRateOptimizations` + `SleepThreshold` ×4; beyond 60 m from camera, freeze and swap to static "corpse pose" ISM proxy (same skeleton pose captured via `GetSocketTransforms`).

### 3.3 Vehicle: `AGAWheeledVehiclePawn` (Chaos)

```cpp
AGAWheeledVehiclePawn::AGAWheeledVehiclePawn()
{
    // "Ró" the Pilgrim pickup — see GDD §4.3 for the full class table
    UWheeledVehicleMovementComponent* MV = GetVehicleMovementComponent();
    MV->WheelSetup[0] = MakeWheel(/*radius_cm*/38, /*mass_kg*/24, /*damping*/0.7f, /*freq_Hz*/1.8f,
                                  /*steer?*/true,  /*drive?*/true, /*brake*/ true);
    // (4× — front pair steer+drive AWD optional via DifferentialSetup)
    MV->EngineSetup.MaxRPM = 5200.f;
    MV->EngineSetup.TorqueCurve.EditorCurveData = BuildTorqueCurve(); // {0:150, 1000:220, 3600:320, 5200:210} Nm
    MV->TransmissionSetup.GearChangeTime = 0.35f;
    MV->TransmissionSetup.ForwardGears = MakeGears({{2.8,1.9,1.45,1.05,0.85}});   // ratios
    MV->DifferentialSetup.DifferentialType = EVehicleDifferentialType::RearWheelDrive;
    MV->DriveData.MaxEngineRPM = 5200.f;
    MV->Mass = 1850.f;
    // Per-surface grip is read from the landscape PhysicalMaterial's tags:
    //   SurfaceType tags → GA_Surface.Asphalt(1.05) / Mud(0.50) / Snow(0.32)...
    // applied via custom TireConfig swap in GAVehicleEffectsComponent on surface change.
}
```

`UGAVehicleEffectsComponent` handles: surface detection (4 wheel traces → physical material), wetness multiplier from `GAWeatherManager` (`MPC_Wetness` 0–1 → friction ×0.68), skid NI spawners, deformation triggers (`GeometryCollectionComponent::OnChaosBreakEvent` → zone damage), wheel detachment at zone failure (spawn detached wheel body with impulse), fuel burn (`0.00022 × RPM × load` L/s), and radiator-heat limp mode.

**Chaos Vehicle ini (Config/DefaultEngine.ini):**

```ini
[/Script/Engine.PhysicsSettings]
PhysicsSubstepping=True
MaxSubstepDeltaTime=0.016666
MaxSubsteps=2
bSubsteppingAsync=True
DefaultGravityZ=-980.0
```

### 3.4 World generation (spline roads + PCG foliage)

**`AGARoadSpline`** — editor tool + runtime data:

```cpp
// Builds a road ribbon along USplineComponent: width, bank, lane markings UV,
// guard rails + signs as HISM children, conforming to landscape via projection.
void AGARoadSpline::BuildRoad()
{
    const int32 Pts = Spline->GetNumberOfSplinePoints();
    TArray<FRoadVertex> V; TArray<int32> I;
    for (int32 i = 0; i < Pts - 1; ++i)
    {
        const FVector A = Spline->GetLocationAtSplinePoint(i, ESplineCoordinateSpace::Local);
        const FVector B = Spline->GetLocationAtSplinePoint(i + 1, ESplineCoordinateSpace::Local);
        const float  Bank = ComputeBankFromCurvature(i);            // ≤ 6° banking on curves
        AppendQuad(A, B, Width, Bank, V, I);                        // verts: left/right + edge skirt 40 cm
    }
    CreateMeshSection(0, V, I, Normals, UVs, /*vertexColors*/ {}, Tangents, /*bSRGB*/ false);
    URuntimeVirtualTextureComponent* RVT = ...;   // roads render into the landscape RVT for seamless blending
}
```

Road types & spline properties: **Interstate** (2×3.7 m lanes, median, shoulder 2.5 m, bank 6°), **County** (2×3.5 m), **Dirt track** (5 m, no markings), **City street** (2×3.5 m + 2 m sidewalks built as separate ribbons), **Bridge deck** (asphalt + GC parapet), **Tunnel bore** (asphalt + ceiling). Surface physical material by class → tire grip (GDD §4.3). Editor action `Roads → Build All` regenerates in ~40 s for the 8×5 km world (≈ 210 km of splines).

**PCG foliage graphs** (editor-generated, runtime-static):

| Graph | Rules | Output |
|---|---|---|
| `PCG_Forest` | slope < 30°, altitude 40–520 m, moisture noise (2-octave, 512 m scale) > 0.45, road-distance falloff (`PCG_Difference` vs road splines, 12 m min), density 0.85 in Greenway biome | Trees HISM (8 species, weighted per biome) + dead snags 3% |
| `PCG_Undergrowth` | under forest rules: ferns/shrubs/grass/logs/stumps/moss/rocks | density 14–28 hits/m² (grass clumped) |
| `PCG_CityProps` | street grid cells: parked cars, bins, hydrants, lights, debris clusters, graffiti decal spots | HISM + actors |
| `PCG_FieldScatter` | farmland: crop rows along field polygons, fences, power poles following county roads | HISM |

**Tree damage:** `UGAFoliageDamage` on vehicles runs a sphere trace per wheel (radius 45 cm). On a small-tree HISM hit: remove instance (`RemoveInstance`), spawn `ASMFallingTree` (SM tree + root physics body, mass 900 kg small / 4,500 kg mature) with impulse along vehicle velocity — it becomes a live physics prop others can collide with. Branch shake/leaf shed: Niagara burst + InstancedMesh `CustomPrimitiveData` wobble where impact is near-miss. Set pieces use Chaos **fields** (`RadialFalloffForceField` + `NoiseField`) to drop whole tree rows on trigger.

### 3.5 Day/night + weather: `AGATimeOfDayManager`, `AGAWeatherManager`

```cpp
// GATimeOfDayManager.cpp (AInfo, ticks every frame; all output via Material Parameter Collection)
void AGATimeOfDayManager::Tick(float Dt)
{
    TimeOfDay = FMath::Fmod(TimeOfDay + Dt * (24.f / DayLengthMinutes * 60.f), 24.f);  // DayLengthMinutes=45 (slice) / 180 (campaign)
    const float SunAngle = (TimeOfDay - 6.f) / 12.f * 180.f;                 // 6:00→18:00 = sunrise→sunset arc
    const float Elevation = FMath::Sin(FMath::DegreesToRadians(SunAngle)) * 70.f;
    Sun->SetWorldRotation(FRotator(-Elevation, SunAzimuth, 0.f));            // DirectionalLight, mobility Movable
    Sun->SetIntensity(FMath::Max(0.f, FMath::Sin(FMath::DegreesToRadians(Elevation))) * SunPeakIntensity); // 8 lux @ night, 10.0 (Lumen units) noon
    SkyLight->SetIntensity(FMath::Lerp(0.2f, 1.0f, FMath::Clamp(Elevation / 60.f, 0.f, 1.f)));
    MPC->SetVectorParameterValue("SunDirection", Sun->GetForwardVector());
    MPC->SetScalarParameterValue("SunElevation", Elevation);                 // drives foliage tint, window lights, streetlamps (night → emissive on)
    MPC->SetScalarParameterValue("NightFactor", FMath::Clamp(-Elevation / 15.f, 0.f, 1.f));
}
```

```cpp
// GAWeatherManager.cpp — 7-state machine, crossfades everything through MPC + Niagara
static const TMap<EWeatherState, FWeatherProfile> Profiles = {
  { Clear,    {.Wetness=0, .Fog=0.05, .Cloud=0.15, .Rain=0, .Snow=0, .Wind=0.1 } },
  { Overcast, {.Wetness=0, .Fog=0.15, .Cloud=0.75, .Rain=0, .Snow=0, .Wind=0.3 } },
  { Rain,     {.Wetness=1, .Fog=0.25, .Cloud=0.9,  .Rain=1, .Snow=0, .Wind=0.5 } },
  { Storm,    {.Wetness=1, .Fog=0.4,  .Cloud=1.0,  .Rain=2, .Snow=0, .Wind=0.9 } },
  { Fog,      {.Wetness=0.2,.Fog=0.85, .Cloud=0.5, .Rain=0, .Snow=0, .Wind=0.05} },
  { Snow,     {.Wetness=0.3,.Fog=0.3,  .Cloud=0.8,  .Rain=0, .Snow=1, .Wind=0.4 } },  // The Spine
  { Windstorm,{.Wetness=0.1,.Fog=0.2,  .Cloud=0.7,  .Rain=0, .Snow=0, .Wind=1.0 } },  // Fireline enabler
};
void AGAWeatherManager::TransitionTo(EWeatherState Next, float CrossfadeSeconds /*default 8*/)
{
    // 1) Tween MPC scalars (Wetness drives puddle mask + tire friction ×0.68 when > 0.5)
    // 2) Toggle/fade NI rain (GPU, 250k particles) & snow (2.5m box around camera)
    // 3) ExponentialHeightFog density, VolumetricCloud coverage
    // 4) Broadcast OnWeatherChanged → vehicles (grip), AI (perception modifiers), quests
}
```

Weather director: campaign weights per biome (Greenway: Clear 55/Rain 25/Fog 15/Storm 5; Spine: Snow 40/…) plus **scripted overrides** from Sequencer/quest (Ch. 5 forces Windstorm→Rain at beat 3).

### 3.6 AI: `AGAAIController` + `UGASquadCoordinator`

```cpp
// Perception config (code-built so designers can't mistune it accidentally)
SightConfig->SightRadius = 3000.f; SightConfig->LoseSightRadius = 3600.f;
SightConfig->PeripheralVisionAngleDegrees = 70.f;   // +1500 cm effective if player flashlight cone hits NPC
HearingConfig->HearingRange = 6000.f;               // shaped by noise loudness (GDD §4.2 radii)
```

Squad coordinator (1 `UGASquadCoordinator` per group ≤ 6): assigns roles **Anchor/Flanker/Suppressor** each engagement via weighted round-robin; writes shared blackboard (`SquadKnownPlayer`, `SquadFlankPoint` = LKP ± 120° arc sampled from navmesh reachable points); handles comms barks (voiced lines timed to state changes, heard by the player). **Search** pattern: expanding ring of 4 navmesh points around LKP at 8/16/24 m, dwell 6 s each, then `GiveUp` → back to patrol with `bHyperVigilant` (sight +15%) for 120 s.

**Noise:** `UGANoiseEmitter::ReportNoise(Loc, Loudness)` mapped to world-state: gunshot 60 m, sprint footstep 8 m (material-aware via surface type), thrown bottle 18 m, engine noise (Driving skill reduces 40%).

**City crowds (Mass AI):** MassEntity templates — Pedestrian (avoidance, zone-based schedule spawner, panic state → flee points), Traffic Vehicle (lane-based spline follower obeying lights/stop signs, physics takeover on collision), Wildlife (deer herd flee-from-noise, bird scatter flocks). Mass sim active only within Meridian belt cells; per-cell budget 120 pedestrians, 20 vehicles.

### 3.7 HUD/UI: `UGAHUDWidget` (UMG, C++ base)

Bind-only widgets (no per-frame SetText): compass markers driven by `OnSurveyMarkersChanged`, damage vignette by `OnHealthChanged` (event-driven), injury limb icons by `OnInjuryApplied`, wristwatch by 1 Hz timer. Map screen is a widget bound to a `UTextureRenderTarget2D` the cartography system composes (paper shader + ink splatlines) — *not* a minimap.

---

## 4. WORLD PARTITION & STREAMING CONFIG

```ini
[/Script/Engine.WorldPartitionSettings]
; L_Meridian: cell size 512 m, data layers per chapter
[/Script/Engine.WorldSettings]
bEnableWorldPartition=True
WorldPartitionRuntimeHash=AlwaysLoadedLayer+SpatialStreaming
```

- **Grid:** 8×5 km world, cells **512 m**, loading range **7,680 cm**, block-on-sync-loading off (fast travel only), HLOD1 1,500 m / HLOD2 4,000 m.
- **Data layers:** `DL_Act1..Act3` (set-piece states), `DL_NightCity` (lit windows/neon), `DL_Flooded` (Water zones in Floodline), `DL_MeridianOccupied/MeridianFreed` (Ch. 11+), `DL_WinterSpine` (snow variants).
- **Runtime Virtual Texture:** landscape + roads in one RVT stack (Height/Albedo/Normal/Roughness layers) — kills the terrain-detail seam.
- Landscape: **4 tiles of 2 km²**, each 1009×1009 heightmap @ 2 m/quad, max height 620 m (The Spine), water plane at 22 m (Floodline, adaptive Water plugin zones).

## 5. RENDERING CONFIG (UE 5.4)

```ini
[/Script/Engine.RendererSettings]
r.Nanite.ProjectEnabled=True
r.Nanite.Tessellation=1
r.Lumen.HardwareRayLight=1          ; auto-falls back to SW on unsupported GPUs
r.Shadow.Virtual.Enable=1          ; Virtual Shadow Maps everywhere
r.TSR.History.ScreenPercentage=200
r.SkinCache.CompileShaders=1
r.MotionBlurQuality=4               ; toggleable in settings
```

Post: ACES filmic tonemapper default, bloom 0.35, anamorphic flares via custom lens flare NI on sun/glare, film grain 0.08 (toggle), DOF only cutscenes/photo mode. Color grading: global LUT per biome (Ashfall warm green/gold; Meridian teal/sodium; Spine cyan/ice; Saltflats bleach/sepia).

## 6. AUDIO ARCHITECTURE

- **MetaSounds engine:** 3 layers (intake, combustion, driveline) + surface-noise bus; parameterized by RPM, load, surface, damage.
- **Footsteps:** surface-scan → physical material tag → foley set (12 sets) with wetness variant.
- **Adaptive music:** vertical layering (explore 1, tension 2, combat 3, triumph 4) driven by AI state + chapter; horizontal crossfade per biome. MetaSounds `Music Director` graph, tempo 96 BPM base.
- **Radio:** `GA_RadioSource` component with distance attenuation + static bed; station scripts data-driven (DataTable of daily-cycle entries).

## 7. SAVE SYSTEM

```cpp
UCLASS() class UGASaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    static constexpr int32 CurrentVersion = 3;
    UPROPERTY() int32 Version = CurrentVersion;
    UPROPERTY() FDateTime Timestamp; UPROPERTY() FString ChapterName;
    // Player
    UPROPERTY() FVector PlayerLoc; UPROPERTY() FRotator PlayerRot;
    UPROPERTY() float Health, Stamina; UPROPERTY() TArray<FInjuryState> Injuries;
    UPROPERTY() TMap<FName, int32> Inventory;                 // item → count
    UPROPERTY() TMap<FGameplayTag, int32> SkillRanks;
    // World deltas (only *changes* are stored — the world itself is deterministic from seed)
    UPROPERTY() TSet<FName> DestroyedProps, OpenedCaches, SurveyedLandmarks, ActivatedRelays;
    UPROPERTY() TMap<FName, float> FactionReputation;         // Meridian, Voice, Vale
    UPROPERTY() TMap<FName, FString> ChoiceFlags;             // VAL_Refuge="Voice", AMARA="Ally"...
    UPROPERTY() TMap<FName, FVehicleState> Vehicles;          // loc, damage zones, fuel, upgrades
    UPROPERTY() float TimeOfDay; UPROPERTY() EWeatherState Weather;
    UPROPERTY() TArray<FQuestState> Quests;
};
```

`UGASaveSubsystem` (GameInstance subsystem): `SaveToSlot(FName Slot)` serializes the above, writes via `UGameplayStatics::SaveGameToSlot` (`SaveGames` dir), maintains 3 rotating autosave slots + `Slot_Quick`; `LoadSlot` runs **version migrations** (`switch(Version)` up-migrate 1→2→3, never down). Autosave triggers: beacon entry, mission beat, vehicle repair, chapter transition. Loading screen = diegetic map unfold (no black screen).

## 8. SYSTEMS DATA FLOW

```
            ┌───────────── Save (every beacon) ─────────────┐
            ▼                                               │
 ChoiceFlags ──► QuestDirector ──► WorldState (data layers) │
     ▲                  │                                  │
 Dialogue Wheel      Chapters ──► SetPieceDirector ──► Sequencer + Chaos triggers
                                 │
 WeatherDirector ─► MPC(Niagara/Materials) ─► Vehicles(grip) ─► AI(perception) ─► HUD
 TimeOfDay ───────► sun/moon/MPC ────────────► city life (Mass schedules, lamps)
```

## 9. PROFILING CHECKLIST (per milestone gate)

1. `stat unit` — game/render/GPU budget table (§7 GDD); `stat StopWatch` for streaming hitches.
2. `stat chaos` & `p.Chaos.DebugDraw` — solver time, active bodies (<1,400 awake in slice), ragdoll count vs budget.
3. `stat foliage` — instance counts per cell; grass draw distance sanity at 120 m.
4. Memory: `stat Memory`, streaming pool `r.Streaming.PoolSize 6000` (High) — no thrash while driving.
5. Nanite cluster stats (`stat nanite`), VSM page allocations, Lumen tracing cost at dusk (worst case).
6. Hitch budget: < 8 ms any 1% low while driving 30 m/s through cell borders (test route: Ch. 2 highway).
7. CPU: no BT tick > 0.05 ms; Mass sim ≤ 1.2 ms in city cells; ragdoll solver ≤ 2.5 ms at 32 dolls.

## 10. RISKS & MITIGATIONS

| Risk | Mitigation |
|---|---|
| Active-ragdoll foot sliding / jitter on get-up | Blend chain root→leaf (§3.2), `Solver Iterations 8`, settle gate 25 cm/s, face-up/down montages aligned via root-bone locked montages |
| Ragdoll vs landscape penetration at high speeds | `p.Chaos.ContactOffset` 4 cm on ragdoll profile; CCD on spine_02 & head; clamp velocity 2,500 cm/s in doll |
| Chaos Vehicles + substep determinism drift | Async substep on, fixed 60 Hz, never scale timeslice; re-sim not required (no MP) |
| World Partition cell hitches in forest | HISM per-cell bounds, preload 1 cell ahead, foliage PCG runtime disabled (static scatter), texture streaming pool 6 GB |
| 40 km² stream memory | HLOD2 beyond 4 km, imposter trees 400 m+, texture groups: landscape 512 pool, props 1–2 K, hero 4 K |
| MetaHuman perf at crowds | Crowd NPCs = lightweight SKM (no MetaHuman rig, 8 k tris), only story cast uses full MetaHuman |
| Lumen noise in dense foliage at night | HW ray lighting when supported; SW fallback tuned: Lumen FinalGather quality 1.25 + skylight intensity lerps per TOD |
