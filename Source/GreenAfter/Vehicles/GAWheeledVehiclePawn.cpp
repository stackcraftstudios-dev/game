// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Vehicles/GAWheeledVehiclePawn.h"
#include "Vehicles/GAVehicleEffectsComponent.h"
#include "Vehicles/GAVehicleFuelComponent.h"
#include "Core/GACharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

AGAWheeledVehiclePawn::AGAWheeledVehiclePawn()
{
	Effects = CreateDefaultSubobject<UGAVehicleEffectsComponent>(TEXT("Effects"));
	Fuel = CreateDefaultSubobject<UGAVehicleFuelComponent>(TEXT("Fuel"));

	// Chase camera rig (GDD 3: 6.5 m boom while driving).
	VehicleBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("VehicleBoom"));
	VehicleBoom->SetupAttachment(GetMesh());
	VehicleBoom->TargetArmLength = 650.f;
	VehicleBoom->SocketOffset = FVector(0.f, 120.f, 60.f);
	VehicleBoom->bUsePawnControlRotation = false;
	VehicleBoom->bEnableCameraLag = true;
	VehicleBoom->CameraLagSpeed = 20.f;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(VehicleBoom, USpringArmComponent::SocketName);
	ChaseCamera->FieldOfView = 78.f;

	PrimaryActorTick.bCanEverTick = true;
}

void AGAWheeledVehiclePawn::BeginPlay()
{
	Super::BeginPlay();
	// Hit events required for the deformation/impact model.
	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		BodyMesh->SetNotifyRigidBodyCollision(true);
	}
}

FString AGAWheeledVehiclePawn::GetInteractPrompt_Implementation()
{
	return IsOccupied() ? FString() : FString(TEXT("Drive"));
}

bool AGAWheeledVehiclePawn::CanInteract_Implementation(AGACharacter* Interactor)
{
	return Interactor && !IsOccupied();
}

void AGAWheeledVehiclePawn::Interact_Implementation(AGACharacter* Interactor)
{
	EnterVehicle(Interactor);
}

void AGAWheeledVehiclePawn::EnterVehicle(AGACharacter* Driver)
{
	if (!Driver || DriverPawn.IsValid()) { return; }

	DriverPawn = Driver;
	if (APlayerController* PC = Cast<APlayerController>(Driver->GetController()))
	{
		PC->Possess(this);
	}
	// The driver's body rides along, hidden and non-colliding (seats are cosmetic).
	Driver->SetActorHiddenInGame(true);
	Driver->SetActorEnableCollision(false);
	Driver->SetActorTickEnabled(false);

	OnVehicleOccupancyChanged.Broadcast(true);
}

void AGAWheeledVehiclePawn::ExitVehicle()
{
	AGACharacter* Driver = DriverPawn.Get();
	if (!Driver) { return; }

	// Place at door socket (or fallback offset), with a sweep so we never spawn inside geometry.
	FVector ExitLoc = GetActorLocation();
	FRotator ExitRot = GetActorRotation();
	if (GetMesh()->DoesSocketExist(DoorExitSocket))
	{
		const FTransform SocketXf = GetMesh()->GetSocketTransform(DoorExitSocket);
		ExitLoc = SocketXf.GetLocation();
	}
	else
	{
		ExitLoc += GetActorRightVector() * 140.f + FVector(0.f, 0.f, 60.f);
	}

	Driver->SetActorHiddenInGame(false);
	Driver->SetActorEnableCollision(true);
	Driver->SetActorTickEnabled(true);
	Driver->SetActorLocationAndRotation(ExitLoc, ExitRot, /*bSweep*/ true);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->Possess(Driver);
	}
	DriverPawn.Reset();
	OnVehicleOccupancyChanged.Broadcast(false);
}
