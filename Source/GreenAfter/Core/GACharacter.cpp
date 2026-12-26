// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Core/GACharacter.h"
#include "GreenAfter.h"
#include "Core/GAPlayerController.h"
#include "Core/GAHealthComponent.h"
#include "Core/GAInteractable.h"
#include "Core/GASurveyComponent.h"
#include "Physics/GAActiveRagdollComponent.h"
#include "Physics/GAImpactLibrary.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/SpotLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/EngineTypes.h"
#include "AI/GANoiseEmitter.h"

AGACharacter::AGACharacter()
{
	// Movement tuning (GDD 4.1) — run defaults; walk/sprint via code below.
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 160.f;
	GetCharacterMovement()->JumpZVelocity = 520.f;          // ~70 cm apex
	GetCharacterMovement()->AirControl = 0.4f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1400.f;
	GetCharacterMovement()->bUseFlatBaseForFloorChecks = true;
	GetCharacterMovement()->GravityScale = 1.f;

	// Third-person shoulder camera (GDD 3).
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = BoomLengthDefault;
	CameraBoom->SocketOffset = FVector(0.f, 40.f, 20.f);    // +40 cm shoulder offset
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->FieldOfView = BaseFOV;

	// Diegetic handheld flashlight (F / D-pad-up).
	Flashlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(RootComponent);
	Flashlight->SetRelativeLocation(FVector(20.f, 30.f, 40.f));
	Flashlight->SetIntensity(800.f);            // candela
	Flashlight->SetOuterConeAngle(30.f);
	Flashlight->SetInnerConeAngle(12.f);
	Flashlight->bAffectsWorld = true;
	Flashlight->SetVisibility(false);
	Flashlight->SetCastShadows(true);

	Health = CreateDefaultSubobject<UGAHealthComponent>(TEXT("Health"));
	ActiveRagdoll = CreateDefaultSubobject<UGAActiveRagdollComponent>(TEXT("ActiveRagdoll"));
	Survey = CreateDefaultSubobject<UGASurveyComponent>(TEXT("Survey"));

	PrimaryActorTick.bCanEverTick = true;
}

void AGACharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
	Stamina = MaxStamina;

	// Fall damage: ragdoll velocity -> health + injuries.
	ActiveRagdoll->OnFallDamageRequested.AddDynamic(this, &AGACharacter::OnFallDamage);

	// Attach the flashlight to a hand socket once the mesh exists (BP-assigned).
	if (GetMesh())
	{
		if (GetMesh()->DoesSocketExist(TEXT("hand_r")))
		{
			Flashlight->AttachToComponent(GetMesh(),
				FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
		}
	}
}

void AGACharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Only the human player gets the mapping context.
	if (APlayerController* PC = Cast<APlayerController>(NewController))
	{
		if (DefaultMappingContext)
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
			{
				Subsystem->AddMappingContext(DefaultMappingContext, /*Priority*/ 0);
			}
		}
	}
}

void AGACharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (IA_Move)       { Input->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AGACharacter::OnMove); }
		if (IA_Look)       { Input->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AGACharacter::OnLook); }
		if (IA_Sprint)
		{
			Input->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AGACharacter::OnSprintStart);
			Input->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AGACharacter::OnSprintStop);
		}
		if (IA_Traversal)  { Input->BindAction(IA_Traversal, ETriggerEvent::Started, this, &AGACharacter::RequestTraversal); }
		if (IA_Crouch)     { Input->BindAction(IA_Crouch, ETriggerEvent::Started, this, &AGACharacter::OnCrouch); }
		if (IA_Interact)   { Input->BindAction(IA_Interact, ETriggerEvent::Started, this, &AGACharacter::OnInteractPressed); }
		if (IA_Survey)
		{
			Input->BindAction(IA_Survey, ETriggerEvent::Started, this, &AGACharacter::OnSurveyStart);
			Input->BindAction(IA_Survey, ETriggerEvent::Completed, this, &AGACharacter::OnSurveyStop);
		}
		if (IA_Flashlight) { Input->BindAction(IA_Flashlight, ETriggerEvent::Started, this, &AGACharacter::OnFlashlightPressed); }
		if (IA_Map)        { Input->BindAction(IA_Map, ETriggerEvent::Started, this, &AGACharacter::OnMapPressed); }
	}
}

void AGACharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ---- Stamina ------------------------------------------------------------
	const float PlanarSpeed = GetVelocity().Size2D();
	if (bSprinting && PlanarSpeed > 50.f)
	{
		Stamina = FMath::Max(0.f, Stamina - SprintCostPerSecond * DeltaTime);
		TimeSinceStaminaUse = 0.f;
		if (Stamina <= 0.f)
		{
			SetSprinting(false);
		}
	}
	else
	{
		TimeSinceStaminaUse += DeltaTime;
		if (TimeSinceStaminaUse >= StaminaRegenDelay)
		{
			Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegenPerSecond * DeltaTime);
		}
	}
	OnStaminaChanged.Broadcast(Stamina);

	// ---- Camera feel: boom length + FOV lerp while sprinting (GDD 3) --------
	const bool bWantsFarCamera = bSprinting && PlanarSpeed > 50.f;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength,
		bWantsFarCamera ? BoomLengthExplore : BoomLengthDefault, DeltaTime, 3.f);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView,
		bWantsFarCamera ? SprintFOV : BaseFOV, DeltaTime, 4.f)); // ~1.5 s ease

	// ---- Sprint footstep noise (material-aware radii, GDD 4.2) --------------
	if (bSprinting && PlanarSpeed > 50.f)
	{
		FootstepNoiseTimer += DeltaTime;
		if (FootstepNoiseTimer >= 0.5f)
		{
			FootstepNoiseTimer = 0.f;
			UGANoiseEmitter::ReportNoise(this, GetActorLocation(), 0.1f,
				UGAImpactLibrary::NoiseRadius_SprintStep, TEXT("Footstep"));
		}
	}

	// ---- Interaction scan (throttled) ----------------------------------------
	InteractScanTimer += DeltaTime;
	if (InteractScanTimer >= 0.15f)
	{
		InteractScanTimer = 0.f;
		UpdateInteractable();
	}
}

// ---------------------------------------------------------------------------
// Movement / traversal
// ---------------------------------------------------------------------------

void AGACharacter::SetSprinting(bool bNewSprinting)
{
	// Sprint disabled under 10 stamina (GDD 4.1).
	bSprinting = bNewSprinting && Stamina > 10.f && !GetCharacterMovement()->IsFalling();
	GetCharacterMovement()->MaxWalkSpeed = bSprinting ? SprintSpeed : RunSpeed;
}

void AGACharacter::RequestTraversal()
{
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Loc = GetActorLocation();
	FVector Fwd = GetLastMovementInputVector().GetSafeNormal2D();
	if (Fwd.IsNearlyZero()) { Fwd = GetActorForwardVector().GetSafeNormal2D(); }

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GATraversal), /*bTraceComplex*/ false);
	Params.AddIgnoredActor(this);

	// Block test at chest height: is there an obstacle in front?
	FHitResult FwdHit;
	const FVector Start = Loc + FVector(0.f, 0.f, 90.f);
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(FwdHit, Start, Start + Fwd * TraversalReach, ECC_Visibility, Params);

	if (!bBlocked || FwdHit.bStartPenetrating)
	{
		Jump();
		OnTraversalStarted.Broadcast(ETraversalKind::Jump);
		return;
	}

	const float ObstacleHeight = FwdHit.ImpactPoint.Z - (Loc.Z - HalfHeight);
	if (ObstacleHeight <= VaultMaxHeight)
	{
		// Vault: speed preserved, clears up to ~140 cm.
		const FVector VaultVel = Fwd * FMath::Max(GetVelocity().Size2D(), 300.f) + FVector(0.f, 0.f, VaultZVelocity);
		LaunchCharacter(VaultVel, /*bXYOverride*/ true, /*bZOverride*/ true);
		OnTraversalStarted.Broadcast(ETraversalKind::Vault);
	}
	else if (ObstacleHeight <= ClimbMaxHeight)
	{
		// Climb ledge up to 260 cm (2.1 s animated move — montage hook via OnTraversalStarted).
		const FVector ClimbVel = Fwd * 220.f + FVector(0.f, 0.f, ClimbZVelocity);
		LaunchCharacter(ClimbVel, true, true);
		OnTraversalStarted.Broadcast(ETraversalKind::Climb);
	}
	else
	{
		// Too high: route must be found (design intent — no auto-climb walls).
		Jump();
		OnTraversalStarted.Broadcast(ETraversalKind::Jump);
	}
}

// ---------------------------------------------------------------------------
// Interaction
// ---------------------------------------------------------------------------

