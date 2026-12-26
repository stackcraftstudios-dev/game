// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Vehicles/GAVehicleFuelComponent.h"
#include "Vehicles/GAWheeledVehiclePawn.h"
#include "Systems/GAWorldStateSubsystem.h"
#include "GameFramework/Pawn.h"

UGAVehicleFuelComponent::UGAVehicleFuelComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UGAVehicleFuelComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UGAWorldStateSubsystem* WorldState = GetWorld()->GetGameInstance()->GetSubsystem<UGAWorldStateSubsystem>())
	{
		WorldState->RegisterVehicle(VehicleId, GetOwner());
	}
}

void UGAVehicleFuelComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bEngineOn || FuelLiters <= 0.f) { return; }

	const float Burn = FuelBurnPerRPMPerS * GetEstimatedRPM() * LoadFactor * DeltaTime;
	FuelLiters = FMath::Max(0.f, FuelLiters - Burn);
	OnFuelChanged.Broadcast(FuelLiters, -Burn);

	// Out of fuel: engine dies (limp until refueled).
	if (FuelLiters <= 0.f)
	{
		bEngineOn = false;
	}
}

float UGAVehicleFuelComponent::GetEstimatedRPM() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const float Speed = Pawn ? Pawn->GetVelocity().Size2D() : 0.f;
	return IdleRPM + Speed * RPMPerCmS;
}

float UGAVehicleFuelComponent::Refuel(float Liters)
{
	const float Accepted = FMath::Clamp(Liters, 0.f, Capacity - FuelLiters);
	FuelLiters += Accepted;
	OnFuelChanged.Broadcast(FuelLiters, Accepted);
	return Accepted;
}

FVehicleState UGAVehicleFuelComponent::SaveState() const
{
	FVehicleState State;
	if (const AActor* Owner = GetOwner())
	{
		State.Location = Owner->GetActorLocation();
		State.Rotation = Owner->GetActorRotation();
	}
	State.FuelLiters = FuelLiters;
	return State;
}

void UGAVehicleFuelComponent::RestoreState(const FVehicleState& State)
{
	FuelLiters = FMath::Clamp(State.FuelLiters, 0.f, Capacity);
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorLocationAndRotation(State.Location, State.Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	}
}
