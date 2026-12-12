// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"
#include "Hydrology/TerrainHydrology.h"

class UTerrainDesignerGraphAsset;

// Getting a built terrain out of the graph: files, textures for PCG, UE Water bodies.
namespace TerrainDesignerExport
{
    struct FMaskLayer
    {
        FString Name;
        FTerrainHeightfield Mask;
        bool b16Bit = false;
        bool bGenerateMips = false;
    };

    // <Folder>/<BaseName>_Height.r16 + .png (16-bit), one 8-bit PNG per mask, and
    // <BaseName>_ImportSettings.txt with the Landscape scale / location to use.
    bool WriteFiles(const UTerrainDesignerGraphAsset* Asset, const FString& Folder, const FTerrainHeightfield& Height,
        const TArray<FMaskLayer>& Masks, const FTerrainDesignerEvalContext& Context, FString& OutMessage);

    // Grayscale UTexture2D assets in <graph folder>/<graph>_Masks (for PCG Texture Data, materials...).
    bool CreateMaskTextures(UTerrainDesignerGraphAsset* Asset, const TArray<FMaskLayer>& Masks, FString& OutMessage);

    // Water body shapes in graph space: XY meters from the terrain center, Z world meters.
    struct FRiverShape
    {
        TArray<FVector3f> Points;
        TArray<float> WidthMeters;
        TArray<float> DepthMeters;
    };
    struct FLakeShape
    {
        TArray<FVector2f> Outline;
        float LevelMeters = 0.0f;
    };
    struct FWaterShapes
    {
        TArray<FRiverShape> Rivers;
        TArray<FLakeShape> Lakes;
        TArray<FLakeShape> Oceans; // outline = the land the ocean surrounds
    };

    // Worker thread. River paths from the Rivers node's input (same network it carves).
    bool BuildRiverShapes(const FTerrainHeightfield& Input, const FTerrainHeightfield* Headwaters,
        const FTerrainDesignerEvalContext& Context, const TerrainHydrology::FRiverParams& Params,
        float BaseElevationMeters, TArray<FRiverShape>& OutRivers);

    // Worker thread. Outlines of the Lakes node's water mask; level = spill height of the input.
    // Lakes smaller than MinAreaM2 (the node's Min Area) are skipped.
    bool BuildLakeShapes(const FTerrainHeightfield& Terrain, const FTerrainHeightfield& WaterMask,
        const FTerrainDesignerEvalContext& Context, float BaseElevationMeters, TArray<FLakeShape>& OutLakes,
        float MinAreaM2 = 2000.0f);

    // Worker thread, after all shapes are built. River surfaces never sit above
    // a lake they flow through, never rise downstream, and a reach starts no
    // higher than the tributaries ending at its first point.
    void ConformRiversToLakes(FWaterShapes& InOutShapes);

    // Worker thread. UE Water ocean from the Sea node's water mask.
    bool BuildSeaShape(const FTerrainHeightfield& WaterMask, const FTerrainDesignerEvalContext& Context,
        float LevelMeters, TArray<FLakeShape>& OutOceans);

    // Game thread. Replaces the water bodies previously created for this graph
    // (Water plugin required; used through reflection so it stays optional).
    bool SpawnWaterBodies(UTerrainDesignerGraphAsset* Asset, const FWaterShapes& Shapes,
        const FTerrainDesignerEvalContext& Context, FString& OutMessage);
}
