// Copyright 2026 Anjo. All Rights Reserved.

using UnrealBuildTool;

// GPU compute shaders for heavy Terrain Designer nodes. Loaded at PostConfigInit
// so the plugin shader directory is registered before global shaders compile.
public class TerrainDesignerCompute : ModuleRules
{
    public TerrainDesignerCompute(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] { "Core" });
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "CoreUObject",
            "Engine",
            "RenderCore",
            "RHI",
            "Projects"
        });
    }
}
