using UnrealBuildTool;
using System.IO;

public class OTBve : ModuleRules
{
    public OTBve(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        CppStandard = CppStandardVersion.Cpp17;
        bEnableExceptions = false;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "OTCore" });
        PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "../../Plugins/OTBve/Public"));
        if (Target.Platform == UnrealTargetPlatform.Mac)
            PublicSystemLibraries.Add("iconv");
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.Add("ntdll.lib");
    }
}
