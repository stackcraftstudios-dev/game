// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Enemy AI controller: perception (sight 30 m / 70 deg, hearing shaped by noise
// loudness), squad registration, blackboard keys for the BT (Tech Arch 3.6).
#pragma once

#include "AIController.h"
#include "GAAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;
class UBehaviorTree;
class UGAHealthComponent;

UCLASS()
class GREENAFTER_API AGAAIController : public AAIController
{
	GENERATED_BODY()

public:
	AGAAIController();

	/** Squad key for UGASquadSubsystem. */
	UFUNCTION(BlueprintPure, Category = "GA|AI") FName GetSquadId() const { return SquadId; }
	UFUNCTION(BlueprintCallable, Category = "GA|AI") void Bark(FName LineKey) const;

	/** Flashlight spotlight extends effective sight +15 m when the beam hits this NPC (GDD 4.2). */
	void SetFlashlit(bool bNewFlashlit) { bFlashlit = bNewFlashlit; }

	static const FName BB_TargetActor;
	static const FName BB_LastKnownLocation;
	static const FName BB_SquadState;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, struct FAIStimulus Stimulus);

	UPROPERTY(EditAnywhere, Category = "GA|AI") FName SquadId = TEXT("PatrolA");
	UPROPERTY(EditAnywhere, Category = "GA|AI") TObjectPtr<UBehaviorTree> BehaviorTree;

	UPROPERTY(VisibleAnywhere, Category = "GA|AI") TObjectPtr<UAIPerceptionComponent> Perception;
	UPROPERTY() TObjectPtr<UAISenseConfig_Sight> SightConfig;
	UPROPERTY() TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	bool bFlashlit = false;
};
