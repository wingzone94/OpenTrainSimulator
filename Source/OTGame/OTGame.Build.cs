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
			// The 4.27 Mac offline mixer lacks the native Core Audio codec.
			PrivateDependencyModuleNames.Add("Vorbis");
			PublicFrameworks.AddRange(new string[] { "Metal", "QuartzCore", "AppKit", "IOKit", "CoreAudio" });
			// Controller input and touch. Each use is guarded by the system version.
			PublicWeakFrameworks.AddRange(new string[] { "GameController", "CoreHaptics" });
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
		// Runtime 3268F data is kept outside the shared route pak.
		foreach (var Body in new string[] { "End", "Rear", "Mid", "Pan", "Leaf" })
			RuntimeDependencies.Add("$(ProjectDir)/Data/Od3000/" + Body + ".otm", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Coastal/*.otm", StagedFileType.NonUFS);
			RuntimeDependencies.Add("$(ProjectDir)/Data/Slice/kurihama_zushi_slice.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Routes/yokosuka_sobu_network.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Routes/yokosuka_local.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Routes/CabMap.bin", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Data/Haptics/PadBank.bin", StagedFileType.UFS);
		// Local, pinned OFL originals. Include the licenses with every staged package.
		foreach (var Face in new [] { "Inter-Bold.ttf", "Inter-SemiBold.ttf", "Inter-OFL.txt",
				"NotoSansJP-Medium.otf", "NotoSansJP-Bold.otf", "NotoSansJP-OFL.txt", "MPLUS1p-OFL.txt" })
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
				"Json",
				"RawMesh",
				"ImageWrapper",
				"AssetRegistry"
			});
		}
	}
}
