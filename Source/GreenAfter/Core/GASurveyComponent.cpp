// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Core/GASurveyComponent.h"
#include "Core/GACharacter.h"
#include "World/GALandmark.h"
#include "Systems/GAWorldStateSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UGASurveyComponent::UGASurveyComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;   // 5 Hz LOS checks are plenty
}

void UGASurveyComponent::BeginPlay()
{
	Super::BeginPlay();

	// Cache landmarks once; the world is authored (no runtime landmark spawning).
	for (TActorIterator<ALALandmark> It(GetWorld()); It; ++It)
	{
		Landmarks.Add(*It);
	}
	WorldState = GetWorld()->GetGameInstance()->GetSubsystem<UGAWorldStateSubsystem>();
}

void UGASurveyComponent::SetSurveying(bool bNewSurveying)
{
	bSurveying = bNewSurveying;
}

void UGASurveyComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bSurveying || !WorldState.IsValid()) { return; }

	const AGACharacter* Character = Cast<AGACharacter>(GetOwner());
	if (!Character) { return; }
	const FVector EyeLoc = Character->GetActorLocation() + FVector(0.f, 0.f, 170.f);

	for (const TWeakObjectPtr<ALALandmark>& WeakLM : Landmarks)
	{
		const ALALandmark* LM = WeakLM.Get();
		if (!LM || WorldState->IsSurveyed(LM->GetLandmarkId())) { continue; }

		const float Dist = FVector::Dist(LM->GetActorLocation(), Character->GetActorLocation());
		if (Dist > FMath::Min(SurveyRange, LM->SightRange)) { continue; }

		if (HasLineOfSight(LM))
		{
			WorldState->MarkSurveyed(LM->GetLandmarkId(), LM->GetDisplayName());
			OnLandmarkInked.Broadcast(LM->GetLandmarkId());
		}
	}
}

bool UGASurveyComponent::HasLineOfSight(const ALALandmark* Landmark) const
{
	const AGACharacter* Character = Cast<AGACharacter>(GetOwner());
	if (!Character || !Landmark) { return false; }

	const FVector EyeLoc = Character->GetActorLocation() + FVector(0.f, 0.f, 170.f);
	const FVector LMPlaceholder = Landmark->GetActorLocation() + FVector(0.f, 0.f, 300.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GASurveyLOS), /*bTraceComplex*/ true);
	Params.AddIgnoredActor(Character->GetOwner());

	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, LMPlaceholder, ECC_Visibility, Params);
}
