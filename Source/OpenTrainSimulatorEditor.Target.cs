using UnrealBuildTool;
using System.Collections.Generic;

public class OpenTrainSimulatorEditorTarget : TargetRules
{
	public OpenTrainSimulatorEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "OTCore", "OTGame" });
	}
}
