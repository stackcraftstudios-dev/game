// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Physics/GAActiveRagdollComponent.h"
#include "GreenAfter.h"
#include "Physics/GAImpactLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "PhysicalAnimationComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

UGAActiveRagdollComponent::UGAActiveRagdollComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Tick after physics so we read settled body velocities (no one-frame lag jitter).
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	PhysAnim = CreateDefaultSubobject<UPhysicalAnimationComponent>(TEXT("PhysAnim"));
}

void UGAActiveRagdollComponent::BeginPlay()
{
	Super::BeginPlay();
	OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (PhysAnim && OwnerCharacter.IsValid())
	{
		PhysAnim->SetSkeletalMeshComponent(OwnerCharacter->GetMesh());
	}
}

void UGAActiveRagdollComponent::EnterRagdoll(ERagdollCause Cause, FVector Impulse, FName ImpulseBone)
{
	ACharacter* C = OwnerCharacter.Get();
	if (!C || Mode != ERagdollMode::Animated)
	{
		return;
	}
	USkeletalMeshComponent* Mesh = C->GetMesh();
	if (!Mesh || !Mesh->GetPhysicsAsset())
	{
		UE_LOG(LogGreenAfter, Warning, TEXT("Ragdoll requested but %s has no physics asset"), *GetNameSafe(C));
		return;
	}

	Mode = ERagdollMode::Ragdolled;
	LastCause = Cause;
	RagdollTime = 0.f;
	bImpactScored = false;
	WorstFallSpeed = 0.f;

	Mesh->SetCollisionProfileName(TEXT("Ragdoll"));

	// Drive the simulated pose with animation at a ramped strength so the transition
	// reads as "stumble -> collapse", never "pop into doll".
	FPhysicalAnimationProfile Settings;
	Settings.bIsLocalSimulation = true;
	Settings.bIsVelocityBased = true;
	Settings.ProfileStrength = 0.01f;
	PhysAnim->ApplyPhysicalAnimationSettingsBelow(TEXT("spine_02"), Settings, /*bIncludeSelf*/ false);

	Mesh->SetSimulatePhysics(true);
	if (FBodyInstance* SpineBody = Mesh->GetBodyInstance(TEXT("spine_02")))
	{
		SpineBody->bEnableCCD = true;    // no tunneling through terrain at speed
		SpineBody->SetMaxPhysicsVelocity(UGAImpactLibrary::RagdollMaxVelocity);
	}
	Mesh->AddImpulseToBone(Impulse, ImpulseBone, /*bVelChange*/ true);

	// Ramp physical-animation strength next tick so the first sim frame is soft.
	TWeakObjectPtr<UPhysicalAnimationComponent> WeakPhysAnim(PhysAnim);
	GetWorld()->GetTimerManager().SetTimerForNextTick([WeakPhysAnim]()
	{
		if (WeakPhysAnim.IsValid())
		{
			FPhysicalAnimationProfile Full;
			Full.bIsLocalSimulation = true;
			Full.bIsVelocityBased = true;
			Full.ProfileStrength = 1.f;
			WeakPhysAnim->ApplyPhysicalAnimationSettingsBelow(TEXT("spine_02"), Full, false);
		}
	});

	C->GetCharacterMovement()->DisableMovement();          // capsule stops driving motion
	C->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	OnRagdollStateChanged.Broadcast(Mode, Cause);
}

void UGAActiveRagdollComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* C = OwnerCharacter.Get();
	if (!C || Mode == ERagdollMode::Animated) { return; }
	USkeletalMeshComponent* Mesh = C->GetMesh();

	if (Mode == ERagdollMode::Ragdolled)
	{
		RagdollTime += DeltaTime;

		// 1. Camera & capsule follow the pelvis so the player keeps spatial control.
		const FTransform PelvisXf = Mesh->GetSocketTransform(TEXT("pelvis"));
		const FVector NewLoc = PelvisXf.GetLocation()
			- FVector(0.f, 0.f, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f);
		C->SetActorLocation(NewLoc, /*bSweep*/ false, nullptr, ETeleportType::TeleportPhysics);

		// 2. Track worst downward velocity; score fall damage once, on ground contact.
		const FVector SpineVel = Mesh->GetPhysicsLinearVelocity(TEXT("spine_02"));
		WorstFallSpeed = FMath::Min(WorstFallSpeed, SpineVel.Z);
		if (!bImpactScored && SpineVel.Z > -80.f && WorstFallSpeed < -300.f)
		{
			ScoreFallImpact();  // body was falling fast and has now settled against ground
		}

		// 3. Alive ragdolls get up once settled; dead ones sleep in place (budget).
		if (bCanGetUp && (SettledEnough() || RagdollTime > MaxRagdollTime))
		{
			BeginGetUp();
		}
		else if (!bCanGetUp && RagdollTime > 20.f)
		{
			Mesh->bEnableUpdateRateOptimizations = true;    // sleep / LOD the doll (Tech Arch 3.2)
		}
	}
	else if (Mode == ERagdollMode::GettingUp)
	{
		GetUpBlend += DeltaTime / FMath::Max(0.1f, GetUpBlendTime);
		if (GetUpBlend >= 1.f)
		{
			ExitRagdollToAnimation();
		}
	}
}

