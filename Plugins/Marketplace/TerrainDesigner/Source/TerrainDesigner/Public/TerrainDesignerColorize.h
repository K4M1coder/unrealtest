// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

// Preview coloring shared by the 3D and 2D views. Deterministic CPU shading
// (hillshade baked into colors) so the viewport never shows temporal noise.
namespace TerrainDesignerColorize
{
    // Produces linear-space colors, one per pixel of Geometry.
    //   Geometry: heightfield used for shading and height colors.
    //   Mask:     when set, the mask value drives the color (mask view).
    TERRAINDESIGNER_API void Build(
        const FTerrainHeightfield& Geometry,
        const FTerrainHeightfield* Mask,
        const FTerrainDesignerEvalContext& Context,
        ETerrainPreviewMode Mode,
        bool bApplyShade,
        TArray<FLinearColor>& OutColors
    );

    // Blends a water blue over cells where Water > 0 (same size as the colors).
    TERRAINDESIGNER_API void ApplyWaterTint(TArray<FLinearColor>& InOutColors, const FTerrainHeightfield& Water);
}
