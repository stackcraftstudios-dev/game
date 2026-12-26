// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "UI/GAHUDWidget.h"
#include "Core/GACharacter.h"
#include "Core/GAHealthComponent.h"
#include "Systems/GAWorldStateSubsystem.h"
#include "Systems/GATimeOfDayManager.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "TimerManager.h"
#include "EngineUtils.h"

void UGAHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	WorldState = GetGameInstance()->GetSubsystem<UGAWorldStateSubsystem>();
	if (WorldState.IsValid())
	{
		WorldState->OnLandmarkSurveyedDelegate.AddDynamic(this, &UGAHUDWidget::BP_OnSurveyedInk);
	}

	BindToCharacter(Cast<AGACharacter>(GetOwningPlayerPawn()));

	// Wristwatch update at 1 Hz (event-driven elsewhere; the clock is the only poll).
	GetWorld()->GetTimerManager().SetTimer(TimeWeatherTimer, this,
		&UGAHUDWidget::UpdateTimeWeather, 1.f, true);
}

void UGAHUDWidget::NativeDestruct()
{
	if (UGAWorldStateSubsystem* State = WorldState.Get())
	{
		State->OnLandmarkSurveyedDelegate.RemoveDynamic(this, &UGAHUDWidget::BP_OnSurveyedInk);
	}
	GetWorld()->GetTimerManager().ClearTimer(TimeWeatherTimer);
	Super::NativeDestruct();
}

void UGAHUDWidget::BindToCharacter(AGACharacter* Character)
{
	BoundCharacter = Character;
	if (!Character) { return; }

	// Pawn may change (vehicles) — the controller calls this on possession changes.
	if (UGAHealthComponent* Health = Character->GetHealth())
	{
		Health->OnHealthChanged.AddDynamic(this, &UGAHUDWidget::HandleHealthChanged);
		Health->OnInjuryAdded.AddDynamic(this, &UGAHUDWidget::HandleInjuryAdded);
		Health->OnInjuryCleared.AddDynamic(this, &UGAHUDWidget::HandleInjuryCleared);
		Health->OnBleedingChanged.AddDynamic(this, &UGAHUDWidget::HandleBleedingChanged);
		HandleHealthChanged(Health->GetHealth(), 0.f);
	}
	Character->OnStaminaChanged.AddDynamic(this, &UGAHUDWidget::HandleStaminaChanged);
	Character->OnInteractPromptChanged.AddDynamic(this, &UGAHUDWidget::HandleInteractPrompt);
	HandleStaminaChanged(Character->GetStamina());
}

void UGAHUDWidget::HandleHealthChanged(float NewHealth, float Delta)
{
	const float MaxHealth = 100.f;
	const float Normalized = FMath::Clamp(NewHealth / MaxHealth, 0.f, 1.f);
	if (HealthBar) { HealthBar->SetPercent(Normalized); }
	BP_OnHealthChanged(Normalized);
}

void UGAHUDWidget::HandleStaminaChanged(float NewStamina)
{
	const float Normalized = FMath::Clamp(NewStamina / 100.f, 0.f, 1.f);
	if (StaminaBar) { StaminaBar->SetPercent(Normalized); }
	BP_OnStaminaChanged(Normalized);
}

void UGAHUDWidget::HandleInteractPrompt(FText Prompt, bool bShow)
{
	if (InteractPrompt)
	{
		InteractPrompt->SetText(Prompt);
		InteractPrompt->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
	BP_OnInteractPrompt(Prompt, bShow);
}

void UGAHUDWidget::HandleInjuryAdded(EInjuryType Type, FName HitBone)
{
	const AGACharacter* Character = BoundCharacter.Get();
	const bool bHasInjuries = Character && Character->GetHealth() && Character->GetHealth()->GetInjuries().Num() > 0;
	if (InjuryIcon) { InjuryIcon->SetVisibility(bHasInjuries ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
	BP_OnInjuryChanged(bHasInjuries, Character && Character->GetHealth() && Character->GetHealth()->IsBleeding());
}

void UGAHUDWidget::HandleInjuryCleared(EInjuryType Type)
{
	HandleInjuryAdded(Type, NAME_None);
}

void UGAHUDWidget::HandleBleedingChanged(bool bBleeding)
{
	BP_OnBleedingChanged(bBleeding);
}

void UGAHUDWidget::UpdateTimeWeather()
{
	// "09:24 · Rain" from the world's managers (single instances, cheap iterator).
	FText TimeWeather;
	for (TActorIterator<AGATimeOfDayManager> TodIt(GetWorld()); TodIt; ++TodIt)
	{
		const int32 Hours = static_cast<int32>(TodIt->GetTimeOfDayHours());
		const int32 Minutes = static_cast<int32>(FMath::Frac(TodIt->GetTimeOfDayHours()) * 60.f);
		TimeWeather = FText::FromString(FString::Printf(TEXT("%02d:%02d"), Hours, Minutes));
		break;
	}
	for (TActorIterator<AGAWeatherManager> WeatherIt(GetWorld()); WeatherIt; ++WeatherIt)
	{
		const TCHAR* Names[] = { TEXT("Clear"), TEXT("Overcast"), TEXT("Rain"), TEXT("Storm"),
			TEXT("Fog"), TEXT("Snow"), TEXT("Windstorm") };
		const EWeatherState State = WeatherIt->GetWeatherState();
		TimeWeather = FText::FromString(FString::Printf(TEXT("%s · %s"),
			*TimeWeather.ToString(), Names[static_cast<int32>(State)]));
		break;
	}

	if (TimeWeatherText) { TimeWeatherText->SetText(TimeWeather); }
	BP_OnTimeWeather(TimeWeather);
	UpdateCompass();
}

void UGAHUDWidget::UpdateCompass()
{
	// Compass strip: surveyed markers only (GDD 4.5 dead-reckoning fantasy).
	const APlayerCameraManager* CamMgr = GetOwningPlayer()
		? GetOwningPlayer()->PlayerCameraManager : nullptr;
	const float Yaw = CamMgr ? FMath::Fmod(FMath::UnwindDegrees(CamMgr->GetCameraRotation().Yaw) + 360.f, 360.f) : 0.f;

	static const TCHAR* Cardinals[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"),
		TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
	const int32 Sector = FMath::FloorToInt((Yaw + 22.5f) / 45.f) % 8;
	const FText Compass = FText::FromString(FString::Printf(TEXT("%s %d"),
		Cardinals[static_cast<int32>(Sector)], static_cast<int32>(Yaw)));

	if (CompassText) { CompassText->SetText(Compass); }
	BP_OnCompass(Compass);
}
