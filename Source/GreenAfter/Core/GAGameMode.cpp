// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
#include "Core/GAGameMode.h"
#include "Core/GACharacter.h"
#include "Core/GAPlayerController.h"

AGAGameMode::AGAGameMode()
{
	PlayerControllerClass = AGAPlayerController::StaticClass();
	// Grey-box default: the pure C++ character works without an AnimBP (mesh will T-pose).
	// Assign BP_GACharacter in DefaultGame.ini (DefaultPawnClass) or via a BP subclass.
	DefaultPawnClass = AGACharacter::StaticClass();
	bStartPlayerAsSpectator = false;
}
