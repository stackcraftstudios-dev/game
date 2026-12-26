// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Core/GAPlayerController.h"
#include "UI/GAHUDWidget.h"
#include "Blueprint/UserWidget.h"

AGAPlayerController::AGAPlayerController()
{
	bShowMouseCursor = false;
}

void AGAPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (HUDClass && !HUDWidget && IsLocalController())
	{
		HUDWidget = CreateWidget<UGAHUDWidget>(this, HUDClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport();
		}
	}
}

void AGAPlayerController::RaiseMap()
{
	// Map screen lives in the widget layer; single-player may pause (GDD 6).
	BP_OpenMapScreen();
}
