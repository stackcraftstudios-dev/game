// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "AI/GAAIController.h"
#include "AI/GASquadSubsystem.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "GameFramework/Pawn.h"

// Blackboard keys (single source of truth for C++ + BT assets).
const FName AGAAIController::BB_TargetActor = TEXT("TargetActor");
const FName AGAAIController::BB_LastKnownLocation = TEXT("LastKnownLocation");
const FName AGAAIController::BB_SquadState = TEXT("SquadState");

AGAAIController::AGAAIController()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SetPerceptionComponent(*Perception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));

	// Perception values are code-built so designers can't mistune them (Tech Arch 3.6).
	SightConfig->SightRadius = 3000.f;                     // 30 m
	SightConfig->LoseSightRadius = 3600.f;
	SightConfig->PeripheralVisionAngleDegrees = 70.f;      // +15 m effective if flashlight hits (SetFlashlit)
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	SightConfig->AutoSuccessRange = 500.f;

	HearingConfig->HearingRange = 6000.f;                  // shaped by noise loudness + tag
	HearingConfig->bUseLoSForHearing = false;

	Perception->ConfigureSense(*SightConfig);
	Perception->ConfigureSense(*HearingConfig);
	Perception->SetDominantSense(UAISense_Sight::StaticClass());
}

void AGAAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (BehaviorTree)
	{
		RunBehaviorTree(BehaviorTree);
	}
}

void AGAAIController::OnUnPossess()
{
	Super::OnUnPossess();
}

void AGAAIController::BeginPlay()
{
	Super::BeginPlay();

	Perception->OnTargetPerceptionUpdated.AddDynamic(this, &AGAAIController::OnTargetPerceptionUpdated);

	if (UGASquadSubsystem* Squads = GetWorld()->GetSubsystem<UGASquadSubsystem>())
	{
		Squads->RegisterAI(this);
	}
}

void AGAAIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGASquadSubsystem* Squads = GetWorld()->GetSubsystem<UGASquadSubsystem>())
	{
		Squads->UnregisterAI(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AGAAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Actor) { return; }

	UGASquadSubsystem* Squads = GetWorld()->GetSubsystem<UGASquadSubsystem>();
	if (!Squads) { return; }

	if (Stimulus.WasSuccessfullySensed() && Stimulus.Tag == NAME_None)
	{
		// Sight: shared LKP + Combat escalation.
		if (GetBlackboardComponent())
		{
			GetBlackboardComponent()->SetValueAsObject(BB_TargetActor, Actor);
			GetBlackboardComponent()->SetValueAsVector(BB_LastKnownLocation, Actor->GetActorLocation());
		}
		Squads->ReportPlayerSeen(SquadId, Actor, Actor->GetActorLocation());
	}
	else if (!Stimulus.WasSuccessfullySensed())
	{
		// Lost sight: hold LKP, drop target, escalate to Search.
		if (GetBlackboardComponent())
		{
			GetBlackboardComponent()->ClearValue(BB_TargetActor);
			GetBlackboardComponent()->SetValueAsVector(BB_LastKnownLocation, Stimulus.StimulusLocation);
		}
		Squads->SetSquadState(SquadId, ESquadAIState::Search);
	}
	else if (Stimulus.Tag != NAME_None)
	{
		// Hearing stimulus (tagged by UGANoiseEmitter): investigate LKP.
		if (GetBlackboardComponent())
		{
			GetBlackboardComponent()->ClearValue(BB_TargetActor);
			GetBlackboardComponent()->SetValueAsVector(BB_LastKnownLocation, Stimulus.StimulusLocation);
		}
		Squads->ReportNoiseHeard(SquadId, Stimulus.StimulusLocation);
	}

	if (GetBlackboardComponent())
	{
		GetBlackboardComponent()->SetValueAsEnum(BB_SquadState,
			static_cast<uint8>(Squads->GetSquadState(SquadId)));
	}
}

void AGAAIController::Bark(FName LineKey) const
{
	if (UGASquadSubsystem* Squads = GetWorld()->GetSubsystem<UGASquadSubsystem>())
	{
		const APawn* MyPawn = GetPawn();
		Squads->Bark(SquadId, LineKey, MyPawn ? MyPawn->GetActorLocation() : FVector::ZeroVector);
	}
}
