// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "AI/GASquadSubsystem.h"
#include "AI/GAAIController.h"
#include "NavigationSystem.h"
#include "Engine/World.h"

void UGASquadSubsystem::RegisterAI(AGAAIController* AI)
{
	if (!AI) { return; }
	const FName SquadId = AI->GetSquadId();
	TArray<FSquadMember>& Members = Squads.FindOrAdd(SquadId);

	FSquadMember NewMember;
	NewMember.Controller = AI;
	Members.Add(NewMember);
	AssignRoles(SquadId);
}

void UGASquadSubsystem::UnregisterAI(AGAAIController* AI)
{
	if (!AI) { return; }
	if (TArray<FSquadMember>* Members = Squads.Find(AI->GetSquadId()))
	{
		Members->RemoveAll([AI](const FSquadMember& Member) { return Member.Controller.Get() == AI; });
		AssignRoles(AI->GetSquadId());
	}
}

void UGASquadSubsystem::AssignRoles(FName SquadId)
{
	TArray<FSquadMember>* Members = Squads.Find(SquadId);
	if (!Members) { return; }

	// Weighted round-robin (Tech Arch 3.6): first=Anchor, second=Flanker, third=Suppressor,
	// then cycle Flanker/Suppressor for larger squads.
	int32& Cursor = RoleCursor.FindOrAdd(SquadId);
	for (FSquadMember& Member : *Members)
	{
		switch (Cursor++ % 4)
		{
		case 0: Member.Role = ESquadRole::Anchor; break;
		case 1: Member.Role = ESquadRole::Flanker; break;
		case 2: Member.Role = ESquadRole::Suppressor; break;
		case 3: Member.Role = ESquadRole::Flanker; break;
		}
	}
}

ESquadRole UGASquadSubsystem::GetRoleFor(AGAAIController* AI) const
{
	if (!AI) { return ESquadRole::Anchor; }
	if (const TArray<FSquadMember>* Members = Squads.Find(AI->GetSquadId()))
	{
		for (const FSquadMember& Member : *Members)
		{
			if (Member.Controller.Get() == AI) { return Member.Role; }
		}
	}
	return ESquadRole::Anchor;
}

void UGASquadSubsystem::SetSquadState(FName SquadId, ESquadAIState NewState)
{
	ESquadAIState& State = SquadStates.FindOrAdd(SquadId);
	if (State == NewState) { return; }
	State = NewState;
	OnSquadStateChangedDelegate.Broadcast(SquadId, NewState);
}

ESquadAIState UGASquadSubsystem::GetSquadState(FName SquadId) const
{
	const ESquadAIState* Found = SquadStates.Find(SquadId);
	return Found ? *Found : ESquadAIState::Patrol;
}

void UGASquadSubsystem::ReportPlayerSeen(FName SquadId, AActor* PlayerActor, FVector Location)
{
	LastKnownPlayerPos.Add(SquadId, Location);
	if (GetSquadState(SquadId) != ESquadAIState::Combat)
	{
		SetSquadState(SquadId, ESquadAIState::Combat);
		Bark(SquadId, TEXT("ContactSpotted"), Location);
	}
}

void UGASquadSubsystem::ReportNoiseHeard(FName SquadId, FVector Location)
{
	if (GetSquadState(SquadId) == ESquadAIState::Combat) { return; }
	LastKnownPlayerPos.Add(SquadId, Location);
	SetSquadState(SquadId, ESquadAIState::Suspicious);
	Bark(SquadId, TEXT("HeardSomething"), Location);
}

FVector UGASquadSubsystem::SampleFlankPoint(FName SquadId, AActor* PlayerActor)
{
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav) { return FVector::ZeroVector; }

	const FVector* LKP = LastKnownPlayerPos.Find(SquadId);
	const FVector Base = LKP ? *LKP : (PlayerActor ? PlayerActor->GetActorLocation() : FVector::ZeroVector);

	// Sample a reachable point 4-8 m off the player's lateral arcs (120-degree window).
	FNavLocation Out;
	const FVector Lateral = FVector::CrossProduct(FVector::UpVector,
		PlayerActor ? PlayerActor->GetActorForwardVector() : FVector::ForwardVector).GetSafeNormal();
	const FVector Candidate = Base + Lateral * FMath::FRandRange(400.f, 800.f) * (FMath::RandBool() ? 1.f : -1.f);
	if (Nav->GetRandomReachablePointInRadius(Candidate, 200.f, Out))
	{
		return Out.Location;
	}
	return Base;
}

TArray<FVector> UGASquadSubsystem::GetSearchRing(FName SquadId)
{
	TArray<FVector> Points;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav) { return Points; }

	const FVector* LKP = LastKnownPlayerPos.Find(SquadId);
	const FVector Base = LKP ? *LKP : FVector::ZeroVector;

	// Expanding ring 8/16/24 m, 4 points each (Tech Arch 3.6 search pattern).
	const float Radii[] = { 800.f, 1600.f, 2400.f };
	for (float Radius : Radii)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			const float Angle = FMath::DegreesToRadians(90.f * i + FMath::FRandRange(-30.f, 30.f));
			const FVector Probe = Base + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius;
			FNavLocation Out;
			if (Nav->GetRandomReachablePointInRadius(Probe, 150.f, Out))
			{
				Points.Add(Out.Location);
			}
		}
	}
	return Points;
}

void UGASquadSubsystem::NotifyMemberDown(FName SquadId, AGAAIController* DownController)
{
	UnregisterAI(DownController);
	if (GetSquadState(SquadId) == ESquadAIState::Combat)
	{
		// Squads break under casualties when two or more members are down.
		if (TArray<FSquadMember>* Members = Squads.Find(SquadId))
		{
			if (Members->Num() <= 1)
			{
				SetSquadState(SquadId, ESquadAIState::Broken);
				Bark(SquadId, TEXT("SquadBroken"), DownController ? DownController->GetActorLocation() : FVector::ZeroVector);
			}
		}
	}
}

void UGASquadSubsystem::Bark(FName SquadId, FName LineKey, FVector Location)
{
	OnSquadBarkedDelegate.Broadcast(SquadId, LineKey, Location);
}
