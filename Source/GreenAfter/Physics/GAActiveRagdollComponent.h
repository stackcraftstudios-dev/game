// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Active ragdoll: full-body sim with physical-animation blending, seamless get-up
// (face-up / face-down), partial hit reactions, velocity-based fall damage.
// See docs/03_Technical_Architecture.md 3.2 and the physics-asset joint limit table.
#pragma once

#include "Components/ActorComponent.h"
#include "GAActiveRagdollComponent.generated.h"

class UPhysicalAnimationComponent;
class USkeletalMeshComponent;
class UAnimMontage;
class ACharacter;

UENUM(BlueprintType)
enum class ERagdollMode : uint8
{
	Animated,
	Ragdolled,
	GettingUp
};

UENUM(BlueprintType)
enum class ERagdollCause : uint8
{
	Fall,
	Impact,
	Explosion,
	Vehicle,
	Melee,
	Scripted,
	Death
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRagdollStateChanged, ERagdollMode, NewMode, ERagdollCause, Cause);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRagdollImpacted, float, ImpactSpeedCmS, FVector, ImpactPoint);
/** Fired once per doll session when a fast fall has settled — health layer converts to damage+injury. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFallDamageRequested, float, ImpactSpeedCmS);

UCLASS(ClassGroup = (GAPhysics), meta = (BlueprintSpawnableComponent))
class GREENAFTER_API UGAActiveRagdollComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGAActiveRagdollComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Physicalize the full body. Impulse applied to ImpulseBone (velocity-change semantics). */
	UFUNCTION(BlueprintCallable, Category = "GA|Ragdoll")
	void EnterRagdoll(ERagdollCause Cause, FVector Impulse, FName ImpulseBone);

	/** Hand the body back to animation (usually after the get-up montage). */
	UFUNCTION(BlueprintCallable, Category = "GA|Ragdoll")
	void ExitRagdollToAnimation();

	/** Partial ragdoll: physicalize ONLY the hit limb for ~0.4 s (no canned hit animations). */
	UFUNCTION(BlueprintCallable, Category = "GA|Ragdoll")
	void FlinchAt(FName BoneName, float Strength, FVector Impulse);

	/** Death gate: set false to keep a corpse ragdolled (never get up). */
	UFUNCTION(BlueprintCallable, Category = "GA|Ragdoll")
	void SetCanGetUp(bool bNewCanGetUp) { bCanGetUp = bNewCanGetUp; }

	UFUNCTION(BlueprintPure, Category = "GA|Ragdoll") bool IsRagdolled() const { return Mode == ERagdollMode::Ragdolled; }
	UFUNCTION(BlueprintPure, Category = "GA|Ragdoll") ERagdollMode GetMode() const { return Mode; }

	UPROPERTY(BlueprintAssignable, Category = "GA|Ragdoll") FOnRagdollStateChanged OnRagdollStateChanged;
	UPROPERTY(BlueprintAssignable, Category = "GA|Ragdoll") FOnRagdollImpacted OnRagdollImpacted;
	UPROPERTY(BlueprintAssignable, Category = "GA|Ragdoll") FOnFallDamageRequested OnFallDamageRequested;

protected:
	virtual void BeginPlay() override;

	bool SettledEnough() const;
	bool IsFaceUp() const;
	void BeginGetUp();
	void ScoreFallImpact();

	UPROPERTY() TObjectPtr<UPhysicalAnimationComponent> PhysAnim;

	ERagdollMode Mode = ERagdollMode::Animated;
	ERagdollCause LastCause = ERagdollCause::Impact;
	float RagdollTime = 0.f;
	float GetUpBlend = 0.f;
	bool bImpactScored = false;
	bool bCanGetUp = true;
	float WorstFallSpeed = 0.f;      // most negative vertical speed this doll session (cm/s)
	FTimerHandle FlinchTimer;

	/** Physics->animation strength ramp on entry ("stumble -> collapse", never pop-into-doll). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") float BlendInTime = 0.35f;
	/** Avg body speed (cm/s) under which an alive doll starts its get-up. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") float SettleSpeed = 25.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") float GetUpBlendTime = 0.6f;
	/** Force get-up (or sleep for the dead) after this many seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") float MaxRagdollTime = 12.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") TObjectPtr<UAnimMontage> GetUpFaceUp;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") TObjectPtr<UAnimMontage> GetUpFaceDown;
	/** Partial flinch duration in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Ragdoll") float FlinchDuration = 0.4f;

	TWeakObjectPtr<ACharacter> OwnerCharacter;
};
