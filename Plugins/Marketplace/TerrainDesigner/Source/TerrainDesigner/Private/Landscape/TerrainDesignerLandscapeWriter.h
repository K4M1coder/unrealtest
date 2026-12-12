// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"
#include "UObject/WeakObjectPtr.h"

class UTerrainDesignerGraphAsset;
class ULandscapeLayerInfoObject;

// Writes a built heightfield into the editor world as an ALandscape.
namespace TerrainDesignerLandscapeWriter
{
    struct FResult
    {
        bool bSuccess = false;
        bool bCreated = false;   // false = existing landscape updated
        int32 Size = 0;          // landscape vertices per side
        bool bResampled = false; // build resolution was not a landscape size
        FString Message;
    };

    // Mask for one Landscape paint layer (see UTerrainDesignerPaintLayerNode).
    struct FPaintLayer
    {
        FName Name;
        int32 Order = 0;
        ULandscapeLayerInfoObject* Info = nullptr; // resolved or created by CreateOrUpdate
        FTerrainHeightfield Mask;
        TWeakObjectPtr<UObject> Source;            // node that produced it (caller bookkeeping)
        bool bPaintLayer = true;                   // false: Mask Export node (exported only, not painted)
        bool bWeightBlended = true;                // false: density layer, written as-is (No Weight Blending)
        bool b16Bit = false;                       // Mask Export: 16-bit texture / PNG
        bool bGenerateMips = false;                // Mask Export: texture with mips
    };

    // Updates Asset->TargetLandscape when it is in the current editor world and
    // has the same size; otherwise creates a new landscape and stores it there.
    // Heights 0..1 map to 0..TerrainHeightMeters above BaseElevationMeters.
    // Paint layers are stacked by Order (lowest = base) into weights summing to 100%.
    // Layers without a Layer Info get the landscape's existing one or a new asset.
    // Component layout CreateOrUpdate uses for a heightmap of Size x Size (false: not a landscape size).
    bool GetLandscapeLayout(int32 Size, int32& OutQuadsPerSection, int32& OutSectionsPerComponent, int32& OutComponentsPerSide);

    // Weight-blended layers stacked by Order (lowest = base) into 8-bit weights summing to 255;
    // layers with bWeightBlended off are their own mask, independent of the rest.
    // Sorts Layers by Order; OutWeights matches the sorted order.
    void ComputeLayerWeights(TArray<FPaintLayer>& Layers, int32 Size, TArray<TArray<uint8>>& OutWeights);

    FResult CreateOrUpdate(UTerrainDesignerGraphAsset* Asset, const FTerrainHeightfield& Heights,
        const FTerrainDesignerEvalContext& Context, TArray<FPaintLayer>& Layers);
}
