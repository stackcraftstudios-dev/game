// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Juno / player + NPC base character: movement (GDD 4.1), stamina, traversal resolver
// (vault/climb/jump), interaction, flashlight, survey hold, damage -> ragdoll routing.
#pragma once

#include "GameFramework/Character.h"
#include "GATypes.h"
#include "GACharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USpotLightComponent;
class UGAActiveRagdollComponent;
class UGAHealthComponent;
class UGASurveyComponent;
class UInputAction;
class UInputMappingContext;
class AGAPlayerController;
struct FInputActionValue;

UENUM(BlueprintType)
enum class ETraversalKind : uint8
{
	Jump,
	Vault,
	Climb
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStaminaChanged, float, NewStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTraversalStarted, ETraversalKind, Kind);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractPromptChanged, FText, Prompt, bool, bShow);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFlashlightToggled);

UCLASS()
class GREENAFTER_API AGACharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AGACharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, Category = "GA|Movement") void SetSprinting(bool bNewSprinting);
	UFUNCTION(BlueprintCallable, Category = "GA|Movement") void RequestTraversal();
	UFUNCTION(BlueprintCallable, Category = "GA|Interaction") void TryInteract();
	UFUNCTION(BlueprintCallable, Category = "GA|Interaction") void ToggleFlashlight();

	UFUNCTION(BlueprintPure, Category = "GA|Movement") float GetStamina() const { return Stamina; }
	UFUNCTION(BlueprintPure, Category = "GA|Movement") bool IsSprinting() const { return bSprinting; }
	UFUNCTION(BlueprintPure, Category = "GA|Health") UGAHealthComponent* GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "GA|Physics") UGAActiveRagdollComponent* GetRagdoll() const { return ActiveRagdoll; }
	UFUNCTION(BlueprintPure, Category = "GA|Survey") UGASurveyComponent* GetSurvey() const { return Survey; }
	UFUNCTION(BlueprintPure, Category = "GA|Interaction") bool IsFlashlightOn() const { return bFlashlightOn; }

	/** Save/load restore (Tech Arch 7). */
	void ApplySaveState(float NewHealth, float NewStamina, const TArray<FInjuryState>& NewInjuries);

	UPROPERTY(BlueprintAssignable, Category = "GA|Movement") FOnStaminaChanged OnStaminaChanged;
	UPROPERTY(BlueprintAssignable, Category = "GA|Movement") FOnTraversalStarted OnTraversalStarted;
	UPROPERTY(BlueprintAssignable, Category = "GA|Interaction") FOnInteractPromptChanged OnInteractPromptChanged;
	UPROPERTY(BlueprintAssignable, Category = "GA|Interaction") FOnFlashlightToggled OnFlashlightToggled;

protected:
	virtual void BeginPlay() override;
	virtual void HandleDeath(const FVector& Impulse, FName HitBone, float DamageAmount);
	void OnFallDamage(float ImpactSpeedCmS);
	void UpdateInteractable();

	// --- Components -------------------------------------------------------
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GA|Camera") TObjectPtr<USpringArmComponent> CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GA|Camera") TObjectPtr<UCameraComponent> FollowCamera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GA|Camera") TObjectPtr<USpotLightComponent> Flashlight;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GA|Health") TObjectPtr<UGAHealthComponent> Health;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GA|Physics") TObjectPtr<UGAActiveRagdollComponent> ActiveRagdoll;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GA|Survey") TObjectPtr<UGASurveyComponent> Survey;

	// --- Movement tuning (GDD 4.1) ----------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float MaxStamina = 100.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float SprintCostPerSecond = 12.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float StaminaRegenPerSecond = 18.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float StaminaRegenDelay = 1.2f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float WalkSpeed = 175.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float RunSpeed = 300.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Movement") float SprintSpeed = 520.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Traversal") float VaultMaxHeight = 140.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Traversal") float ClimbMaxHeight = 260.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Traversal") float VaultZVelocity = 560.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Traversal") float ClimbZVelocity = 780.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Traversal") float TraversalReach = 120.f;

	// --- Camera tuning (GDD 3) ---------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "GA|Camera") float BoomLengthExplore = 360.f; // 3.6 m
	UPROPERTY(EditDefaultsOnly, Category = "GA|Camera") float BoomLengthDefault = 220.f; // 2.2 m
	UPROPERTY(EditDefaultsOnly, Category = "GA|Camera") float BaseFOV = 70.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Camera") float SprintFOV = 78.f;

	// --- Interaction --------------------------------------------------------
	UPROPERTY(EditDefaultsOnly, Category = "GA|Interaction") float InteractRadius = 250.f;
	TWeakObjectPtr<AActor> CurrentInteractable;
	float InteractScanTimer = 0.f;
	float FootstepNoiseTimer = 0.f;

	// --- State ----------------------------------------------------------------
	float Stamina = 100.f;
	float TimeSinceStaminaUse = 99.f;
	bool bSprinting = false;
	bool bFlashlightOn = false;

	// --- Input assets (assign on BP_GACharacter — see docs/06 assembly guide) ---
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputMappingContext> DefaultMappingContext;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Move;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Look;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Sprint;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Traversal;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Crouch;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Interact;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Survey;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Flashlight;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Input") TObjectPtr<UInputAction> IA_Map;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnSprintStart(); void OnSprintStop();
	void OnCrouch(); void OnInteractPressed();
	void OnSurveyStart(); void OnSurveyStop();
	void OnFlashlightPressed(); void OnMapPressed();
};
