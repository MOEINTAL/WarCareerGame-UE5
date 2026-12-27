using UnrealBuildTool;
using System.Collections.Generic;

public class WarCareerGameEditorTarget : TargetRules
{
	public WarCareerGameEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("WarCareerGame");
	}
}
