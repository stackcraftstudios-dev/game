// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Sun/moon position, sky intensity, and MPC outputs (SunDirection, SunElevation,
// NightFactor) that drive foliage tint, window lights and streetlamps (Tech Arch 3.5).
#pragma once

#include "GameFramework/Info.h"
#include "GATimeOfDayManager.generated.h"

class UDirectionalLightComponent;
class USkyLightComponent;
class UMaterialParameterCollection;

UCLASS()
class GREENAFTER_API AGATimeOfDayManager : public AInfo
{
	GENERATED_BODY()

public:
	AGATimeOfDayManager();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "GA|Time") void SetTimeOfDay(float Hours);
	UFUNCTION(BlueprintPure, Category = "GA|Time") float GetTimeOfDayHours() const { return TimeOfDay; }
	UFUNCTION(BlueprintPure, Category = "GA|Time") bool IsNight() const { return NightFactor > 0.5f; }

	/** Hours of game time per real-time day cycle. Slice: 45; campaign: 180 (GDD/Tech Arch). */
	UPROPERTY(EditAnywhere, Category = "GA|Time") float DayLengthMinutes = 45.f;
	UPROPERTY(EditAnywhere, Category = "GA|Time") float StartTimeHours = 9.f;
	UPROPERTY(EditAnywhere, Category = "GA|Time") float SunPeakIntensity = 10.f;   // lux
	UPROPERTY(EditAnywhere, Category = "GA|Time") float NightSkyIntensity = 0.2f;
	UPROPERTY(EditAnywhere, Category = "GA|Time") float DaySkyIntensity = 1.0f;

	/** Collection with SunDirection / SunElevation / NightFactor params (MI_Sky + city lights bind to it). */
	UPROPERTY(EditAnywhere, Category = "GA|Time") TObjectPtr<UMaterialParameterCollection> SkyMPC;

protected:
	virtual void BeginPlay() override;
	void ApplyMPC() const;

	UPROPERTY(VisibleAnywhere, Category = "GA|Time") TObjectPtr<UDirectionalLightComponent> SunLight;
	UPROPERTY(VisibleAnywhere, Category = "GA|Time") TObjectPtr<USkyLightComponent> SkyLight;

	float TimeOfDay = 9.f;
	float NightFactor = 0.f;
};
