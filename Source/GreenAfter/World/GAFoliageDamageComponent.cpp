// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "World/GAFoliageDamageComponent.h"
#include "Vehicles/GAWheeledVehiclePawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "GameFramework/StaticMeshActor.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/World.h"

UGAFoliageDamageComponent::UGAFoliageDamageComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;   // 10 Hz impact sweeps while driving
}

void UGAFoliageDamageComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) { return; }

	const FVector Velocity = Pawn->GetVelocity();
	if (Velocity.Size2D() < MinImpactSpeed) { return; }

	for (const FName& Socket : ImpactSockets)
	{
		ProcessSocketImpact(Socket, Velocity);
	}
}

void UGAFoliageDamageComponent::ProcessSocketImpact(FName SocketName, const FVector& Velocity)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const USkeletalMeshComponent* BodyMesh = Pawn ? Cast<USkeletalMeshComponent>(Pawn->GetRootComponent()) : nullptr;

	if (!BodyMesh || !BodyMesh->DoesSocketExist(SocketName)) { return; }

	const FVector Start = BodyMesh->GetSocketLocation(SocketName);
	const FVector Dir = Velocity.GetSafeNormal();
	TArray<FHitResult> Hits;

	// Multi trace: catches instanced foliage AND props in one sweep.
	UKismetSystemLibrary::SphereTraceMulti(GetWorld(), Start, Start + Dir * TraceLength, TraceRadius,
		UEngineTypes::ConvertToTraceType(ECC_Visibility), false, { Pawn->GetOwner() },
		EDrawDebugTrace::None, Hits, true);

	for (const FHitResult& Hit : Hits)
	{
		UHierarchicalInstancedStaticMeshComponent* HISM = Cast<UHierarchicalInstancedStaticMeshComponent>(Hit.Component.Get());
		if (!HISM || Hit.Item == INDEX_NONE) { continue; }

		const int32 InstanceIndex = Hit.Item;
		FTransform TreeXf;
		if (!HISM->GetInstanceTransform(InstanceIndex, TreeXf, /*bWorldSpace*/ true)) { continue; }
		UStaticMesh* TreeMesh = HISM->GetStaticMesh();
		if (!TreeMesh) { continue; }

		// Remove the instance and replace it with a live physics prop.
		if (HISM->RemoveInstance(InstanceIndex))
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			AStaticMeshActor* FallingTree = GetWorld()->SpawnActor<AStaticMeshActor>(
				AStaticMeshActor::StaticClass(), TreeXf.GetLocation(), TreeXf.Rotator(), SpawnParams);
			if (FallingTree)
			{
				UStaticMeshComponent* TreeComp = FallingTree->GetStaticMeshComponent();
				TreeComp->SetStaticMesh(TreeMesh);
				TreeComp->SetMobility(EComponentMobility::Movable);
				TreeComp->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				TreeComp->SetSimulatePhysics(true);
				TreeComp->SetMassOverrideInKg(NAME_None, FallingTreeMassKg, true);
				// Falls along the vehicle's velocity — it becomes a live hazard for others.
				TreeComp->AddImpulse(Velocity * FallingTreeMassKg * 0.6f);
				FallingTree->SetLifeSpan(45.f);   // ragdoll-budget style cleanup

				if (LeafBurstEffect)
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), LeafBurstEffect,
						TreeXf.GetLocation() + FVector(0.f, 0.f, 250.f), FRotator::ZeroRotator,
						FVector(1.f), true, true, ENCPoolMethod::AutoRelease);
				}
				OnTreeFell.Broadcast(TreeXf.GetLocation(), FallingTreeMassKg);
			}
		}
	}
}
