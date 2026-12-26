// Copyright (c) Stackcraft Studios. THE GREEN AFTER. Editor-only module shell.
// Editor conveniences (road building menus, PCG validation) live here as they are added.
#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FGreenAfterEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
