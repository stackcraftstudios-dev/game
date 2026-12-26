// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Authoritative world state: choice flags, reputation, surveyed landmarks, discovered
// POIs, destroyed props, registered vehicles, current chapter. Serialized by the
// save subsystem; UI/HUD/quests listen to its delegates.
#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "GAWorldStateSubsystem.generated.h"

class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFlagChanged, FName, Key, FString, NewValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLandmarkSurveyed, FName, LandmarkId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPOIDiscovered, FName, POIId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnReputationChanged, FName, Faction, float, NewValue);

UCLASS()
class GREENAFTER_API UGAWorldStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// --- Choice flags (dialogue wheel consequences, GDD 4.8) -----------------
	UFUNCTION(BlueprintCallable, Category = "GA|State") void SetChoiceFlag(FName Key, FString Value);
	UFUNCTION(BlueprintPure, Category = "GA|State") FString GetChoiceFlag(FName Key, FString DefaultValue) const;
	UFUNCTION(BlueprintPure, Category = "GA|State") bool HasFlag(FName Key) const;
	UFUNCTION(BlueprintCallable, Category = "GA|State") void AddChoiceWeight(FName Sector, int32 Amount);
	UFUNCTION(BlueprintPure, Category = "GA|State") int32 GetChoiceWeight(FName Sector) const;

	// --- Faction reputation (-100..+100, GDD 4.7) ------------------------------
	UFUNCTION(BlueprintCallable, Category = "GA|State") void AddReputation(FName Faction, float Delta);
	UFUNCTION(BlueprintPure, Category = "GA|State") float GetReputation(FName Faction) const;

	// --- Cartography (P3) ------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "GA|Survey") void MarkSurveyed(FName LandmarkId, FText DisplayName);
	UFUNCTION(BlueprintPure, Category = "GA|Survey") bool IsSurveyed(FName LandmarkId) const;
	UFUNCTION(BlueprintCallable, Category = "GA|Survey") void MarkPOIDiscovered(FName POIId);
	UFUNCTION(BlueprintPure, Category = "GA|Survey") bool IsPOIDiscovered(FName POIId) const;

	// --- World deltas ----------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "GA|State") void MarkPropDestroyed(FName PropId);
	UFUNCTION(BlueprintPure, Category = "GA|State") bool IsPropDestroyed(FName PropId) const;

	// --- Vehicles (save integration) --------------------------------------------
	void RegisterVehicle(FName VehicleId, AActor* Vehicle);
	UFUNCTION(BlueprintPure, Category = "GA|State") AActor* GetRegisteredVehicle(FName VehicleId) const;

	UFUNCTION(BlueprintCallable, Category = "GA|State") void SetChapterName(FName NewChapter) { ChapterName = NewChapter; }
	UFUNCTION(BlueprintPure, Category = "GA|State") FName GetChapterName() const { return ChapterName; }

	// --- Save subsystem accessors ------------------------------------------------
	const TMap<FName, FString>& GetFlags() const { return ChoiceFlags; }
	const TMap<FName, int32>& GetChoiceWeights() const { return ChoiceWeights; }
	const TMap<FName, float>& GetReputation() const { return Reputation; }
	const TSet<FName>& GetSurveyed() const { return SurveyedLandmarks; }
	const TSet<FName>& GetPOIs() const { return DiscoveredPOIs; }
	const TSet<FName>& GetDestroyedProps() const { return DestroyedProps; }
	const TMap<FName, TWeakObjectPtr<AActor>>& GetVehicles() const { return Vehicles; }

	// Restore (load path).
	void RestoreAll(TMap<FName, FString> Flags, TMap<FName, int32> Weights, TMap<FName, float> Rep,
		TSet<FName> Surveyed, TSet<FName> POIs, TSet<FName> Destroyed, FName NewChapter);

	UPROPERTY(BlueprintAssignable, Category = "GA|State") FOnFlagChanged OnFlagChanged;
	UPROPERTY(BlueprintAssignable, Category = "GA|State") FOnLandmarkSurveyed OnLandmarkSurveyedDelegate;
	UPROPERTY(BlueprintAssignable, Category = "GA|State") FOnPOIDiscovered OnPOIDiscoveredDelegate;
	UPROPERTY(BlueprintAssignable, Category = "GA|State") FOnReputationChanged OnReputationChangedDelegate;

private:
	TMap<FName, FString> ChoiceFlags;
	TMap<FName, int32> ChoiceWeights;
	TMap<FName, float> Reputation;
	TSet<FName> SurveyedLandmarks;
	TSet<FName> DiscoveredPOIs;
	TSet<FName> DestroyedProps;
	TMap<FName, TWeakObjectPtr<AActor>> Vehicles;
	FName ChapterName = TEXT("Ch1_StaticInTheValley");
};
