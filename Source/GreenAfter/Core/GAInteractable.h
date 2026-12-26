// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
// Interface for anything the player can press E on: caches, doors, vendors, siphons,
// radio relays, winch points. Implement in C++ or Blueprint actors.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GAInteractable.generated.h"

class AGACharacter;

UINTERFACE(MinimalAPI, BlueprintType)
class UGAInteractable : public UInterface
{
	GENERATED_BODY()
};

class GREENAFTER_API IGAInteractable
{
	GENERATED_BODY()

public:
	/** Short prompt shown in the HUD chip, e.g. "Siphon fuel" / "Crank relay (60s)". */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GA|Interact")
	FString GetInteractPrompt();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GA|Interact")
	bool CanInteract(AGACharacter* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "GA|Interact")
	void Interact(AGACharacter* Interactor);
};
