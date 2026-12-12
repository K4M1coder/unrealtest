// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerMeshBuilder.h"

#include "Async/ParallelFor.h"
#include <atomic>

bool FTerrainDesignerMeshBuilder::Build(
    const FTerrainHeightfield& Heightfield,
    float PixelSizeCm,
    float HeightScaleCm,
    TConstArrayView<FColor> Colors,
    FTerrainDesignerMeshData& OutMesh
)
{
    OutMesh = FTerrainDesignerMeshData();

    const int32 Size = Heightfield.Size;
    const int64 VertexCount = int64(Size) * Size;
    const int64 IndexCount = int64(Size - 1) * (Size - 1) * 6;

    if (!Heightfield.IsValid() || !FMath::IsFinite(PixelSizeCm) || PixelSizeCm <= 0.0f ||
        VertexCount > MAX_int32 || IndexCount > MAX_int32 ||
        (!Colors.IsEmpty() && Colors.Num() != VertexCount))
    {
        return false;
    }

    OutMesh.Vertices.SetNumUninitialized(int32(VertexCount));
    OutMesh.Normals.SetNumUninitialized(int32(VertexCount));
    OutMesh.Tangents.SetNum(int32(VertexCount));
    OutMesh.UVs.SetNumUninitialized(int32(VertexCount));
    OutMesh.Triangles.SetNumUninitialized(int32(IndexCount));
    if (!Colors.IsEmpty())
    {
        OutMesh.Colors = TArray<FColor>(Colors.GetData(), Colors.Num());
    }

    const double Half = (Size - 1) * double(PixelSizeCm) * 0.5;
    const double InvSize = 1.0 / (Size - 1);
    std::atomic<bool> bAllFinite{ true };

    ParallelFor(Size, [&](int32 Y)
    {
        for (int32 X = 0; X < Size; ++X)
        {
            const int32 I = Y * Size + X;
            const float Z = Heightfield.Data[I] * HeightScaleCm;
            if (!FMath::IsFinite(Z))
            {
                bAllFinite.store(false, std::memory_order_relaxed);
            }

            OutMesh.Vertices[I] = FVector(X * double(PixelSizeCm) - Half, Y * double(PixelSizeCm) - Half, Z);
            OutMesh.UVs[I] = FVector2D(X * InvSize, Y * InvSize);

            // Central differences; slopes in world units (dZ/dX, dZ/dY).
            float GX, GY;
            Heightfield.Gradient(X, Y, GX, GY);
            const double SlopeX = double(GX) * HeightScaleCm / PixelSizeCm;
            const double SlopeY = double(GY) * HeightScaleCm / PixelSizeCm;

            // Surface normal = (-dZ/dX, -dZ/dY, 1): always has +Z.
            OutMesh.Normals[I] = FVector(-SlopeX, -SlopeY, 1.0).GetSafeNormal();

            // Tangent follows the surface along +X (orthogonal to the normal).
            OutMesh.Tangents[I] = FProcMeshTangent(FVector(1.0, 0.0, SlopeX).GetSafeNormal(), false);
        }
    });

    if (!bAllFinite.load())
    {
        OutMesh = FTerrainDesignerMeshData();
        return false;
    }

    ParallelFor(Size - 1, [&](int32 Y)
    {
        int32 T = Y * (Size - 1) * 6;
        for (int32 X = 0; X < Size - 1; ++X)
        {
            const int32 A = Y * Size + X;
            const int32 B = A + 1;
            const int32 C = A + Size;
            const int32 D = C + 1;

            // A = (x, y), B = (x+1, y), C = (x, y+1), D = (x+1, y+1).
            // Front faces up (+Z): same order as the engine's
            // UKismetProceduralMeshLibrary::CreateGridMeshWelded for this layout;
            // with the engine face normal (P1-P2) x (P0-P2) both triangles give +Z.
            OutMesh.Triangles[T++] = A;
            OutMesh.Triangles[T++] = C;
            OutMesh.Triangles[T++] = B;

            OutMesh.Triangles[T++] = B;
            OutMesh.Triangles[T++] = C;
            OutMesh.Triangles[T++] = D;
        }
    });

    return true;
}
