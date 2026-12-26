// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Survey landmark (fire towers, spires, ridge tops). Sightlines from the player
// while Survey is held ink this landmark into the paper map (GDD 4.5).
#pragma once

#include "GameFramework/Actor.h"
#include "GALandmark.generated.h"

UCLASS()
class GREENAFTER_API ALALandmark : public AActor
{
	GENERATED_BODY()

public:
	ALALandmark();

	UPROPERTY(VisibleAnywhere, Category = "GA|Landmark") TObjectPtr<USceneComponent> RootScene;
	/** Optional visual (tower mesh etc.) — pure gameplay use can leave it empty. */
	UPROPERTY(VisibleAnywhere, Category = "GA|Landmark") TObjectPtr<UStaticMeshComponent> VisualMesh;

	/** Stable id used by the map + save systems. */
	UPROPERTY(EditAnywhere, Category = "GA|Landmark") FName LandmarkId = TEXT("LM_AshfallRelay");
	UPROPERTY(EditAnywhere, Category = "GA|Landmark") FText DisplayName;
	/** Max distance (cm) from which this landmark can be surveyed. */
	UPROPERTY(EditAnywhere, Category = "GA|Landmark") float SightRange = 150000.f;

	UFUNCTION(BlueprintPure, Category = "GA|Landmark") FName GetLandmarkId() const { return LandmarkId; }
	UFUNCTION(BlueprintPure, Category = "GA|Landmark") FText GetDisplayName() const { return DisplayName; }
};
