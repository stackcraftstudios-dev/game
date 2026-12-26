// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// The signature mechanic (P3): hold Survey to render landmark sightlines; landmarks
// with line-of-sight get inked into the paper map via UGAWorldStateSubsystem.
#pragma once

#include "Components/ActorComponent.h"
#include "GASurveyComponent.generated.h"

class ALALandmark;
class UGAWorldStateSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLandmarkInked, FName, LandmarkId);

UCLASS(ClassGroup = (GA), meta = (BlueprintSpawnableComponent))
class GREENAFTER_API UGASurveyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGASurveyComponent();

	UFUNCTION(BlueprintCallable, Category = "GA|Survey")
	void SetSurveying(bool bNewSurveying);

	UFUNCTION(BlueprintPure, Category = "GA|Survey") bool IsSurveying() const { return bSurveying; }

	/** Fired for every landmark that just became inked (HUD ink-splat VFX + Wren barks). */
	UPROPERTY(BlueprintAssignable, Category = "GA|Survey") FOnLandmarkInked OnLandmarkInked;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	bool HasLineOfSight(const ALALandmark* Landmark) const;

	/** Max survey distance (cm) — Explorer tree "Cartographer's Eye" raises it. */
	UPROPERTY(EditDefaultsOnly, Category = "GA|Survey") float SurveyRange = 150000.f;

	bool bSurveying = false;
	TArray<TWeakObjectPtr<ALALandmark>> Landmarks;
	TWeakObjectPtr<UGAWorldStateSubsystem> WorldState;
};
