// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Squad coordination (Tech Arch 3.6): <= 6 members, roles Anchor/Flanker/Suppressor,
// shared last-known-player position, escalating states, voiced comms barks (player intel).
#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "GASquadSubsystem.generated.h"

class AGAAIController;

UENUM(BlueprintType)
enum class ESquadRole : uint8
{
	Anchor,
	Flanker,
	Suppressor
};

UENUM(BlueprintType)
enum class ESquadAIState : uint8
{
	Patrol,
	Suspicious,
	Search,
	Combat,
	Broken
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSquadStateChanged, FName, SquadId, ESquadAIState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSquadBarked, FName, SquadId, FName, LineKey, FVector, Location);

UCLASS()
class GREENAFTER_API UGASquadSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterAI(AGAAIController* AI);
	void UnregisterAI(AGAAIController* AI);

	UFUNCTION(BlueprintCallable, Category = "GA|AI")
	void SetSquadState(FName SquadId, ESquadAIState NewState);

	UFUNCTION(BlueprintPure, Category = "GA|AI")
	ESquadAIState GetSquadState(FName SquadId) const;

	/** Sight update from a member: refreshes shared LKP + escalates state to Combat. */
	void ReportPlayerSeen(FName SquadId, AActor* PlayerActor, FVector Location);

	/** Hearing update: escalate to Suspicious and set LKP for investigation. */
	void ReportNoiseHeard(FName SquadId, FVector Location);

	/** Navmesh-sampled flank point on a 120-degree arc around the LKP (Tech Arch 3.6). */
	UFUNCTION(BlueprintCallable, Category = "GA|AI")
	FVector SampleFlankPoint(FName SquadId, AActor* PlayerActor);

	/** Expanding-ring search points around the LKP (8/16/24 m) for the BT Search branch. */
	UFUNCTION(BlueprintCallable, Category = "GA|AI")
	TArray<FVector> GetSearchRing(FName SquadId);

	void NotifyMemberDown(FName SquadId, AGAAIController* DownController);

	/** Voiced comms — audible to the player, so AI comms are gameplay intel (GDD 4.2). */
	UFUNCTION(BlueprintCallable, Category = "GA|AI")
	void Bark(FName SquadId, FName LineKey, FVector Location);

	ESquadRole GetRoleFor(AGAAIController* AI) const;

	UPROPERTY(BlueprintAssignable, Category = "GA|AI") FOnSquadStateChanged OnSquadStateChangedDelegate;
	UPROPERTY(BlueprintAssignable, Category = "GA|AI") FOnSquadBarked OnSquadBarkedDelegate;

private:
	struct FSquadMember
	{
		TWeakObjectPtr<AGAAIController> Controller;
		ESquadRole Role = ESquadRole::Anchor;
	};

	TMap<FName, TArray<FSquadMember>> Squads;
	TMap<FName, FVector> LastKnownPlayerPos;
	TMap<FName, ESquadAIState> SquadStates;
	TMap<FName, int32> RoleCursor;

	void AssignRoles(FName SquadId);
};
