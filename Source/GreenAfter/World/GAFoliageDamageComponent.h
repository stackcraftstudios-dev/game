// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Trees react to vehicles (P1): small HISM instances are removed and replaced by a
// live physics prop that falls along the vehicle's velocity (GDD 3 "REAL TREES").
#pragma once

#include "Components/ActorComponent.h"
#include "GAFoliageDamageComponent.generated.h"

class UNiagaraSystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTreeFell, FVector, TreeLocation, float, MassKg);

UCLASS(ClassGroup = (GA), meta = (BlueprintSpawnableComponent))
class GREENAFTER_API UGAFoliageDamageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGAFoliageDamageComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category = "GA|World") FOnTreeFell OnTreeFell;

protected:
	/** Sockets to trace from (wheel bones of the vehicle). */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Foliage")
	TArray<FName> ImpactSockets = { TEXT("wheel_fl"), TEXT("wheel_fr"), TEXT("wheel_rl"), TEXT("wheel_rr") };

	/** Min planar speed (cm/s) before traces run. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Foliage") float MinImpactSpeed = 350.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Foliage") float TraceRadius = 45.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Foliage") float TraceLength = 150.f;
	/** Mass applied to the falling-tree physics prop. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Foliage") float FallingTreeMassKg = 900.f;
	UPROPERTY(EditDefaultsOnly, Category = "GA|Foliage") TObjectPtr<UNiagaraSystem> LeafBurstEffect;

private:
	void ProcessSocketImpact(FName SocketName, const FVector& Velocity);
};
