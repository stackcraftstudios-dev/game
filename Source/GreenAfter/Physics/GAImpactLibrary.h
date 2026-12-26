// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Central physics tuning constants + fall damage model (GDD 4.1, Tech Arch 3.2).
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GATypes.h"
#include "GAImpactLibrary.generated.h"

UCLASS()
class GREENAFTER_API UGAImpactLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Noise radii in cm — one source of truth for AI perception + gameplay (GDD 4.2). */
	static constexpr float NoiseRadius_Gunshot      = 6000.f;
	static constexpr float NoiseRadius_SprintStep   = 800.f;
	static constexpr float NoiseRadius_WalkStep     = 250.f;
	static constexpr float NoiseRadius_ThrownBottle = 1800.f;
	static constexpr float NoiseRadius_EngineIdle   = 900.f;
	static constexpr float NoiseRadius_Explosion    = 9000.f;

	/** Safe fall speed (cm/s) below which no damage applies (~4 m drop). */
	static constexpr float FallSpeed_NoDamage = 885.f;
	static constexpr float FallSpeed_Sprain   = 1085.f;   // ~6 m
	static constexpr float FallSpeed_Fracture = 1400.f;   // ~10 m

	/**
	 * Velocity-based fall damage, calibrated to the GDD table:
	 *  <=4 m: 0 | 4-6 m: 12 + Sprain | 6-10 m: 25 + Fracture | >10 m: ramps to 120 + Fracture.
	 */
	UFUNCTION(BlueprintPure, Category = "GA|Physics")
	static float FallDamageFromSpeed(float SpeedCmS);

	/** Injury picked from fall speed (piecewise per GDD). Sprains: 4-6 m, fractures above. */
	UFUNCTION(BlueprintPure, Category = "GA|Physics")
	static EInjuryType InjuryFromFallSpeed(float SpeedCmS);

	/** Ragdoll velocity clamp (stability — no exploding limbs, Tech Arch 10). */
	static constexpr float RagdollMaxVelocity = 2500.f;
};
