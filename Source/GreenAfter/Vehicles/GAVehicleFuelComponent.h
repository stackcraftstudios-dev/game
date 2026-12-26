// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Fuel: consumption L/s = 0.00022 x RPM x load (GDD 4.3). RPM estimated from speed
// for grey-box; swap to GetEngineRPM() when the vehicle rig is finalized.
#pragma once

#include "Components/ActorComponent.h"
#include "GATypes.h"
#include "GAVehicleFuelComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFuelChanged, float, NewFuelLiters, float, Delta);

UCLASS(ClassGroup = (GA), meta = (BlueprintSpawnableComponent))
class GREENAFTER_API UGAVehicleFuelComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGAVehicleFuelComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "GA|Vehicle") void StartEngine() { bEngineOn = true; }
	UFUNCTION(BlueprintCallable, Category = "GA|Vehicle") void StopEngine() { bEngineOn = false; }
	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") bool IsEngineOn() const { return bEngineOn; }

	/** Add liters (siphon / jerry can). Returns amount actually accepted. */
	UFUNCTION(BlueprintCallable, Category = "GA|Vehicle") float Refuel(float Liters);
	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") float GetFuelLiters() const { return FuelLiters; }
	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") float GetFuelFraction() const { return Capacity > 0.f ? FuelLiters / Capacity : 0.f; }

	/** Estimated engine RPM from planar speed (IdleRPM + speed * RPMPerCmS). */
	UFUNCTION(BlueprintPure, Category = "GA|Vehicle") float GetEstimatedRPM() const;

	UPROPERTY(BlueprintAssignable, Category = "GA|Vehicle") FOnFuelChanged OnFuelChanged;

	// --- Save integration ---
	FVehicleState SaveState() const;
	void RestoreState(const FVehicleState& State);

	/** Stable id for the save system ("Ro", "Courier02", ...). */
	UPROPERTY(EditAnywhere, Category = "GA|Vehicle") FName VehicleId = TEXT("Ro");

protected:
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float Capacity = 60.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float IdleRPM = 850.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float RPMPerCmS = 0.79f;   // 148 km/h -> ~4.1k RPM
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float LoadFactor = 0.6f;   // replaced by throttle once wired
	UPROPERTY(EditDefaultsOnly, Category = "GA|Vehicle") float FuelBurnPerRPMPerS = 0.00022f;

	float FuelLiters = 42.f;
	bool bEngineOn = false;
};
