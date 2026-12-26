using UnrealBuildTool;

public class UnrealMCPTestBoot : ModuleRules
{
	public UnrealMCPTestBoot(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.Add("Core");
		if (Target.Platform == UnrealTargetPlatform.Win64)
			PublicSystemLibraries.Add("dxgi.lib");
	}
}
