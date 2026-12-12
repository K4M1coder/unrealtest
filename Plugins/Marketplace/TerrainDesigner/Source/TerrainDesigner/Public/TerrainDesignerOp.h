// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

// Thread-safe unit of work created from a node. Holds a copy of the node's
// parameters, so it can run on a worker thread (and later on the GPU) without
// touching UObjects.
class TERRAINDESIGNER_API FTerrainOp
{
public:
    virtual ~FTerrainOp() = default;

    // Hash of data read outside the node's properties (level splines, landscapes,
    // files). Set by CreateOp; combined into the step's cache key.
    uint32 DataHash = 0;

    // Inputs: one entry per node input pin, null when an optional pin is unconnected.
    // Outputs: pre-sized to the node's op output count; each must be filled.
    virtual bool Execute(
        const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs,
        TArray<FTerrainHeightfield>& Outputs,
        FString& OutError
    ) const = 0;
};

template <typename FuncType>
class TTerrainLambdaOp final : public FTerrainOp
{
public:
    explicit TTerrainLambdaOp(FuncType&& InFunc) : Func(MoveTemp(InFunc)) {}

    virtual bool Execute(
        const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs,
        TArray<FTerrainHeightfield>& Outputs,
        FString& OutError
    ) const override
    {
        return Func(Context, Inputs, Outputs, OutError);
    }

private:
    FuncType Func;
};

// Wraps a lambda (capturing parameter copies by value) into an op.
// Signature: bool(const FTerrainDesignerEvalContext&, TConstArrayView<const FTerrainHeightfield*>,
//                 TArray<FTerrainHeightfield>&, FString&)
template <typename FuncType>
TSharedRef<FTerrainOp> MakeTerrainOp(FuncType&& Func)
{
    return MakeShared<TTerrainLambdaOp<std::decay_t<FuncType>>>(Forward<FuncType>(Func));
}

// Helpers shared by node implementations.
namespace TerrainOpUtils
{
    // Final = lerp(Original, Result, Mask). No-op when Mask is null.
    TERRAINDESIGNER_API void ApplyMask(
        const FTerrainHeightfield& Original,
        const FTerrainHeightfield* Mask,
        FTerrainHeightfield& InOutResult
    );

    // Calls Func(X, Y, U, V, Index) for every pixel, rows in parallel.
    template <typename FuncType>
    void ForEachPixel(const FTerrainDesignerEvalContext& Context, int32 Size, FuncType&& Func);

    // Separable 3-pass box blur approximating a gaussian with the given sigma (pixels).
    TERRAINDESIGNER_API void GaussianBlur(FTerrainHeightfield& InOut, float SigmaPixels);

    // Resamples Source to NewSize x NewSize covering the same UV square.
    // Shrinking pre-blurs (anti-aliasing); enlarging uses bilinear, or
    // Catmull-Rom bicubic when bCubic (C1-smooth, no grid creases).
    TERRAINDESIGNER_API void ResampleField(const FTerrainHeightfield& Source, int32 NewSize, FTerrainHeightfield& Out,
        bool bCubic = false);

    // Catmull-Rom bicubic sample in UV (clamped to the edges).
    TERRAINDESIGNER_API float SampleCubicUV(const FTerrainHeightfield& Field, float U, float V);
}

#include "Async/ParallelFor.h"

template <typename FuncType>
void TerrainOpUtils::ForEachPixel(const FTerrainDesignerEvalContext& Context, int32 Size, FuncType&& Func)
{
    const float Inv = 1.0f / float(Size - 1);
    ParallelFor(Size, [&](int32 Y)
    {
        const float V = Y * Inv;
        for (int32 X = 0; X < Size; ++X)
        {
            Func(X, Y, X * Inv, V, Y * Size + X);
        }
    });
}
