// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Systems/GAWeatherManager.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"

FWeatherProfile AGAWeatherManager::GetDefaultProfile(EWeatherState State)
{
	FWeatherProfile P;
	switch (State)
	{
	case EWeatherState::Clear:     P = { 0.0f, 0.05f, 0.15f, 0.f, 0.f, 0.1f }; break;
	case EWeatherState::Overcast:  P = { 0.0f, 0.15f, 0.75f, 0.f, 0.f, 0.3f }; break;
	case EWeatherState::Rain:      P = { 1.0f, 0.25f, 0.90f, 1.f, 0.f, 0.5f }; break;
	case EWeatherState::Storm:     P = { 1.0f, 0.40f, 1.00f, 2.f, 0.f, 0.9f }; break;
	case EWeatherState::Fog:       P = { 0.2f, 0.85f, 0.50f, 0.f, 0.f, 0.05f }; break;
	case EWeatherState::Snow:      P = { 0.3f, 0.30f, 0.80f, 0.f, 1.f, 0.4f }; break;
	case EWeatherState::Windstorm: P = { 0.1f, 0.20f, 0.70f, 0.f, 0.f, 1.0f }; break;
	}
	return P;
}

AGAWeatherManager::AGAWeatherManager()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	FogComponent = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("FogComponent"));
	FogComponent->SetupAttachment(RootScene);
	FogComponent->SetMobility(EComponentMobility::Movable);

	RainSystem = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RainSystem"));
	RainSystem->SetupAttachment(RootScene);
	RainSystem->bAutoActivate = false;

	SnowSystem = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SnowSystem"));
	SnowSystem->SetupAttachment(RootScene);
	SnowSystem->bAutoActivate = false;
}

void AGAWeatherManager::BeginPlay()
{
	Super::BeginPlay();

	if (RainSystemAsset) { RainSystem->SetAsset(RainSystemAsset); }
	if (SnowSystemAsset) { SnowSystem->SetAsset(SnowSystemAsset); }

	CurrentState = EWeatherState::Clear;
	TargetState = EWeatherState::Clear;
	Current = GetDefaultProfile(EWeatherState::Clear);
	FromProfile = Current;
	TargetProfile = Current;
	CrossfadeElapsed = 1.f;
}

void AGAWeatherManager::ForceWeather(EWeatherState NewState, float CrossfadeSeconds)
{
	if (NewState == TargetState && CrossfadeElapsed >= CrossfadeDuration) { return; }

	TargetState = NewState;
	FromProfile = Current;
	TargetProfile = GetDefaultProfile(NewState);
	CrossfadeDuration = FMath::Max(0.01f, CrossfadeSeconds);
	CrossfadeElapsed = 0.f;

	if (CurrentState != NewState)
	{
		CurrentState = NewState;
		OnWeatherChanged.Broadcast(NewState);
	}
}

void AGAWeatherManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Blend toward the target profile.
	CrossfadeElapsed += DeltaTime;
	const float Alpha = FMath::Clamp(CrossfadeElapsed / CrossfadeDuration, 0.f, 1.f);
	ApplyProfile(TargetProfile, Alpha);

	// Optional ambient drift (weights per state; director overrides via ForceWeather).
	if (AutoTransitionCheckSeconds > 0.f)
	{
		AutoTransitionTimer += DeltaTime;
		if (AutoTransitionTimer >= AutoTransitionCheckSeconds)
		{
			AutoTransitionTimer = 0.f;
			if (AutoTransitionWeights.Num() > 0)
			{
				float Total = 0.f;
				for (const TPair<EWeatherState, float>& Weight : AutoTransitionWeights) { Total += Weight.Value; }
				float Roll = FMath::FRandRange(0.f, Total);
				for (const TPair<EWeatherState, float>& Weight : AutoTransitionWeights)
				{
					Roll -= Weight.Value;
					if (Roll <= 0.f)
					{
						if (Weight.Key != CurrentState)
						{
							ForceWeather(Weight.Key, 8.f);
						}
						break;
					}
				}
			}
		}
	}
}

void AGAWeatherManager::ApplyProfile(const FWeatherProfile& Profile, float Alpha)
{
	Current.Wetness       = FMath::Lerp(FromProfile.Wetness,       Profile.Wetness,       Alpha);
	Current.FogDensity    = FMath::Lerp(FromProfile.FogDensity,    Profile.FogDensity,    Alpha);
	Current.CloudCoverage = FMath::Lerp(FromProfile.CloudCoverage, Profile.CloudCoverage, Alpha);
	Current.RainRate      = FMath::Lerp(FromProfile.RainRate,      Profile.RainRate,      Alpha);
	Current.SnowRate      = FMath::Lerp(FromProfile.SnowRate,      Profile.SnowRate,      Alpha);
	Current.WindIntensity = FMath::Lerp(FromProfile.WindIntensity, Profile.WindIntensity, Alpha);

	if (FogComponent)
	{
		FogComponent->SetFogDensity(FMath::Max(0.005f, Current.FogDensity * 0.1f));   // engine scale
	}

	if (UMaterialParameterCollectionInstance* Instance =
		WeatherMPC ? GetWorld()->GetParameterCollectionInstance(WeatherMPC) : nullptr)
	{
		Instance->SetScalarParameterValue(TEXT("Wetness"), Current.Wetness);
		Instance->SetScalarParameterValue(TEXT("CloudCoverage"), Current.CloudCoverage);
		Instance->SetScalarParameterValue(TEXT("WindIntensity"), Current.WindIntensity);
	}

	if (RainSystem && RainSystemAsset)
	{
		RainSystem->SetActive(Current.RainRate > 0.01f);
		RainSystem->SetVariableFloat(TEXT("User.Rate"), Current.RainRate);
	}
	if (SnowSystem && SnowSystemAsset)
	{
		SnowSystem->SetActive(Current.SnowRate > 0.01f);
		SnowSystem->SetVariableFloat(TEXT("User.Rate"), Current.SnowRate);
	}
}
