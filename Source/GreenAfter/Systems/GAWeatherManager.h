// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// 7-state weather machine crossfading MPC scalars, fog, volumetric clouds and
// Niagara rain/snow; broadcasts OnWeatherChanged (vehicles retune grip, AI perception).
#pragma once

#include "GameFramework/Info.h"
#include "GAWeatherManager.generated.h"

class UExponentialHeightFogComponent;
class UNiagaraComponent;
class UMaterialParameterCollection;

UENUM(BlueprintType)
enum class EWeatherState : uint8
{
	Clear,
	Overcast,
	Rain,
	Storm,
	Fog,
	Snow,
	Windstorm
};

/** Per-state targets (Tech Arch 3.5). Wetness > 0.5 costs vehicles 32% grip. */
USTRUCT(BlueprintType)
struct FWeatherProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) float Wetness = 0.f;
	UPROPERTY(EditAnywhere) float FogDensity = 0.05f;
	UPROPERTY(EditAnywhere) float CloudCoverage = 0.15f;
	UPROPERTY(EditAnywhere) float RainRate = 0.f;      // Niagara User.Rate
	UPROPERTY(EditAnywhere) float SnowRate = 0.f;
	UPROPERTY(EditAnywhere) float WindIntensity = 0.1f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeatherChangedSignature, EWeatherState, NewState);

UCLASS()
class GREENAFTER_API AGAWeatherManager : public AInfo
{
	GENERATED_BODY()

public:
	AGAWeatherManager();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "GA|Weather")
	void ForceWeather(EWeatherState NewState, float CrossfadeSeconds = 8.f);

	UFUNCTION(BlueprintPure, Category = "GA|Weather") EWeatherState GetWeatherState() const { return CurrentState; }
	UFUNCTION(BlueprintPure, Category = "GA|Weather") float GetWetness() const { return Current.Wetness; }

	UPROPERTY(BlueprintAssignable, Category = "GA|Weather") FOnWeatherChangedSignature OnWeatherChanged;

	/** Shared collection: Wetness, CloudCoverage, WindIntensity params. */
	UPROPERTY(EditAnywhere, Category = "GA|Weather") TObjectPtr<UMaterialParameterCollection> WeatherMPC;

	UPROPERTY(EditAnywhere, Category = "GA|Weather") TObjectPtr<UNiagaraSystem> RainSystemAsset;
	UPROPERTY(EditAnywhere, Category = "GA|Weather") TObjectPtr<UNiagaraSystem> SnowSystemAsset;

	/** Scripted override weights per state (campaign director uses ForceWeather; slice: hand-tuned). */
	UPROPERTY(EditAnywhere, Category = "GA|Weather") TMap<EWeatherState, float> AutoTransitionWeights;
	UPROPERTY(EditAnywhere, Category = "GA|Weather") float AutoTransitionCheckSeconds = 45.f;

protected:
	virtual void BeginPlay() override;
	void ApplyProfile(const FWeatherProfile& Profile, float Alpha);

	UPROPERTY(VisibleAnywhere, Category = "GA|Weather") TObjectPtr<UExponentialHeightFogComponent> FogComponent;
	UPROPERTY(VisibleAnywhere, Category = "GA|Weather") TObjectPtr<UNiagaraComponent> RainSystem;
	UPROPERTY(VisibleAnywhere, Category = "GA|Weather") TObjectPtr<UNiagaraComponent> SnowSystem;

	static FWeatherProfile GetDefaultProfile(EWeatherState State);

	EWeatherState CurrentState = EWeatherState::Clear;
	EWeatherState TargetState = EWeatherState::Clear;
	FWeatherProfile Current;      // blended output
	FWeatherProfile FromProfile;
	FWeatherProfile TargetProfile;
	float CrossfadeDuration = 8.f;
	float CrossfadeElapsed = 1.f; // >= duration = settled
	float AutoTransitionTimer = 0.f;
};
