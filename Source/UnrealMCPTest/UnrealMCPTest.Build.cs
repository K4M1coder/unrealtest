using UnrealBuildTool;

public class UnrealMCPTest : ModuleRules
{
	public UnrealMCPTest(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "Json", "ProceduralMeshComponent", "EnhancedInput", "Niagara", "ChaosVehicles", "HairStrandsCore", "AudioMixer", "PCG", "MeshDescription", "StaticMeshDescription", "ImageCore", "RenderCore", "RHI", "MassEntity", "MassCore", "MotionWarping", "UnrealMCPTestBoot" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "GeometryCollectionEngine", "Chaos" });
		if (Target.Platform == UnrealTargetPlatform.Win64)
			PublicSystemLibraries.Add("winmm.lib");   // joysticks (PlanetSticks)
		if (Target.bBuildEditor)
			PrivateDependencyModuleNames.AddRange(new string[] { "FractureEngine", "DataflowCore", "AssetRegistry" });
	}
}
