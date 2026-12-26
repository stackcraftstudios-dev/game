// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Systems/GATimeOfDayManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"

AGATimeOfDayManager::AGATimeOfDayManager()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetupAttachment(RootScene);
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->SetIntensity(10.f);
	SunLight->SetCastShadows(true);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootScene);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->SetIntensity(1.f);
}

void AGATimeOfDayManager::BeginPlay()
{
	Super::BeginPlay();
	SetTimeOfDay(StartTimeHours);
}

void AGATimeOfDayManager::SetTimeOfDay(float Hours)
{
	TimeOfDay = FMath::Fmod(FMath::Max(0.f, Hours), 24.f);
}

void AGATimeOfDayManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Advance the clock; 45 min real = 24 h game (slice tuning, GDD/Tech Arch).
	TimeOfDay = FMath::Fmod(TimeOfDay + DeltaTime * (24.f / (DayLengthMinutes * 60.f)), 24.f);

	// 6:00 -> 18:00 maps to a 0-180 degree sunrise/sunset arc.
	const float SunAngle = (TimeOfDay - 6.f) / 12.f * 180.f;
	const float Elevation = FMath::Sin(FMath::DegreesToRadians(SunAngle)) * 70.f;

	const FRotator SunRotation(-Elevation, /*Azimuth*/ SunAngle * 0.5f, 0.f);
	SunLight->SetWorldRotation(SunRotation);

	const float SunUp = FMath::Sin(FMath::DegreesToRadians(FMath::Max(Elevation, 0.f)));
	SunLight->SetIntensity(SunUp * SunPeakIntensity);
	SkyLight->SetIntensity(FMath::Lerp(NightSkyIntensity, DaySkyIntensity,
		FMath::Clamp(Elevation / 60.f, 0.f, 1.f)));

	NightFactor = FMath::Clamp(-Elevation / 15.f, 0.f, 1.f);
	ApplyMPC();
}

void AGATimeOfDayManager::ApplyMPC() const
{
	if (!SkyMPC) { return; }
	if (UMaterialParameterCollectionInstance* Instance = GetWorld()->GetParameterCollectionInstance(SkyMPC))
	{
		Instance->SetVectorParameterValue(TEXT("SunDirection"),
			FLinearColor(SunLight->GetForwardVector()));
		Instance->SetScalarParameterValue(TEXT("SunElevation"),
			FMath::Sin(FMath::DegreesToRadians((TimeOfDay - 6.f) / 12.f * 180.f)) * 70.f);
		Instance->SetScalarParameterValue(TEXT("NightFactor"), NightFactor);
	}
}
