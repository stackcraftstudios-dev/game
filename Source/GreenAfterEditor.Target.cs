// Copyright (c) Stackcraft Studios. THE GREEN AFTER.
using UnrealBuildTool;
using System.Collections.Generic;

public class GreenAfterEditorTarget : TargetRules
{
	public GreenAfterEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
		ExtraModuleNames.AddRange(new string[] { "GreenAfter", "GreenAfterEditor" });
	}
}
