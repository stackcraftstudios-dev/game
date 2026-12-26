// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Save/load orchestration: gathers player + world state + vehicles + atmosphere,
// rotates 3 autosave slots + quicksave, migrates old versions on load.
#pragma once

#include "Subsystems/GameInstanceSubsystem.h"
#include "GASaveSubsystem.generated.h"

class UGASaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameSaved, FName, SlotName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameLoaded, FName, SlotName);

UCLASS()
class GREENAFTER_API UGASaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "GA|Save") void QuickSave();
	UFUNCTION(BlueprintCallable, Category = "GA|Save") void Autosave(FName Reason);
	UFUNCTION(BlueprintCallable, Category = "GA|Save") bool SaveToSlot(FName SlotName);
	UFUNCTION(BlueprintCallable, Category = "GA|Save") bool LoadSlot(FName SlotName);
	UFUNCTION(BlueprintCallable, Category = "GA|Save") bool LoadLatest();

	UPROPERTY(BlueprintAssignable, Category = "GA|Save") FOnGameSaved OnGameSaved;
	UPROPERTY(BlueprintAssignable, Category = "GA|Save") FOnGameLoaded OnGameLoaded;

	/** Wire to beacons/mission beats (GDD 6 save policy). */
	static constexpr int32 NumAutosaveSlots = 3;

private:
	static FName MakeAutosaveSlot(int32 Index) { return *FString::Printf(TEXT("GA_Autosave%d"), Index); }
	void GatherPlayer(UGASaveGame* Save);
	void GatherWorld(UGASaveGame* Save);
	void ApplySave(UGASaveGame* Save);
	void Migrate(UGASaveGame* Save);

	int32 AutosaveCounter = 0;
};
