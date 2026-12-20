using UnrealBuildTool;

public class CodexMCPTest : ModuleRules
{
	public CodexMCPTest(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ApplicationCore", "Json", "ProceduralMeshComponent", "EnhancedInput", "Niagara", "ChaosVehicles", "HairStrandsCore", "AudioMixer", "PCG", "MeshDescription", "StaticMeshDescription", "ImageCore", "RenderCore", "RHI" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "GeometryCollectionEngine", "Chaos" });
		if (Target.bBuildEditor)
			PrivateDependencyModuleNames.AddRange(new string[] { "FractureEngine", "DataflowCore", "AssetRegistry" });
	}
}
