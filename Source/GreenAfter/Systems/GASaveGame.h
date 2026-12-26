// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Versioned save payload (Tech Arch 7). Only deltas are stored — the world itself
// is deterministic from its authored state.
#pragma once

#include "GameFramework/SaveGame.h"
#include "GATypes.h"
#include "GASaveGame.generated.h"

UCLASS()
class GREENAFTER_API UGASaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 3;

	UPROPERTY() int32 Version = CurrentVersion;
	UPROPERTY() FDateTime Timestamp;
	UPROPERTY() FName ChapterName;

	// Player
	UPROPERTY() FVector PlayerLoc = FVector::ZeroVector;
	UPROPERTY() FRotator PlayerRot = FRotator::ZeroRotator;
	UPROPERTY() float PlayerHealth = 100.f;
	UPROPERTY() float PlayerStamina = 100.f;
	UPROPERTY() TArray<FInjuryState> Injuries;
	UPROPERTY() TMap<FName, int32> Inventory;
	UPROPERTY() TMap<FName, int32> SkillRanks;

	// World deltas
	UPROPERTY() TMap<FName, FString> ChoiceFlags;
	UPROPERTY() TMap<FName, int32> ChoiceWeights;
	UPROPERTY() TMap<FName, float> FactionReputation;
	UPROPERTY() TSet<FName> SurveyedLandmarks;
	UPROPERTY() TSet<FName> DiscoveredPOIs;
	UPROPERTY() TSet<FName> DestroyedProps;
	UPROPERTY() TMap<FName, FVehicleState> Vehicles;

	// Atmosphere
	UPROPERTY() float TimeOfDayHours = 9.f;
	UPROPERTY() int32 WeatherState = 0;   // EWeatherState as int (needs no UHT copy)

	// Quests
	UPROPERTY() TArray<FQuestState> Quests;
};
