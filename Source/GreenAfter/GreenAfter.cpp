// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "GreenAfter.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogGreenAfter);

void FGreenAfterModule::StartupModule()
{
	UE_LOG(LogGreenAfter, Log, TEXT("THE GREEN AFTER: game module started"));
}

void FGreenAfterModule::ShutdownModule()
{
}

IMPLEMENT_PRIMARY_GAME_MODULE(FGreenAfterModule, GreenAfter, "GreenAfter");
