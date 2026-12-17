using UnrealBuildTool;
using System.Collections.Generic;

public class OpenTrainSimulatorTarget : TargetRules
{
	public OpenTrainSimulatorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "OTCore", "OTGame" });
	}
}
