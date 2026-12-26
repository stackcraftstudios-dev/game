// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Player controller: owns the HUD widget lifecycle and the map-screen hook.
#pragma once

#include "GameFramework/PlayerController.h"
#include "GAPlayerController.generated.h"

class UGAHUDWidget;

UCLASS()
class GREENAFTER_API AGAPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AGAPlayerController();

protected:
	virtual void BeginPlay() override;

	/** HUD widget class (assign BP_HUD — see docs/06 assembly guide). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|UI")
	TSubclassOf<UGAHUDWidget> HUDClass;

	UPROPERTY()
	TObjectPtr<UGAHUDWidget> HUDWidget;

public:
	/** Called by the character's Map input; BP_HUD opens the paper-map screen. */
	UFUNCTION(BlueprintCallable, Category = "GA|UI")
	void RaiseMap();

	/** Implemented in BP_HUD / map widget blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|UI")
	void BP_OpenMapScreen();

	UFUNCTION(BlueprintImplementableEvent, Category = "GA|UI")
	void BP_CloseMapScreen();

	UFUNCTION(BlueprintPure, Category = "GA|UI")
	UGAHUDWidget* GetHUDWidget() const { return HUDWidget; }
};
