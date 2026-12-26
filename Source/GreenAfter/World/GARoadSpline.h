// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Spline-driven road ribbon builder (Tech Arch 3.4): banking from curvature, UV
// layout for lane markings, landscape conform, physical-material grip assignment.
// Editor workflow: place, edit spline points, "Conform To Landscape", "Build Road".
#pragma once

#include "GameFramework/Actor.h"
#include "GARoadSpline.generated.h"

class USplineComponent;
class UProceduralMeshComponent;
class UPhysicalMaterial;

UCLASS()
class GREENAFTER_API AGARoadSpline : public AActor
{
	GENERATED_BODY()

public:
	AGARoadSpline();

	UPROPERTY(VisibleAnywhere, Category = "GA|Road") TObjectPtr<USplineComponent> Spline;
	UPROPERTY(VisibleAnywhere, Category = "GA|Road") TObjectPtr<UProceduralMeshComponent> RoadMesh;

	/** Full road width (cm). Interstate: 1480 (2x3.7 m lanes + shoulders handled by material UVs). */
	UPROPERTY(EditAnywhere, Category = "GA|Road") float Width = 700.f;
	/** Max banking on curves (degrees) — GDD cap 6 degrees. */
	UPROPERTY(EditAnywhere, Category = "GA|Road") float BankMaxDegrees = 6.f;
	/** Segment resample length (cm) — lower = smoother curves, more verts. */
	UPROPERTY(EditAnywhere, Category = "GA|Road") float SegmentLength = 400.f;
	/** UV V-scale: texture repeats every 4 m for dashed center-line layout. */
	UPROPERTY(EditAnywhere, Category = "GA|Road") float UVScale = 0.25f;
	/** Road surface physical material (drives tire grip via the effects component table). */
	UPROPERTY(EditAnywhere, Category = "GA|Road") TObjectPtr<UPhysicalMaterial> PhysMaterial;
	/** Vertical offset applied when conforming (raise road slightly above terrain). */
	UPROPERTY(EditAnywhere, Category = "GA|Road") float ConformZOffset = 15.f;

	/** Trace every spline point down to the landscape and snap its Z. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "GA|Road")
	void ConformToLandscape();

	/** Generate the ribbon mesh with collision + phys material. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "GA|Road")
	void BuildRoad();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
};
