// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerDataNodes.h"

#include "Noise/TerrainNoise.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerDataNodes"

using TerrainNoise::SmoothStep;

FText UTerrainDesignerDataNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Data");
}

// 1 inside [Lo, Hi], smooth falloff outside.
static float RangeMask(float V, float Lo, float Hi, float Falloff)
{
    const float Rise = Falloff > 0.0f ? SmoothStep(Lo - Falloff, Lo, V) : (V >= Lo ? 1.0f : 0.0f);
    const float Fall = Falloff > 0.0f ? 1.0f - SmoothStep(Hi, Hi + Falloff, V) : (V <= Hi ? 1.0f : 0.0f);
    return Rise * Fall;
}

TSharedPtr<FTerrainOp> UTerrainDesignerHeightSelectorNode::CreateOp() const
{
    const float Lo = FMath::Min(Min, Max);
    const float Hi = FMath::Max(Min, Max);
    const float LocalFalloff = FMath::Max(0.0f, Falloff);
    const bool bLocalRelative = bRelative;

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString&)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        float DataMin = 0.0f, DataMax = 1.0f;
        if (bLocalRelative)
        {
            Input.GetMinMax(DataMin, DataMax);
        }
        const float Range = FMath::Max(DataMax - DataMin, 1e-6f);

        FTerrainHeightfield& Out = Outputs[0];
        Out.Initialize(Input.Size);
        TerrainOpUtils::ForEachPixel(Context, Input.Size, [&](int32, int32, float, float, int32 I)
        {
            const float V = (Input.Data[I] - DataMin) / Range;
            Out.Data[I] = RangeMask(V, Lo, Hi, LocalFalloff);
        });
        return true;
    });
}

TSharedPtr<FTerrainOp> UTerrainDesignerSlopeSelectorNode::CreateOp() const
{
    const float Lo = FMath::Min(MinAngle, MaxAngle);
    const float Hi = FMath::Max(MinAngle, MaxAngle);
    const float LocalFalloff = FMath::Max(0.0f, Falloff);

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString&)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        FTerrainHeightfield& Out = Outputs[0];
        Out.Initialize(Input.Size);
        TerrainOpUtils::ForEachPixel(Context, Input.Size, [&](int32 X, int32 Y, float, float, int32 I)
        {
            float GX, GY;
            Input.Gradient(X, Y, GX, GY);
            Out.Data[I] = RangeMask(Context.SlopeDegrees(GX, GY), Lo, Hi, LocalFalloff);
        });
        return true;
    });
}

TSharedPtr<FTerrainOp> UTerrainDesignerCurvatureNode::CreateOp() const
{
    const ETerrainCurvatureType LocalType = Type;
    const float LocalRadius = FMath::Max(1.0f, RadiusMeters);
    const float LocalSensitivity = FMath::Max(0.01f, Sensitivity);

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString&)
    {
        // Measure on a smoothed copy so the result matches the requested feature size.
        FTerrainHeightfield Smoothed = *Inputs[0];
        TerrainOpUtils::GaussianBlur(Smoothed, Context.MetersToPixels(LocalRadius) * 0.5f);

        const float HeightMeters = Context.TerrainHeightMeters;
        const float Pixel = Context.PixelSizeMeters();
        // Laplacian in 1/m, made dimensionless by the radius.
        const float Scale = HeightMeters / (Pixel * Pixel) * LocalRadius * LocalSensitivity;

        FTerrainHeightfield& Out = Outputs[0];
        Out.Initialize(Smoothed.Size);
        TerrainOpUtils::ForEachPixel(Context, Smoothed.Size, [&](int32 X, int32 Y, float, float, int32 I)
        {
            const float Laplacian = Smoothed.GetClamped(X - 1, Y) + Smoothed.GetClamped(X + 1, Y)
                + Smoothed.GetClamped(X, Y - 1) + Smoothed.GetClamped(X, Y + 1) - 4.0f * Smoothed.Get(X, Y);
            const float Convexity = -Laplacian * Scale; // ridges positive
            switch (LocalType)
            {
            case ETerrainCurvatureType::Convex:  Out.Data[I] = FMath::Clamp(Convexity, 0.0f, 1.0f); break;
            case ETerrainCurvatureType::Concave: Out.Data[I] = FMath::Clamp(-Convexity, 0.0f, 1.0f); break;
            case ETerrainCurvatureType::Both:    Out.Data[I] = FMath::Clamp(0.5f + 0.5f * Convexity, 0.0f, 1.0f); break;
            }
        });
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
