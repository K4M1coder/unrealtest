// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerHeightData.h"
#include "ProceduralMeshComponent.h" // FProcMeshTangent

// Geometry generated from a heightfield.
struct FTerrainDesignerMeshData
{
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
};

class FTerrainDesignerMeshBuilder
{
public:
    // Heights are normalized; HeightScaleCm converts them to world Z.
    // Colors (optional) must have one entry per sample.
    static bool Build(
        const FTerrainHeightfield& Heightfield,
        float PixelSizeCm,
        float HeightScaleCm,
        TConstArrayView<FColor> Colors,
        FTerrainDesignerMeshData& OutMesh
    );
};
