// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "World/GARoadSpline.h"
#include "Components/SplineComponent.h"
#include "ProceduralMeshComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "Engine/World.h"

AGARoadSpline::AGARoadSpline()
{
	PrimaryActorTick.bCanEverTick = false;

	Spline = CreateDefaultSubobject<USplineComponent>(TEXT("Spline"));
	SetRootComponent(Spline);
	Spline->SetDrawColor(FColor::Orange);

	RoadMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RoadMesh"));
	RoadMesh->SetupAttachment(Spline);
	RoadMesh->SetMobility(EComponentMobility::Static);
	RoadMesh->bUseComplexAsSimpleCollision = false;
	RoadMesh->SetCollisionProfileName(TEXT("BlockAll"));
	RoadMesh->bCastShadowAsTwoSided = false;
}

void AGARoadSpline::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Keep the mesh frozen during spline edits; Build Road is an explicit editor action
	// (construction-time rebuilds fight the editor when points are being dragged).
}

void AGARoadSpline::ConformToLandscape()
{
	const int32 NumPoints = Spline->GetNumberOfSplinePoints();
	for (int32 i = 0; i < NumPoints; ++i)
	{
		const FVector PointLoc = Spline->GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GARoadConform), /*bTraceComplex*/ true);
		Params.AddIgnoredActor(this);
		if (GetWorld()->LineTraceSingleByChannel(Hit, PointLoc + FVector(0.f, 0.f, 1000.f),
			PointLoc - FVector(0.f, 0.f, 10000.f), ECC_Visibility, Params))
		{
			FVector Snapped = Hit.ImpactPoint + FVector(0.f, 0.f, ConformZOffset);
			Spline->SetLocationAtSplinePoint(i, Snapped, ESplineCoordinateSpace::World);
		}
	}
	Spline->UpdateSpline();
}

void AGARoadSpline::BuildRoad()
{
	const float TotalLength = Spline->GetSplineLength();
	const int32 Steps = FMath::Max(2, FMath::CeilToInt(TotalLength / SegmentLength));

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FProcMeshTangent> Tangents;

	const float HalfWidth = Width * 0.5f;
	float VAccum = 0.f;
	FVector PrevCenter = Spline->GetLocationAtDistanceAlongSpline(0.f, ESplineCoordinateSpace::Local);

	for (int32 i = 0; i <= Steps; ++i)
	{
		const float Dist = FMath::Min(static_cast<float>(i) * SegmentLength, TotalLength);
		const FTransform Xf = Spline->GetTransformAtDistanceAlongSpline(Dist, ESplineCoordinateSpace::Local);
		const FVector Center = Xf.GetLocation();
		const FVector Fwd = Xf.GetRotation().GetForwardVector();
		const FVector Right = Xf.GetRotation().GetRightVector();

		// Bank from curvature: angle to the forward direction one segment ahead,
		// signed by turn direction, clamped to BankMaxDegrees (GDD cap 6 degrees).
		const float NextDist = FMath::Min(Dist + SegmentLength, TotalLength);
		const FVector NextFwd = Spline->GetDirectionAtDistanceAlongSpline(NextDist, ESplineCoordinateSpace::Local);
		const float CurvatureDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Fwd, NextFwd), -1.f, 1.f)));
		const float BankSign = (FVector::CrossProduct(Fwd, NextFwd).Z < 0.f) ? -1.f : 1.f;
		const float BankDeg = FMath::Clamp(CurvatureDeg * 2.f, 0.f, BankMaxDegrees) * BankSign;
		const FQuat BankRot(Fwd, FMath::DegreesToRadians(BankDeg));
		const FVector RightBanked = BankRot.RotateVector(Right);

		VAccum += FVector::Dist(PrevCenter, Center);
		PrevCenter = Center;

		const int32 BaseIndex = Vertices.Num();
		Vertices.Add(Center - RightBanked * HalfWidth);
		Vertices.Add(Center + RightBanked * HalfWidth);
		Normals.Add(FVector::UpVector);
		Normals.Add(FVector::UpVector);
		UVs.Add(FVector2D(0.f, VAccum * UVScale));
		UVs.Add(FVector2D(1.f, VAccum * UVScale));
		Tangents.Add(FProcMeshTangent(Fwd, FVector::UpVector));
		Tangents.Add(FProcMeshTangent(Fwd, FVector::UpVector));

		if (i > 0)
		{
			// Up-facing winding: (left_i, left_{i+1}, right_i) and (right_i, left_{i+1}, right_{i+1})
			const int32 A = BaseIndex - 2;
			Triangles.Append({ A, BaseIndex, A + 1, A + 1, BaseIndex, BaseIndex + 1 });
		}
	}

	RoadMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, {}, Tangents, /*bCreateCollision*/ true);
	if (BodySetup* Setup = RoadMesh->GetBodySetup())
	{
		Setup->PhysMaterial = PhysMaterial;   // tire grip source of truth
	}
	RoadMesh->UpdateCollision();

	UE_LOG(LogTemp, Log, TEXT("RoadSpline '%s': built %d segments, %.1f m"), *GetName(), Steps, TotalLength / 100.f);
}
