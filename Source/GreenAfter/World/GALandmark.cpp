// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "World/GALandmark.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

ALALandmark::ALALandmark()
{
	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(RootScene);

	PrimaryActorTick.bCanEverTick = false;
}
