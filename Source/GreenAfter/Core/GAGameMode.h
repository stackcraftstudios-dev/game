// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Game mode: wire the GA player controller + character. Override DefaultPawnClass
// to BP_GACharacter via DefaultGame.ini or a BP subclass (docs/06).
#pragma once

#include "GameFramework/GameModeBase.h"
#include "GAGameMode.generated.h"

UCLASS()
class GREENAFTER_API AGAGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGAGameMode();

	/** Chapter id written into saves on checkpoint (e.g. "Ch1_StaticInTheValley"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GA")
	FName ChapterName = TEXT("Ch1_StaticInTheValley");
};
