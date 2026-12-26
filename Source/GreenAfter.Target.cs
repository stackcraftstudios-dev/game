// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
using UnrealBuildTool;
using System.Collections.Generic;

public class GreenAfterTarget : TargetRules
{
	public GreenAfterTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.Add("GreenAfter");
	}
}