void AGACharacter::UpdateInteractable()
{
	TArray<AActor*> Overlapped;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));

	TArray<AActor*> Ignore;
	Ignore.Add(this);

	UKismetSystemLibrary::SphereOverlapActors(GetWorld(), GetActorLocation(), InteractRadius,
		ObjectTypes, AActor::StaticClass(), Ignore, Overlapped);

	AActor* Best = nullptr;
	float BestDist = BIG_NUMBER;
	for (AActor* Candidate : Overlapped)
	{
		if (Candidate && Candidate->Implements<UGAInteractable>())
		{
			const float Dist = FVector::DistSquared(Candidate->GetActorLocation(), GetActorLocation());
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Best = Candidate;
			}
		}
	}

	if (Best != CurrentInteractable.Get())
	{
		CurrentInteractable = Best;
		const bool bShow = Best != nullptr;
		const FText Prompt = bShow
			? FText::FromString(IGAInteractable::Execute_GetInteractPrompt(Best))
			: FText::GetEmpty();
		OnInteractPromptChanged.Broadcast(Prompt, bShow);
	}
}

void AGACharacter::TryInteract()
{
	AActor* Target = CurrentInteractable.Get();
	if (Target && Target->Implements<UGAInteractable>())
	{
		if (IGAInteractable::Execute_CanInteract(Target, this))
		{
			IGAInteractable::Execute_Interact(Target, this);
		}
	}
}

void AGACharacter::ToggleFlashlight()
{
	bFlashlightOn = !bFlashlightOn;
	Flashlight->SetVisibility(bFlashlightOn);
	OnFlashlightToggled.Broadcast();
}

// ---------------------------------------------------------------------------
// Damage -> ragdoll routing (P1: physics is the reaction system)
// ---------------------------------------------------------------------------

float AGACharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Actual <= 0.f) { return 0.f; }

	FVector Impulse = FVector::ZeroVector;
	FName HitBone = NAME_None;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointDamage = static_cast<const FPointDamageEvent&>(DamageEvent);
		Impulse = PointDamage.ShotDirection.GetSafeNormal() * FMath::Max(Actual, 10.f) * 30.f;
		HitBone = PointDamage.HitInfo.BoneName;
	}

	Health->ApplyDamage(Actual, HitBone);

	if (Health->IsDead())
	{
		HandleDeath(Impulse, HitBone, Actual);
	}
	else if (Actual >= 35.f)
	{
		// Heavy hits are full ragdolls; light hits are partial flinches.
		ActiveRagdoll->EnterRagdoll(ERagdollCause::Impact, Impulse, HitBone);
	}
	else
	{
		ActiveRagdoll->FlinchAt(HitBone.IsValid() ? HitBone : TEXT("spine_02"), 1.f, Impulse);
	}
	return Actual;
}

void AGACharacter::HandleDeath(const FVector& Impulse, FName HitBone, float DamageAmount)
{
	ActiveRagdoll->SetCanGetUp(false);
	ActiveRagdoll->EnterRagdoll(ERagdollCause::Death, Impulse.Size2D() > 1.f ? Impulse * 1.5f : FVector(0.f, 0.f, 250.f),
		HitBone.IsValid() ? HitBone : TEXT("pelvis"));
}

void AGACharacter::OnFallDamage(float ImpactSpeedCmS)
{
	Health->ApplyFallDamage(ImpactSpeedCmS);
}

// ---------------------------------------------------------------------------
// Save state
// ---------------------------------------------------------------------------

void AGACharacter::ApplySaveState(float NewHealth, float NewStamina, const TArray<FInjuryState>& NewInjuries)
{
	if (Health) { Health->RestoreState(NewHealth, NewInjuries); }
	Stamina = FMath::Clamp(NewStamina, 0.f, MaxStamina);
}

// ---------------------------------------------------------------------------
// Input handlers
// ---------------------------------------------------------------------------

void AGACharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Axis.IsNearlyZero()) { return; }
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void AGACharacter::OnLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(-Axis.Y);   // mouse up = look up (pad inverted in IMC)
}

void AGACharacter::OnSprintStart() { SetSprinting(true); }
void AGACharacter::OnSprintStop()  { SetSprinting(false); }
void AGACharacter::OnCrouch()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bWantsToCrouch = !Movement->bWantsToCrouch;
}
void AGACharacter::OnInteractPressed()  { TryInteract(); }
void AGACharacter::OnSurveyStart()      { if (Survey) { Survey->SetSurveying(true); } }
void AGACharacter::OnSurveyStop()       { if (Survey) { Survey->SetSurveying(false); } }
void AGACharacter::OnFlashlightPressed() { ToggleFlashlight(); }
void AGACharacter::OnMapPressed()
{
	if (AGAPlayerController* PC = Cast<AGAPlayerController>(GetController()))
	{
		PC->RaiseMap();
	}
}
