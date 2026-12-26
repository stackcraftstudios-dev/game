// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Vehicles/GAVehicleEffectsComponent.h"
#include "Vehicles/GAWheeledVehiclePawn.h"
#include "Systems/GAWeatherManager.h"
#include "ChaosTireConfig.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/StaticMeshActor.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UGAVehicleEffectsComponent::UGAVehicleEffectsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;   // surface + grip: 2 Hz
}

void UGAVehicleEffectsComponent::BeginPlay()
{
	Super::BeginPlay();

	// Impact damage hook (bNotifyRigidBodyCollision is set by the pawn).
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (Pawn && Pawn->GetRootComponent())
	{
		Pawn->GetRootComponent()->OnComponentHit.AddDynamic(this, &UGAVehicleEffectsComponent::OnBodyHit);
		LastFrameVelocity = Pawn->GetVelocity();
	}

	// Bind weather -> grip (wet surfaces).
	for (TActorIterator<AGAWeatherManager> It(GetWorld()); It; ++It)
	{
		WeatherManager = *It;
		It->OnWeatherChanged.AddDynamic(this, &UGAVehicleEffectsComponent::OnWeatherChanged);
		break;
	}
}

void UGAVehicleEffectsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	DetectSurface();
	ApplyGrip(WetMultiplier);
}

void UGAVehicleEffectsComponent::OnWeatherChanged(EWeatherState NewState)
{
	// Rain/Storm/Fog bring wet surfaces; Wetness > 0.5 costs grip (GDD 4.3).
	const bool bWet = (NewState == EWeatherState::Rain || NewState == EWeatherState::Storm || NewState == EWeatherState::Fog);
	WetMultiplier = bWet ? WetFrictionMultiplier : 1.f;
	ApplyGrip(WetMultiplier);
}

void UGAVehicleEffectsComponent::DetectSurface()
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) { return; }

	const FVector Velocity = Pawn->GetVelocity();
	const FVector Dir = Velocity.GetSafeNormal();
	const bool bMoving = Velocity.Size2D() > 30.f;

	// Trace under the first valid wheel bone.
	for (const FName& Bone : WheelBoneNames)
	{
		USkeletalMeshComponent* BodyMesh = Cast<USkeletalMeshComponent>(Pawn->GetRootComponent());
		if (!BodyMesh || !BodyMesh->DoesSocketExist(Bone)) { continue; }

		const FVector WheelLoc = BodyMesh->GetSocketLocation(Bone);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GAWheelSurface), false);
		Params.AddIgnoredActor(Pawn);
		if (GetWorld()->LineTraceSingleByChannel(Hit, WheelLoc, WheelLoc - FVector(0.f, 0.f, 150.f), ECC_Visibility, Params))
		{
			const FName SurfaceName = Hit.PhysMaterial.IsValid() ? Hit.PhysMaterial->GetName() : NAME_None;
			if (SurfaceName != CurrentSurfaceName)
			{
				CurrentSurfaceName = SurfaceName;
				OnSurfaceChanged.Broadcast(SurfaceName);
			}

			// Loose-surface dust/skid FX (2 Hz throttle).
			if (bMoving && SurfaceDustEffect && Hit.PhysMaterial.IsValid())
			{
				DustSpawnTimer += 0.5f;
				if (DustSpawnTimer >= 0.5f)
				{
					DustSpawnTimer = 0.f;
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SurfaceDustEffect,
						Hit.ImpactPoint, FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::AutoRelease);
				}
			}
			break;   // one wheel trace is enough for the surface read
		}
	}
}

void UGAVehicleEffectsComponent::ApplyGrip(float WetMultiplier)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) { return; }

	// Absolute friction per surface PM (GDD 4.3), scaled by weather wetness.
	for (const TPair<TObjectPtr<UPhysicalMaterial>, float>& Pair : SurfaceFriction)
	{
		if (Pair.Key && Pair.Key->GetName() == CurrentSurfaceName)
		{
			const float TargetFriction = Pair.Value * WetMultiplier;
			for (TObjectPtr<UTireConfig>& Tire : TireConfigs)
			{
				if (Tire) { Tire->SetFrictionScale(TargetFriction); }
			}
			return;
		}
	}
}

void UGAVehicleEffectsComponent::OnBodyHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) { return; }

	// Delta-speed model: velocity change across the hit frame is the damage driver.
	const FVector CurrentVelocity = Pawn->GetVelocity();
	const float DeltaSpeed = (CurrentVelocity - LastFrameVelocity).Size();
	LastFrameVelocity = CurrentVelocity;

	if (DeltaSpeed < ImpactThreshold_Crunch) { return; }
	RegisterImpact(Hit.ImpactPoint, DeltaSpeed);
}

void UGAVehicleEffectsComponent::RegisterImpact(const FVector& WorldImpactPoint, float DeltaSpeedCmS)
{
	AActor* Owner = GetOwner();
	if (!Owner) { return; }

	// Zone from local hit offset (5-zone model, GDD 4.3).
	const FTransform BodyXf = Owner->GetActorTransform();
	const FVector Local = BodyXf.InverseTransformPosition(WorldImpactPoint);

	EDamageZone Zone = EDamageZone::Front;
	if (Local.Z > 120.f)                          { Zone = EDamageZone::Top; }
	else if (FMath::Abs(Local.X) > FMath::Abs(Local.Y))
	{
		Zone = (Local.X < 0.f) ? EDamageZone::Rear : EDamageZone::Front;
	}
	else
	{
		Zone = (Local.Y < 0.f) ? EDamageZone::Left : EDamageZone::Right;
	}

	// Damage scales from crunch (12 kN feel) up through zone failure.
	const float Amount = FMath::GetMappedRangeValueClamped(
		FVector2D(ImpactThreshold_Crunch, ImpactThreshold_Failure), FVector2D(10.f, 45.f), DeltaSpeedCmS);

	ZoneDamage.FindOrAdd(Zone) += Amount;
	OnVehicleDamaged.Broadcast(Zone, Amount);

	if (ZoneDamage[Zone] >= ZoneFailureDamage)
	{
		OnZoneFailed.Broadcast(Zone);
		// Wheel detachment (once per zone).
		if (DetachedZones.Contains(Zone)) { return; }
		DetachedZones.Add(Zone);

		if (DetachedWheelMesh)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			if (AStaticMeshActor* WheelProp = GetWorld()->SpawnActor<AStaticMeshActor>(
				AStaticMeshActor::StaticClass(), BodyXf.GetLocation(), BodyXf.Rotator(), SpawnParams))
			{
				WheelProp->GetStaticMeshComponent()->SetStaticMesh(DetachedWheelMesh);
				WheelProp->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
				WheelProp->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				WheelProp->GetStaticMeshComponent()->SetSimulatePhysics(true);
				WheelProp->GetStaticMeshComponent()->SetMassOverrideInKg(NAME_None, 24.f, true);
				WheelProp->GetStaticMeshComponent()->AddImpulse(BodyXf.GetRotation().GetForwardVector() * 800.f + FVector(0.f, 0.f, 200.f));
				WheelProp->SetLifeSpan(60.f);
			}
		}
	}
}
