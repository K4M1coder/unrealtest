// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerFilterNodes.h"

#include "Math/RandomStream.h"
#include "Noise/TerrainNoise.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerFilterNodes"

FText UTerrainDesignerFilterNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Filters");
}

// ---------------------------------------------------------------------------
// Blur
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerBlurNode::CreateOp() const
{
    const float LocalRadius = FMath::Max(0.0f, RadiusMeters);
    return MakeModifierOp([=](const FTerrainDesignerEvalContext& Context, FTerrainHeightfield& Out, FString&)
    {
        // Radius ~ 2 sigma.
        TerrainOpUtils::GaussianBlur(Out, Context.MetersToPixels(LocalRadius) * 0.5f);
        return true;
    });
}

// ---------------------------------------------------------------------------
// Terrace
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerTerraceNode::CreateOp() const
{
    const int32 LocalSteps = FMath::Clamp(Steps, 2, 128);
    const float LocalUniformity = FMath::Clamp(Uniformity, 0.0f, 1.0f);
    const float Exponent = FMath::Lerp(1.0f, 8.0f, FMath::Clamp(Shape, 0.0f, 1.0f));
    const float LocalIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
    const int32 LocalSeed = Seed;

    return MakeModifierOp([=](const FTerrainDesignerEvalContext& Context, FTerrainHeightfield& Out, FString&)
    {
        // Step boundaries in 0..1, jittered by (1 - Uniformity).
        TArray<float> Bounds;
        Bounds.SetNum(LocalSteps + 1);
        FRandomStream Random(LocalSeed);
        const float StepSize = 1.0f / LocalSteps;
        for (int32 I = 0; I <= LocalSteps; ++I)
        {
            const bool bEdge = I == 0 || I == LocalSteps;
            const float Jitter = bEdge ? 0.0f : (Random.FRand() - 0.5f) * 0.9f * StepSize * (1.0f - LocalUniformity);
            Bounds[I] = I * StepSize + Jitter;
        }

        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float, float, int32 Index)
        {
            const float V = Out.Data[Index];
            if (V <= 0.0f || V >= 1.0f)
            {
                return;
            }
            int32 Step = FMath::Clamp(FMath::FloorToInt32(V * LocalSteps), 0, LocalSteps - 1);
            while (Step > 0 && V < Bounds[Step]) { --Step; }
            while (Step < LocalSteps - 1 && V >= Bounds[Step + 1]) { ++Step; }

            const float Lo = Bounds[Step];
            const float Hi = Bounds[Step + 1];
            const float F = FMath::Clamp((V - Lo) / FMath::Max(Hi - Lo, 1e-6f), 0.0f, 1.0f);
            const float Terraced = Lo + (Hi - Lo) * FMath::Pow(F, Exponent);
            Out.Data[Index] = FMath::Lerp(V, Terraced, LocalIntensity);
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Warp
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerWarpNode::CreateOp() const
{
    const float LocalStrengthMeters = FMath::Max(0.0f, StrengthMeters);
    const float FrequencyPerMeter = 1.0f / FMath::Max(1.0f, ScaleMeters);
    const int32 LocalOctaves = FMath::Clamp(Octaves, 1, 10);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));

    return MakeModifierOp([=](const FTerrainDesignerEvalContext& Context, FTerrainHeightfield& Out, FString&)
    {
        const FTerrainHeightfield Source = Out;
        const FVector2f Offset(TerrainNoise::Hash01(TerrainNoise::Pcg(LocalSeed + 11u)) * 1000.0f,
                               TerrainNoise::Hash01(TerrainNoise::Pcg(LocalSeed + 23u)) * 1000.0f);
        const float Displacement = LocalStrengthMeters / Context.TerrainScaleMeters; // meters -> UV
        const float Frequency = Context.TerrainScaleMeters * FrequencyPerMeter;
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVector2f W = TerrainNoise::WarpOffset(FVector2f(U - 0.5f, V - 0.5f) * Frequency + Offset, LocalSeed, LocalOctaves);
            Out.Data[Index] = Source.SampleUV(U + W.X * Displacement, V + W.Y * Displacement);
        });
        return true;
    });
}

#undef LOCTEXT_NAMESPACE

void UTerrainDesignerWarpNode::MigrateRelativeUnitsToMeters(float TerrainScaleMeters)
{
    // Old: displacement = Strength * 0.1 (UV), noise frequency = 1 / Scale (UV).
    StrengthMeters = FMath::Clamp(Strength, 0.0f, 1.0f) * 0.1f * TerrainScaleMeters;
    ScaleMeters = FMath::Max(1.0f, Scale * TerrainScaleMeters);
}
