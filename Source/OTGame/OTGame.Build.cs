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
			PublicFrameworks.AddRange(new string[] { "Metal", "QuartzCore", "AppKit", "IOKit" });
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
        // This pack is produced locally from attributed Commons files only.
        if (System.IO.File.Exists(System.IO.Path.Combine(ModuleDirectory, "../../Data/Transit/transfer.oticons")))
            RuntimeDependencies.Add("$(ProjectDir)/Data/Transit/transfer.oticons", StagedFileType.UFS);
		// Local, pinned OFL originals. Include the licenses with every staged package.
		foreach (var Face in new [] { "Inter-Bold.ttf", "Inter-SemiBold.ttf", "Inter-OFL.txt",
				"NotoSansJP-Medium.otf", "NotoSansJP-OFL.txt", "MPLUS1p-Bold.ttf", "MPLUS1p-OFL.txt" })
			RuntimeDependencies.Add("$(ProjectDir)/Data/Fonts/" + Face, StagedFileType.UFS);
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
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
