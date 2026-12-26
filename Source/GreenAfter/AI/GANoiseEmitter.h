// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Noise reporting for AI hearing — radii from GAImpactLibrary (GDD 4.2).
#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "GANoiseEmitter.generated.h"

UCLASS()
class GREENAFTER_API UGANoiseEmitter : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Report a gameplay noise to AI hearing. Loudness01: 0..1 shaping inside the range.
	 * Use UGAImpactLibrary::NoiseRadius_* constants for MaxRangeCm.
	 */
	UFUNCTION(BlueprintCallable, Category = "GA|AI", meta = (WorldContext = "WorldContextObject"))
	static void ReportNoise(UObject* WorldContextObject, FVector Location, float Loudness01, float MaxRangeCm, FName Tag);
};
