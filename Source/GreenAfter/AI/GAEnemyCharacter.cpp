// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "AI/GAEnemyCharacter.h"
#include "AI/GAAIController.h"
#include "AI/GASquadSubsystem.h"
#include "Core/GAHealthComponent.h"
#include "Physics/GAActiveRagdollComponent.h"
#include "GameFramework/StaticMeshActor.h"
#include "Perception/AIPerceptionComponent.h"
#include "BrainComponent.h"
#include "Engine/World.h"

AGAEnemyCharacter::AGAEnemyCharacter()
{
	// AI drives via BT; player stamina/interaction/camera ticking is not needed here.
	PrimaryActorTick.bCanEverTick = false;
}

void AGAEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	// (MaxHealth is applied by the health component defaults; enemy archetypes tune
	//  it via BP subclass per the GDD table: Scout 60 / Trooper 100 / Heavy 220.)
}

void AGAEnemyCharacter::HandleDeath(const FVector& Impulse, FName HitBone, float DamageAmount)
{
	Super::HandleDeath(Impulse, HitBone, DamageAmount);

	// Stop the brain + perception so the corpse never re-aggros.
	if (AGAAIController* AIController = Cast<AGAAIController>(GetController()))
	{
		if (UGASquadSubsystem* Squads = GetWorld()->GetSubsystem<UGASquadSubsystem>())
		{
			Squads->NotifyMemberDown(AIController->GetSquadId(), AIController);
		}
		if (UBrainComponent* Brain = AIController->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Dead"));
		}
		AIController->GetPerceptionComponent()->OnPerceptionUpdated.RemoveAll(AIController);
		AIController->GetPerceptionComponent()->OnTargetPerceptionUpdated.RemoveAll(AIController);
	}

	// Armor plates break off as physics props (Heavies) — knock them off ledges for instakills.
	if (bHasBreakableArmor && !bArmorBroken && ArmorPlateMesh &&
		GetHealth() && GetHealth()->GetHealth() <= GetHealth()->GetMaxHealth() * ArmorBreakHealthThreshold)
	{
		bArmorBroken = true;
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (AStaticMeshActor* Plate = GetWorld()->SpawnActor<AStaticMeshActor>(
			AStaticMeshActor::StaticClass(), GetActorLocation(), GetActorRotation(), SpawnParams))
		{
			Plate->GetStaticMeshComponent()->SetStaticMesh(ArmorPlateMesh);
			Plate->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Plate->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
			Plate->GetStaticMeshComponent()->SetSimulatePhysics(true);
			Plate->GetStaticMeshComponent()->SetMassOverrideInKg(NAME_None, 18.f, true);
			Plate->GetStaticMeshComponent()->AddImpulse(FVector(0.f, 0.f, 600.f));
			Plate->SetLifeSpan(60.f);
		}
	}
}
