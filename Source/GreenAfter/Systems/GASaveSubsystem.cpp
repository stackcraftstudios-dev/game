// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Systems/GASaveSubsystem.h"
#include "Systems/GASaveGame.h"
#include "Systems/GAWorldStateSubsystem.h"
#include "Systems/GATimeOfDayManager.h"
#include "Systems/GAWeatherManager.h"
#include "Vehicles/GAVehicleFuelComponent.h"
#include "Core/GACharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void UGASaveSubsystem::QuickSave()
{
	SaveToSlot(TEXT("GA_Quick"));
}

void UGASaveSubsystem::Autosave(FName Reason)
{
	// Rotate autosave slots; Reason is logged for telemetry/diagnostics.
	const int32 Slot = (AutosaveCounter++) % NumAutosaveSlots;
	SaveToSlot(MakeAutosaveSlot(Slot));
	UE_LOG(LogTemp, Log, TEXT("Autosave '%s' -> %s"), *Reason.ToString(), *MakeAutosaveSlot(Slot).ToString());
}

bool UGASaveSubsystem::SaveToSlot(FName SlotName)
{
	UGASaveGame* Save = Cast<UGASaveGame>(UGameplayStatics::CreateSaveGameObject(UGASaveGame::StaticClass()));
	if (!Save) { return false; }

	Save->Timestamp = FDateTime::Now();
	GatherPlayer(Save);
	GatherWorld(Save);

	const bool bOk = UGameplayStatics::SaveGameToSlot(Save, SlotName.ToString(), 0);
	if (bOk)
	{
		OnGameSaved.Broadcast(SlotName);
	}
	return bOk;
}

bool UGASaveSubsystem::LoadSlot(FName SlotName)
{
	UGASaveGame* Save = Cast<UGASaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName.ToString(), 0));
	if (!Save) { return false; }

	Migrate(Save);
	ApplySave(Save);
	OnGameLoaded.Broadcast(SlotName);
	return true;
}

bool UGASaveSubsystem::LoadLatest()
{
	// Newest autosave (highest index), else quicksave, else nothing.
	for (int32 i = NumAutosaveSlots - 1; i >= 0; --i)
	{
		if (UGameplayStatics::DoesSaveGameExist(MakeAutosaveSlot(i).ToString(), 0))
		{
			return LoadSlot(MakeAutosaveSlot(i));
		}
	}
	if (UGameplayStatics::DoesSaveGameExist(TEXT("GA_Quick"), 0))
	{
		return LoadSlot(TEXT("GA_Quick"));
	}
	return false;
}

void UGASaveSubsystem::GatherPlayer(UGASaveGame* Save)
{
	if (AGACharacter* Character = Cast<AGACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Save->PlayerLoc = Character->GetActorLocation();
		Save->PlayerRot = Character->GetActorRotation();
		if (Character->GetHealth())
		{
			Save->PlayerHealth = Character->GetHealth()->GetHealth();
			Save->Injuries = Character->GetHealth()->GetInjuries();
		}
		Save->PlayerStamina = Character->GetStamina();
	}
}

void UGASaveSubsystem::GatherWorld(UGASaveGame* Save)
{
	UGAWorldStateSubsystem* WorldState = GetGameInstance()->GetSubsystem<UGAWorldStateSubsystem>();
	if (WorldState)
	{
		Save->ChoiceFlags = WorldState->GetFlags();
		Save->ChoiceWeights = WorldState->GetChoiceWeights();
		Save->FactionReputation = WorldState->GetReputation();
		Save->SurveyedLandmarks = WorldState->GetSurveyed();
		Save->DiscoveredPOIs = WorldState->GetPOIs();
		Save->DestroyedProps = WorldState->GetDestroyedProps();
		Save->ChapterName = WorldState->GetChapterName();

		for (const TPair<FName, TWeakObjectPtr<AActor>>& Vehicle : WorldState->GetVehicles())
		{
			if (Vehicle.Value.IsValid())
			{
				if (UGAVehicleFuelComponent* Fuel = Vehicle.Value->FindComponentByClass<UGAVehicleFuelComponent>())
				{
					Save->Vehicles.Add(Vehicle.Key, Fuel->SaveState());
				}
			}
		}
	}

	for (TActorIterator<AGATimeOfDayManager> TodIt(GetWorld()); TodIt; ++TodIt)
	{
		Save->TimeOfDayHours = TodIt->GetTimeOfDayHours();
		break;
	}
	for (TActorIterator<AGAWeatherManager> WeatherIt(GetWorld()); WeatherIt; ++WeatherIt)
	{
		Save->WeatherState = static_cast<int32>(WeatherIt->GetWeatherState());
		break;
	}
}

void UGASaveSubsystem::ApplySave(UGASaveGame* Save)
{
	UGAWorldStateSubsystem* WorldState = GetGameInstance()->GetSubsystem<UGAWorldStateSubsystem>();
	if (WorldState)
	{
		WorldState->RestoreAll(Save->ChoiceFlags, Save->ChoiceWeights, Save->FactionReputation,
			Save->SurveyedLandmarks, Save->DiscoveredPOIs, Save->DestroyedProps, Save->ChapterName);

		for (const TPair<FName, FVehicleState>& Vehicle : Save->Vehicles)
		{
			if (AActor* VehicleActor = WorldState->GetRegisteredVehicle(Vehicle.Key))
			{
				if (UGAVehicleFuelComponent* Fuel = VehicleActor->FindComponentByClass<UGAVehicleFuelComponent>())
				{
					Fuel->RestoreState(Vehicle.Value);
				}
			}
		}
	}

	if (AGACharacter* Character = Cast<AGACharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Character->ApplySaveState(Save->PlayerHealth, Save->PlayerStamina, Save->Injuries);
		Character->SetActorLocationAndRotation(Save->PlayerLoc, Save->PlayerRot, false, nullptr, ETeleportType::TeleportPhysics);
	}

	for (TActorIterator<AGATimeOfDayManager> TodIt(GetWorld()); TodIt; ++TodIt)
	{
		TodIt->SetTimeOfDay(Save->TimeOfDayHours);
		break;
	}
	for (TActorIterator<AGAWeatherManager> WeatherIt(GetWorld()); WeatherIt; ++WeatherIt)
	{
		WeatherIt->ForceWeather(static_cast<EWeatherState>(Save->WeatherState), 0.f);
		break;
	}
}

void UGASaveSubsystem::Migrate(UGASaveGame* Save)
{
	// Forward-only migrations: 1->2 added ChoiceWeights, 2->3 added vehicles map.
	if (Save->Version < 2)
	{
		Save->ChoiceWeights.Reset();
		Save->Version = 2;
	}
	if (Save->Version < 3)
	{
		Save->Vehicles.Reset();
		Save->Version = 3;
	}
}
