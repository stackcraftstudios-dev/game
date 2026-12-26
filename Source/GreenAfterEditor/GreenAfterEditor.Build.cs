// Copyright (c) Stackcraft Studios. THE GREEN AFTER. Editor-only module.
using UnrealBuildTool;

public class GreenAfterEditor : ModuleRules
{
	public GreenAfterEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine",
			"GreenAfter"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd", "Projects"
		});
	}
}
