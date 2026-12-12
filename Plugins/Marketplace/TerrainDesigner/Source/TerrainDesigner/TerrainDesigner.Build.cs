// Copyright 2026 Anjo. All Rights Reserved.


using UnrealBuildTool;

public class TerrainDesigner : ModuleRules
{
    public TerrainDesigner(ReadOnlyTargetRules Target)
        : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core"
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "ApplicationCore",
                "InputCore",
                "Slate",
                "SlateCore",
                "ToolMenus",
                "LevelEditor",
                "UnrealEd",
                "EditorFramework",
                "AssetDefinition",
                "GraphEditor",
                "ProceduralMeshComponent",
                "Landscape",
                "Foliage", // LandscapeEdit.h includes InstancedFoliageActor.h
                "PropertyEditor",
                "ContentBrowser",
                "ImageCore",
                "DesktopPlatform",
                "TerrainDesignerCompute",
                "PCG",
                "DeveloperSettings"
            }
        );
    }
}
