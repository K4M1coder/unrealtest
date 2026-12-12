// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"

class AActor;
class UEdGraphNode;
class UTerrainDesignerGraphAsset;
class UWorld;

// Mapping between the level and graph space.
//
// Graph space is meters from the terrain center, X/Y matching world X/Y (the
// landscape writer places pixel (x, y) at world +X/+Y). The terrain center in
// the level is the center of the graph's Target Landscape when it exists,
// otherwise the world origin (where "Create Landscape" puts new landscapes).
namespace TerrainDesignerLevel
{
    // A sampled spline in graph space: XY meters from the terrain center, Z in world meters.
    struct FPolyline
    {
        TArray<FVector3f> Points;
        bool bClosed = false;
    };

    UWorld* GetEditorWorld();
    UTerrainDesignerGraphAsset* GetOwningAsset(const UEdGraphNode* Node);

    // World position (cm) of the terrain center.
    FVector2D GetTerrainCenterCm(const UTerrainDesignerGraphAsset* Asset);

    // Samples every spline component of the actors (game thread).
    void SampleSplines(const TArray<AActor*>& Actors, const FVector2D& CenterCm, float SpacingMeters,
        TArray<FPolyline>& OutPolylines);

    // Actors referenced directly or by tag in the editor world.
    TArray<AActor*> FindActors(const TSoftObjectPtr<AActor>& Actor, FName Tag);

    uint32 HashPolylines(const TArray<FPolyline>& Polylines);

    // Per-pixel distance (meters) to the nearest polyline, up to MaxDistanceMeters
    // (beyond: TNumericLimits<float>::Max()). Optional outputs at the nearest point:
    // position along its polyline (0..1), interpolated Z and the polyline index.
    void RasterizeDistance(const TArray<FPolyline>& Polylines, const FTerrainDesignerEvalContext& Context,
        float MaxDistanceMeters, TArray<float>& OutDistance, TArray<float>* OutAlong, TArray<float>* OutZ,
        TArray<int32>* OutPolylineIndex = nullptr);

    // 1 inside closed polylines (even-odd rule), 0 elsewhere.
    void RasterizeInside(const TArray<FPolyline>& Polylines, const FTerrainDesignerEvalContext& Context,
        TArray<float>& OutInside);

    // Point at arc-length fraction T of a polyline (XY meters).
    FVector2f PointAlong(const FPolyline& Polyline, float T);
    float Length2D(const FPolyline& Polyline);
}
