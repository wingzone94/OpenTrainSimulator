using UnrealBuildTool;

public class OTGame : ModuleRules
{
	public OTGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivatePCHHeaderFile = "Private/OTGamePCH.h";
		CppStandard = CppStandardVersion.Cpp17;

		if (Target.Platform == UnrealTargetPlatform.Mac)
		{
			PublicFrameworks.AddRange(new string[] { "Metal", "QuartzCore", "AppKit" });
		}
		if (Target.Platform == UnrealTargetPlatform.Win64)
			PublicSystemLibraries.Add("Comdlg32.lib");
		bool WithBve = System.Environment.GetEnvironmentVariable("OT_ENABLE_BVE_PLUGIN") != "OFF";
		PrivateDefinitions.Add("OT_WITH_BVE=" + (WithBve ? "1" : "0"));
		if (WithBve)
		{
			PrivateIncludePathModuleNames.Add("OTBve");
			DynamicallyLoadedModuleNames.Add("OTBve");
		}
		RuntimeDependencies.Add("$(ProjectDir)/Data/Slice/kurihama_zushi_slice.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Routes/yokosuka_sobu_network.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Routes/yokosuka_local.json", StagedFileType.UFS);
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"RenderCore",
			"RHI", "InputCore",
			"OTCore"
		});
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"UnrealEd",
				"RawMesh",
				"ImageWrapper",
				"AssetRegistry"
			});
		}
	}
}
