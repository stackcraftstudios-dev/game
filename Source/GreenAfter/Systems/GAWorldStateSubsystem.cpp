// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Systems/GAWorldStateSubsystem.h"

void UGAWorldStateSubsystem::SetChoiceFlag(FName Key, FString Value)
{
	ChoiceFlags.Add(Key, Value);
	OnFlagChanged.Broadcast(Key, Value);
}

FString UGAWorldStateSubsystem::GetChoiceFlag(FName Key, FString DefaultValue) const
{
	const FString* Found = ChoiceFlags.Find(Key);
	return Found ? *Found : DefaultValue;
}

bool UGAWorldStateSubsystem::HasFlag(FName Key) const
{
	return ChoiceFlags.Contains(Key);
}

void UGAWorldStateSubsystem::AddChoiceWeight(FName Sector, int32 Amount)
{
	ChoiceWeights.FindOrAdd(Sector) += Amount;
}

int32 UGAWorldStateSubsystem::GetChoiceWeight(FName Sector) const
{
	const int32* Found = ChoiceWeights.Find(Sector);
	return Found ? *Found : 0;
}

void UGAWorldStateSubsystem::AddReputation(FName Faction, float Delta)
{
	float& Value = Reputation.FindOrAdd(Faction);
	Value = FMath::Clamp(Value + Delta, -100.f, 100.f);
	OnReputationChangedDelegate.Broadcast(Faction, Value);
}

float UGAWorldStateSubsystem::GetReputation(FName Faction) const
{
	const float* Found = Reputation.Find(Faction);
	return Found ? *Found : 0.f;
}

void UGAWorldStateSubsystem::MarkSurveyed(FName LandmarkId, FText DisplayName)
{
	if (SurveyedLandmarks.Contains(LandmarkId)) { return; }
	SurveyedLandmarks.Add(LandmarkId);
	OnLandmarkSurveyedDelegate.Broadcast(LandmarkId);
}

bool UGAWorldStateSubsystem::IsSurveyed(FName LandmarkId) const
{
	return SurveyedLandmarks.Contains(LandmarkId);
}

void UGAWorldStateSubsystem::MarkPOIDiscovered(FName POIId)
{
	if (DiscoveredPOIs.Contains(POIId)) { return; }
	DiscoveredPOIs.Add(POIId);
	OnPOIDiscoveredDelegate.Broadcast(POIId);
}

bool UGAWorldStateSubsystem::IsPOIDiscovered(FName POIId) const
{
	return DiscoveredPOIs.Contains(POIId);
}

void UGAWorldStateSubsystem::MarkPropDestroyed(FName PropId)
{
	DestroyedProps.Add(PropId);
}

bool UGAWorldStateSubsystem::IsPropDestroyed(FName PropId) const
{
	return DestroyedProps.Contains(PropId);
}

void UGAWorldStateSubsystem::RegisterVehicle(FName VehicleId, AActor* Vehicle)
{
	Vehicles.Add(VehicleId, Vehicle);
}

AActor* UGAWorldStateSubsystem::GetRegisteredVehicle(FName VehicleId) const
{
	const TWeakObjectPtr<AActor>* Found = Vehicles.Find(VehicleId);
	return Found ? Found->Get() : nullptr;
}

void UGAWorldStateSubsystem::RestoreAll(TMap<FName, FString> Flags, TMap<FName, int32> Weights, TMap<FName, float> Rep,
	TSet<FName> Surveyed, TSet<FName> POIs, TSet<FName> Destroyed, FName NewChapter)
{
	ChoiceFlags = MoveTemp(Flags);
	ChoiceWeights = MoveTemp(Weights);
	Reputation = MoveTemp(Rep);
	SurveyedLandmarks = MoveTemp(Surveyed);
	DiscoveredPOIs = MoveTemp(POIs);
	DestroyedProps = MoveTemp(Destroyed);
	ChapterName = NewChapter;

	// Notify listeners so HUD/map rebuild after load.
	for (const TPair<FName, FString>& Flag : ChoiceFlags)
	{
		OnFlagChanged.Broadcast(Flag.Key, Flag.Value);
	}
	for (const FName& LM : SurveyedLandmarks)
	{
		OnLandmarkSurveyedDelegate.Broadcast(LM);
	}
}
