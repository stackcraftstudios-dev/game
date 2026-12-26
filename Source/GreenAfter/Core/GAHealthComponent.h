// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Health + injuries + bleeding (GDD 4.4). No health regen; medkits heal, bandages stop bleed,
// splints clear sprain/fracture. Falls convert to damage via UGAImpactLibrary.
#pragma once

#include "Components/ActorComponent.h"
#include "GATypes.h"
#include "GAHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInjuryAdded, EInjuryType, Type, FName, HitBone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInjuryCleared, EInjuryType, Type);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBleedingChanged, bool, bIsBleeding);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDied, float, DamageAmount, FName, HitBone);

UCLASS(ClassGroup = (GA), meta = (BlueprintSpawnableComponent))
class GREENAFTER_API UGAHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGAHealthComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Core damage entry point. Applies bleed for wounds >= 15 dmg. Returns actual damage. */
	UFUNCTION(BlueprintCallable, Category = "GA|Health")
	float ApplyDamage(float Amount, FName HitBone);

	/** Velocity-based fall damage + sprain/fracture injury (impact library piecewise table). */
	UFUNCTION(BlueprintCallable, Category = "GA|Health")
	float ApplyFallDamage(float FallSpeedCmS);

	UFUNCTION(BlueprintCallable, Category = "GA|Health") void Heal(float Amount);
	UFUNCTION(BlueprintCallable, Category = "GA|Health") void ClearInjury(EInjuryType Type);
	UFUNCTION(BlueprintCallable, Category = "GA|Health") void Revive(float HealthPercent = 0.5f);

	UFUNCTION(BlueprintPure, Category = "GA|Health") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintPure, Category = "GA|Health") float GetMaxHealth() const { return MaxHealth; }
	UFUNCTION(BlueprintPure, Category = "GA|Health") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintPure, Category = "GA|Health") bool IsBleeding() const { return bBleeding; }
	UFUNCTION(BlueprintPure, Category = "GA|Health") bool HasInjury(EInjuryType Type) const;
	UFUNCTION(BlueprintPure, Category = "GA|Health") const TArray<FInjuryState>& GetInjuries() const { return Injuries; }

	/** Save/load restore (Tech Arch 7). */
	void RestoreState(float NewHealth, const TArray<FInjuryState>& NewInjuries);

	UPROPERTY(BlueprintAssignable, Category = "GA|Health") FOnHealthChanged OnHealthChanged;
	UPROPERTY(BlueprintAssignable, Category = "GA|Health") FOnInjuryAdded OnInjuryAdded;
	UPROPERTY(BlueprintAssignable, Category = "GA|Health") FOnInjuryCleared OnInjuryCleared;
	UPROPERTY(BlueprintAssignable, Category = "GA|Health") FOnBleedingChanged OnBleedingChanged;
	UPROPERTY(BlueprintAssignable, Category = "GA|Health") FOnDied OnDied;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "GA|Health") float MaxHealth = 100.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Health") float BleedDamagePerSecond = 2.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Health") float BleedDuration = 20.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Health") float BleedDamageThreshold = 15.f;

	float Health = 100.f;
	bool bDead = false;
	bool bBleeding = false;
	float BleedTimeLeft = 0.f;
	TArray<FInjuryState> Injuries;

	void SetBleeding(bool bNew);
};
