// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Minimal diegetic HUD (GDD 6): bind-only widgets + BlueprintImplementableEvents for
// the WBP artist layer. Compass shows surveyed markers only; injuries per limb.
#pragma once

#include "Blueprint/UserWidget.h"
#include "GAHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UImage;
class UGAWorldStateSubsystem;
class AGACharacter;
class UGAHealthComponent;

UCLASS()
class GREENAFTER_API UGAHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// --- Artist layer hooks (implement in WBP_HUD) ---
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnHealthChanged(float Normalized);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnStaminaChanged(float Normalized);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnInteractPrompt(FText Prompt, bool bShow);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnInjuryChanged(bool bHasInjuries, bool bBleeding);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnBleedingChanged(bool bBleeding);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnTimeWeather(const FText& TimeWeatherText);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnCompass(const FText& CompassText);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnSurveyedInk(FName LandmarkId);
	UFUNCTION(BlueprintImplementableEvent, Category = "GA|HUD") void BP_OnCameraImpactPunch();

	UFUNCTION(BlueprintCallable, Category = "GA|HUD") void BindToCharacter(AGACharacter* Character);

protected:
	// Direct-bind fallbacks for a minimal default HUD (names must match WBP widgets).
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> StaminaBar;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> InteractPrompt;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> TimeWeatherText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> CompassText;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> InjuryIcon;

private:
	void HandleHealthChanged(float NewHealth, float Delta);
	void HandleStaminaChanged(float NewStamina);
	void HandleInteractPrompt(FText Prompt, bool bShow);
	void HandleInjuryAdded(EInjuryType Type, FName HitBone);
	void HandleInjuryCleared(EInjuryType Type);
	void HandleBleedingChanged(bool bBleeding);
	void UpdateTimeWeather();
	void UpdateCompass();

	TWeakObjectPtr<AGACharacter> BoundCharacter;
	TWeakObjectPtr<UGAWorldStateSubsystem> WorldState;
	FTimerHandle TimeWeatherTimer;
};
