using UnrealBuildTool;
using System.Collections.Generic;

public class WarCareerGameTarget : TargetRules
{
	public WarCareerGameTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("WarCareerGame");
	}
}