void UGAActiveRagdollComponent::ScoreFallImpact()
{
	bImpactScored = true;
	const float Speed = -WorstFallSpeed;
	OnRagdollImpacted.Broadcast(Speed, OwnerCharacter->GetActorLocation());
	if (LastCause == ERagdollCause::Fall)
	{
		OnFallDamageRequested.Broadcast(Speed);   // UGAHealthComponent converts to damage + injury
	}
}

bool UGAActiveRagdollComponent::SettledEnough() const
{
	const ACharacter* C = OwnerCharacter.Get();
	if (!C) { return true; }
	const USkeletalMeshComponent* Mesh = C->GetMesh();
	static const FName TrackedBones[] = { TEXT("pelvis"), TEXT("spine_02"), TEXT("head"),
		TEXT("upperarm_l"), TEXT("upperarm_r"), TEXT("thigh_l"), TEXT("thigh_r") };
	float Avg = 0.f;
	for (const FName& Bone : TrackedBones)
	{
		Avg += Mesh->GetPhysicsLinearVelocity(Bone).Size();
	}
	return (Avg / 7.f) < SettleSpeed;
}

bool UGAActiveRagdollComponent::IsFaceUp() const
{
	const ACharacter* C = OwnerCharacter.Get();
	if (!C) { return true; }
	const FVector PelvisUp = C->GetMesh()->GetSocketTransform(TEXT("pelvis")).GetUnitAxis(EAxis::Z);
	return FVector::DotProduct(PelvisUp, FVector::UpVector) > 0.f;
}

void UGAActiveRagdollComponent::BeginGetUp()
{
	ACharacter* C = OwnerCharacter.Get();
	if (!C) { return; }
	Mode = ERagdollMode::GettingUp;
	GetUpBlend = 0.f;
	USkeletalMeshComponent* Mesh = C->GetMesh();

	// Re-seat the doll under the capsule before handing over to the montage.
	const FVector CapsuleBase = C->GetActorLocation()
		- FVector(0.f, 0.f, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const FRotator Facing(0.f, C->GetActorRotation().Yaw, 0.f);
	Mesh->SetWorldLocationAndRotation(CapsuleBase, Facing, false, nullptr, ETeleportType::TeleportPhysics);

	UAnimMontage* Montage = IsFaceUp() ? GetUpFaceUp : GetUpFaceDown;
	if (UAnimInstance* Anim = Mesh->GetAnimInstance())
	{
		if (Montage)
		{
			Anim->Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, 0.f, /*bStopAll*/ true);
		}
	}
	OnRagdollStateChanged.Broadcast(Mode, LastCause);
}

void UGAActiveRagdollComponent::ExitRagdollToAnimation()
{
	ACharacter* C = OwnerCharacter.Get();
	if (!C) { return; }
	USkeletalMeshComponent* Mesh = C->GetMesh();

	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionProfileName(TEXT("CharacterMesh"));
	Mesh->SetWorldLocationAndRotation(
		C->GetActorLocation() - FVector(0.f, 0.f, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),
		FRotator(0.f, C->GetActorRotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	Mesh->bEnableUpdateRateOptimizations = false;

	C->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	Mode = ERagdollMode::Animated;
	GetUpBlend = 0.f;
	OnRagdollStateChanged.Broadcast(Mode, LastCause);
}

void UGAActiveRagdollComponent::FlinchAt(FName BoneName, float Strength, FVector Impulse)
{
	ACharacter* C = OwnerCharacter.Get();
	if (!C || Mode != ERagdollMode::Animated) { return; }
	USkeletalMeshComponent* Mesh = C->GetMesh();
	if (!Mesh || Mesh->IsSimulatingPhysics()) { return; }

	Mesh->SetCollisionProfileName(TEXT("Ragdoll"));
	Mesh->SetAllBodiesBelowSimulatePhysics(BoneName, true, /*bIncludeSelf*/ false);
	Mesh->SetAllBodiesBelowPhysicsBlendWeight(BoneName, 1.f, false);
	Mesh->AddImpulseToBone(Impulse * Strength, BoneName, true);

	TWeakObjectPtr<USkeletalMeshComponent> WeakMesh(Mesh);
	const FName HitBone = BoneName;
	GetWorld()->GetTimerManager().SetTimer(FlinchTimer, [WeakMesh, HitBone]()
	{
		if (WeakMesh.IsValid())
		{
			WeakMesh->SetAllBodiesBelowSimulatePhysics(HitBone, false, false);
			WeakMesh->SetAllBodiesBelowPhysicsBlendWeight(HitBone, 0.f, false);
			WeakMesh->SetCollisionProfileName(TEXT("CharacterMesh"));
		}
	}, FlinchDuration, /*bLooping*/ false);
}
