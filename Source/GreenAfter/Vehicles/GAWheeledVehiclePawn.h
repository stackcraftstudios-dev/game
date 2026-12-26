// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Chaos Vehicles pawn: enter/exit flow, chase camera, interactable "Drive" prompt.
// Wheel setups / tire configs / suspension are assigned on BP_GAVehicle (docs/06).
#pragma once

#include "WheeledVehiclePawn.h"
#include "Core/GAInteractable.h"
#include "GAWheeledVehiclePawn.generated.h"

class UGAVehicleEffectsComponent;
class UGAVehicleFuelComponent;
class USpringArmComponent;
class UCameraComponent;
class AGACharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVehicleOccupancyChanged, bool, bOccupied);

UCLASS()
class GREENAFTER_API AGAWheeledVehiclePawn : public AWheeledVehiclePawn, public IGAInteractable
{
	GENERATED_BODY()

public:
	AGAWheeledVehiclePawn();

	/** Take the driver in (hides them, possess flow). */
	UFUNCTION(BlueprintCallable, Category = "GA|Vehicle")
	void EnterVehicle(AGACharacter* Driver);

	/** Eject: places the driver at the door offset, restores control. */
	UFUNCTION(BlueprintCallable, Category = "GA|Vehicle")
	void ExitVehicle();

	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") bool IsOccupied() const { return DriverPawn.IsValid(); }

	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") UGAVehicleFuelComponent* GetFuel() const { return Fuel; }
	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") UGAVehicleEffectsComponent* GetEffects() const { return Effects; }

	UPROPERTY(BlueprintAssignable, Category = "GA|Vehicle") FOnVehicleOccupancyChanged OnVehicleOccupancyChanged;

	// --- IGAInteractable ---
	virtual FString GetInteractPrompt_Implementation() override;
	virtual bool CanInteract_Implementation(AGACharacter* Interactor) override;
	virtual void Interact_Implementation(AGACharacter* Interactor) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "GA|Vehicle") TObjectPtr<UGAVehicleEffectsComponent> Effects;
	UPROPERTY(VisibleAnywhere, Category = "GA|Vehicle") TObjectPtr<UGAVehicleFuelComponent> Fuel;

	UPROPERTY(VisibleAnywhere, Category = "GA|Camera") TObjectPtr<USpringArmComponent> VehicleBoom;
	UPROPERTY(VisibleAnywhere, Category = "GA|Camera") TObjectPtr<UCameraComponent> ChaseCamera;

	/** Socket on the body for the exit position; falls back to +Right*140cm+Up*60cm. */
	UPROPERTY(EditAnywhere, Category = "GA|Vehicle") FName DoorExitSocket = TEXT("DoorExit");
	TWeakObjectPtr<AGACharacter> DriverPawn;
};
