// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "AI/GANoiseEmitter.h"
#include "Perception/AISense_Hearing.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

void UGANoiseEmitter::ReportNoise(UObject* WorldContextObject, FVector Location, float Loudness01, float MaxRangeCm, FName Tag)
{
	UWorld* World = GEngine && WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World) { return; }

	AActor* Instigator = WorldContextObject ? Cast<AActor>(WorldContextObject) : nullptr;
	UAISense_Hearing::ReportNoiseEvent(World, Location, FMath::Clamp(Loudness01, 0.f, 1.f),
		Instigator, MaxRangeCm, Tag);
}
