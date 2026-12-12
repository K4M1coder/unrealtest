// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UPCGGraph;
class UWorld;

// PCG integration: a ready-made scatter graph and regeneration after landscape updates.
namespace TerrainDesignerPCG
{
    // Package of the sample graph shipped with the plugin.
    inline const TCHAR* ScatterGraphPackage = TEXT("/TerrainDesigner/PCG/PCG_TerrainScatter");

    // Landscape layers the sample graph reads (Paint Layer nodes with Weight Blended off).
    inline const TCHAR* TreeLayer = TEXT("TreeDensity");
    inline const TCHAR* RockLayer = TEXT("RockOutcrop");
    inline const TCHAR* OreLayer = TEXT("OreSpots");

    // Builds the scatter graph into Graph (cleared first):
    //   Get Landscape Data -> per branch (trees, rocks, ore):
    //   Surface Sampler -> Attribute Remap (<layer> -> $Density) -> Density Filter
    //   -> Self Pruning -> Static Mesh Spawner (placeholder engine meshes).
    void BuildScatterGraph(UPCGGraph& Graph);

    // Creates (or rebuilds) ScatterGraphPackage and saves it to disk.
    bool CreateScatterGraphAsset(FString& OutMessage);

    // Regenerates every PCG component in the world. Returns the count.
    int32 RegenerateComponents(UWorld* World);
}
