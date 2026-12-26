// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Shared data types used across systems (save, health, vehicles, quests).
#pragma once

#include "CoreMinimal.h"
#include "GATypes.generated.h"

/** Injury types from GDD 4.4 (survival-lite wounds layer). */
UENUM(BlueprintType)
enum class EInjuryType : uint8
{
	None,
	Bleed,
	Sprain,
	Fracture,
	Hypothermia
};

USTRUCT(BlueprintType)
struct FInjuryState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) EInjuryType Type = EInjuryType::None;
	/** Seconds until self-heal if untreated (0 = persistent until bandage/splint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TimeRemaining = 0.f;
};

/** Vehicle damage zones (5-zone deformation model, GDD 4.3). */
UENUM(BlueprintType)
enum class EDamageZone : uint8
{
	Front,
	Left,
	Right,
	Rear,
	Top,
	MAX
};

/** Serialized per-vehicle state (Tech Arch 7). */
USTRUCT()
struct FVehicleState
{
	GENERATED_BODY()

	UPROPERTY() FVector Location = FVector::ZeroVector;
	UPROPERTY() FRotator Rotation = FRotator::ZeroRotator;
	UPROPERTY() float FuelLiters = 0.f;
	UPROPERTY() TMap<EDamageZone, float> ZoneDamage;
	UPROPERTY() TArray<FName> Upgrades;
};

/** Quest/mission state for the save file. */
USTRUCT()
struct FQuestState
{
	GENERATED_BODY()

	UPROPERTY() FName QuestId;
	UPROPERTY() FName Stage;
	UPROPERTY() bool bCompleted = false;
	UPROPERTY() TMap<FName, FString> Vars;
};
