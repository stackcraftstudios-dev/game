// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Enemy soldier: death -> full ragdoll (no get-up), squad notification, heavy hits
// break armor plates off as physics props (GDD 4.2).
#pragma once

#include "Core/GACharacter.h"
#include "GAEnemyCharacter.generated.h"

UCLASS()
class GREENAFTER_API AGAEnemyCharacter : public AGACharacter
{
	GENERATED_BODY()

public:
	AGAEnemyCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void HandleDeath(const FVector& Impulse, FName HitBone, float DamageAmount) override;

	/** Health: Scout 60 / Trooper 100 / Heavy 220 (GDD 4.2). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Enemy") float EnemyMaxHealth = 100.f;

	/** Knock armor plates off as physics props at low health (Heavies). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Enemy") bool bHasBreakableArmor = false;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Enemy") float ArmorBreakHealthThreshold = 0.5f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Enemy") TObjectPtr<UStaticMesh> ArmorPlateMesh;
	bool bArmorBroken = false;
};
