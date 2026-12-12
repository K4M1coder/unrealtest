// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

// Drainage analysis shared by the water nodes (FlowMap, Rivers, Lakes).
namespace TerrainHydrology
{
    struct FDrainage
    {
        // Depression-filled surface (>= input everywhere). Filled - Input = lake depth.
        TArray<float> Filled;

        // Downstream cell of each cell (INDEX_NONE at the map border = outlet).
        TArray<int32> Receiver;

        // Cells in flood order (outlets first). Reverse order = upstream first.
        TArray<int32> Order;
    };

    // Priority-Flood (Barnes et al.): floods inward from the border, filling
    // depressions and assigning every cell a receiver that drains to the edge,
    // including cells on flats. Returns false when cancelled.
    bool ComputeDrainage(const FTerrainHeightfield& Heights, const FTerrainDesignerEvalContext& Context, FDrainage& Out);

    // Fills closed depressions, but never by more than MaxDepth (normalized):
    // result = H + min(Filled - H, MaxDepth). Depressions shallower than
    // MaxDepth vanish (no micro pits / micro lakes); deeper basins keep their
    // shape, only their floor rises by MaxDepth. Returns false when cancelled.
    bool FillShallowDepressions(FTerrainHeightfield& InOutHeights, float MaxDepth, const FTerrainDesignerEvalContext& Context);

    // Upstream contributing area in m^2. Weights (optional, 0..1) scale each
    // cell's own contribution (precipitation / headwaters mask).
    void AccumulateFlow(const FDrainage& Drainage, int32 Size, float CellAreaM2,
        const FTerrainHeightfield* Weights, TArray<float>& OutAreaM2);

    // log(1 + a) normalized to 0..1 against the largest value.
    void LogNormalize(TArray<float>& InOut);

    // Soft band outside a 0..1 water mask, width in pixels.
    void ShoreMask(const TArray<float>& Water, int32 Size, float WidthPixels, TArray<float>& OutShore);

    // One reach of the river network, from a source or confluence down to the
    // next confluence or the map edge. Consecutive reaches share their end/start
    // point, so the network stays connected after smoothing.
    struct FRiverSegment
    {
        TArray<FVector2f> Points; // pixel coordinates (x, y)
        TArray<float> Area;       // upstream area (m^2) per point
        TArray<float> Bed;        // drained surface height per point, never rising downstream
    };

    // Extracts every channel whose upstream area exceeds ThresholdM2 as
    // polylines following the drainage receivers.
    void ExtractRivers(const FDrainage& Drainage, const TArray<float>& AreaM2, int32 Size, float ThresholdM2,
        TArray<FRiverSegment>& OutSegments);

    // Laplacian smoothing that keeps both end points fixed (removes D8 stair steps).
    void SmoothPolyline(TArray<FVector2f>& Points, int32 Passes);

    struct FRiverParams
    {
        float Water = 0.5f;        // 0..1, river density
        float WidthMeters = 40.0f; // width at the threshold catchment
        float DepthMeters = 8.0f;
        float Meander = 0.5f;      // 0..1
        uint32 Seed = 0;
    };

    // A smoothed, meandering river reach with per-point size, in pixels.
    struct FRiverPath
    {
        TArray<FVector2f> Points; // pixel coordinates
        TArray<float> HalfWidthPx;
        TArray<float> Bed;        // normalized bed height (never rising downstream)
        TArray<float> DepthN;     // normalized channel depth
    };

    // Largest grid the river network is traced on. Larger inputs are downsampled
    // first, so builds at or above this size share one network.
    constexpr int32 RiverGridSize = 2017;

    // Drainage -> river network -> smoothed, meandering paths sized by catchment.
    // Shared by the Rivers node (carving) and the UE Water export. Paths are in
    // Input's pixel coordinates. False when cancelled.
    bool BuildRiverPaths(const FTerrainHeightfield& Input, const FTerrainHeightfield* Headwaters,
        const FTerrainDesignerEvalContext& Context, const FRiverParams& Params, TArray<FRiverPath>& OutPaths);
}
