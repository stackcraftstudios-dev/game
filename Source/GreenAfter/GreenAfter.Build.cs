// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
using UnrealBuildTool;

public class GreenAfter : ModuleRules
{
	public GreenAfter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore",
			"EnhancedInput",
			"AIModule", "GameplayTasks", "NavigationSystem",
			"PhysicsCore", "Chaos", "ChaosVehicles",
			"UMG", "Niagara",
			"ProceduralMeshComponent",
			"GameplayTags"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate", "SlateCore"
		});
	}
}
