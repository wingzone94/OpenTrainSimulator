using UnrealBuildTool;

public class OTCore : ModuleRules
{
	public OTCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		CppStandard = CppStandardVersion.Cpp17;
		bEnableExceptions = false;

		// OTCore has zero dependency on UObject, rendering, file I/O, or plugins.
		// Core is linked only for IMPLEMENT_MODULE when built inside Unreal Engine.
		PrivateDependencyModuleNames.AddRange(new string[] { "Core" });
		PublicDefinitions.Add("OTCORE_UE_MODULE=1");
	}
}
