// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerPrimitiveNodes.h"

#include "Noise/TerrainNoise.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerPrimitiveNodes"

using namespace TerrainNoise;

namespace
{
    using FInputs = TConstArrayView<const FTerrainHeightfield*>;
    using FOutputs = TArray<FTerrainHeightfield>;

    bool InitSingleOutput(const FTerrainDesignerEvalContext& Context, FOutputs& Outputs, FString& OutError)
    {
        if (!Outputs[0].Initialize(Context.Resolution))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        return true;
    }

    // Per-seed offset so different seeds never share a lattice region.
    FVector2f SeedOffset(uint32 Seed)
    {
        return FVector2f(Hash01(Pcg(Seed * 3u + 1u)) * 1000.0f, Hash01(Pcg(Seed * 3u + 2u)) * 1000.0f);
    }
}

FText UTerrainDesignerPrimitiveNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Primitives");
}

// ---------------------------------------------------------------------------
// Mountain
// ---------------------------------------------------------------------------

FText UTerrainDesignerMountainNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("MountainTitle", "Mountain");
}

TSharedPtr<FTerrainOp> UTerrainDesignerMountainNode::CreateOp() const
{
    struct FParams
    {
        float SizeMeters, Height, PosX, PosY;
        ETerrainMountainStyle Style;
        ETerrainMountainBulk Bulk;
        bool bReduceDetails;
        uint32 Seed;
        float Smoothness;
        float DetailScale;
    };
    const FParams P{ FMath::Max(10.0f, SizeMeters), FMath::Clamp(Height, 0.0f, 1.0f),
        float(PositionMeters.X), float(PositionMeters.Y),
        Style, Bulk, bReduceDetails, uint32(FMath::Max(0, Seed)), FMath::Clamp(Smoothness, 0.0f, 1.0f),
        FMath::Max(1.0f, DetailScaleMeters) };

    return MakeTerrainOp([P](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!InitSingleOutput(Context, Outputs, OutError))
        {
            return false;
        }

        // Smoothness: fewer/weaker high octaves, rounded ridge crests,
        // slope-damped detail and a final blur in meters.
        const float S = P.Smoothness;
        const int32 Octaves = FMath::Max(3, (P.bReduceDetails ? 6 : 11) - FMath::RoundToInt(S * 4.0f));
        const float Gain = FMath::Lerp(0.55f, 0.40f, S);
        const float RidgeSharpness = FMath::Lerp(2.5f, 1.5f, S);
        const float RidgeSoftAbs = 0.25f * S;
        const float DetailFloor = FMath::Lerp(0.5f, 0.7f, S); // body vs detail balance
        // Band limit in detail-domain units (D = C * 2.5, C = meters * 2 / Size):
        // nothing finer than Detail Scale or 2 pixels.
        const float MinW = FMath::Max(2.0f * Context.PixelSizeMeters(), P.DetailScale) * 5.0f / P.SizeMeters;
        const FVector2f Offset = SeedOffset(P.Seed);

        // Bulk: how massive the footprint is.
        float FootprintExponent = 1.5f;
        float BaseSwell = 0.0f;
        switch (P.Bulk)
        {
        case ETerrainMountainBulk::Low:    FootprintExponent = 2.2f; BaseSwell = 0.0f;  break;
        case ETerrainMountainBulk::Medium: FootprintExponent = 1.5f; BaseSwell = 0.1f;  break;
        case ETerrainMountainBulk::High:   FootprintExponent = 0.9f; BaseSwell = 0.25f; break;
        }

        FTerrainHeightfield& Out = Outputs[0];
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            // Mountain space: -1..1 across the footprint (world meters / radius).
            const float InvRadius = 2.0f / P.SizeMeters;
            FVector2f C(((U - 0.5f) * Context.TerrainScaleMeters - P.PosX) * InvRadius,
                        ((V - 0.5f) * Context.TerrainScaleMeters - P.PosY) * InvRadius);

            // Irregular footprint.
            C += WarpOffset(C * 1.1f + Offset, P.Seed ^ 0x1234567u, 3) * 0.3f;
            const float Dist = C.Size();
            const float Base = FMath::Clamp(1.0f - Dist, 0.0f, 1.0f);
            if (Base <= 0.0f)
            {
                Out.Data[Index] = 0.0f;
                return;
            }

            const float Shape = FMath::Pow(SmoothStep(0.0f, 1.0f, Base), FootprintExponent) * (1.0f - BaseSwell)
                + SmoothStep(0.0f, 0.6f, Base) * BaseSwell;

            // Detail domain: ~2.5 major features across the mountain radius.
            const FVector2f D = C * 2.5f + Offset;
            float Detail = 0.0f;
            float H = 0.0f;
            switch (P.Style)
            {
            case ETerrainMountainStyle::Basic:
            {
                const float F = Fbm(D, P.Seed, Octaves, 2.0f, Gain, MinW);
                const float E = S > 0.0f ? ErodedFbm(D, P.Seed, Octaves, 2.0f, Gain, 1.5f, MinW) : F;
                Detail = FMath::Lerp(F, E, S);
                H = Shape * FMath::Lerp(DetailFloor, 1.0f, Detail);
                break;
            }

            case ETerrainMountainStyle::Alpine:
            {
                const float R = Ridged(D, P.Seed, Octaves, 2.0f, Gain + 0.05f, RidgeSharpness, RidgeSoftAbs, MinW);
                const float E = S > 0.0f ? ErodedFbm(D, P.Seed + 31u, Octaves, 2.0f, Gain, 1.5f, MinW) : R;
                Detail = FMath::Lerp(R, E, S * 0.5f);
                const float Floor = FMath::Lerp(0.25f, 0.45f, S);
                H = FMath::Pow(Shape * (Floor + (1.0f - Floor) * Detail), FMath::Lerp(1.15f, 1.0f, S));
                break;
            }

            case ETerrainMountainStyle::Eroded:
            {
                const float E = ErodedFbm(D, P.Seed, Octaves, 2.0f, Gain, 2.0f, MinW);
                const float R = Ridged(D * 0.8f, P.Seed + 17u, FMath::Max(1, Octaves - 3), 2.0f, Gain,
                    FMath::Lerp(2.0f, 1.5f, S), RidgeSoftAbs, MinW * 0.8f);
                const float Floor = FMath::Lerp(0.3f, 0.45f, S);
                H = Shape * (Floor + (1.0f - Floor) * FMath::Lerp(E, R, 0.35f));
                break;
            }

            case ETerrainMountainStyle::Old:
            {
                const float E = ErodedFbm(D * 0.7f, P.Seed, FMath::Max(1, Octaves - 4), 2.0f, 0.45f, 1.0f, MinW * 0.7f);
                H = FMath::Pow(Shape * (0.45f + 0.55f * E), 0.9f);
                break;
            }

            case ETerrainMountainStyle::Strata:
            {
                Detail = Ridged(D, P.Seed, Octaves, 2.0f, Gain + 0.05f, RidgeSharpness, RidgeSoftAbs, MinW);
                const float Floor = FMath::Lerp(0.25f, 0.4f, S);
                H = Shape * (Floor + (1.0f - Floor) * Detail);
                const float Steps = 12.0f;
                const float T = H * Steps;
                const float Terraced = (FMath::FloorToFloat(T) + SmoothStep(0.3f, 0.7f, FMath::Frac(T))) / Steps;
                H = FMath::Lerp(H, Terraced, 0.6f);
                break;
            }
            }

            Out.Data[Index] = FMath::Clamp(H, 0.0f, 1.0f) * P.Height;
        });

        // Final smoothing in meters so preview and build match (4 km mountain, S = 1 -> 16 m).
        const float BlurMeters = S * S * 0.004f * P.SizeMeters;
        const float BlurPixels = Context.MetersToPixels(BlurMeters);
        if (BlurPixels >= 0.5f)
        {
            TerrainOpUtils::GaussianBlur(Out, BlurPixels);
        }
        return true;
    });
}

// ---------------------------------------------------------------------------
// Perlin
// ---------------------------------------------------------------------------

FText UTerrainDesignerPerlinNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("PerlinTitle", "Perlin");
}

TSharedPtr<FTerrainOp> UTerrainDesignerPerlinNode::CreateOp() const
{
    const float FrequencyPerMeter = 1.0f / FMath::Max(1.0f, ScaleMeters);
    const ETerrainNoiseType LocalType = Type;
    const int32 LocalOctaves = FMath::Clamp(Octaves, 1, 16);
    const float LocalGain = FMath::Clamp(Gain, 0.0f, 1.0f);
    const float LocalWarp = FMath::Clamp(Warp, 0.0f, 1.0f);
    const float LocalHeight = FMath::Clamp(Height, 0.0f, 1.0f);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!InitSingleOutput(Context, Outputs, OutError))
        {
            return false;
        }
        // Band limit: no octave finer than 2 pixels (fade up to 4), in noise units.
        const float MinW = 2.0f * Context.PixelSizeMeters() * FrequencyPerMeter;
        const FVector2f Offset = SeedOffset(LocalSeed);
        FTerrainHeightfield& Out = Outputs[0];
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            // World meters from the terrain center: features keep their size when the terrain grows.
            FVector2f P = FVector2f(U - 0.5f, V - 0.5f) * (Context.TerrainScaleMeters * FrequencyPerMeter) + Offset;
            if (LocalWarp > 0.0f)
            {
                P += WarpOffset(P * 0.5f, LocalSeed ^ 0x5bd1e995u, 4) * (LocalWarp * 2.0f);
            }

            float N = 0.0f;
            switch (LocalType)
            {
            case ETerrainNoiseType::Fbm:    N = Fbm(P, LocalSeed, LocalOctaves, 2.0f, LocalGain, MinW); break;
            case ETerrainNoiseType::Ridged: N = Ridged(P, LocalSeed, LocalOctaves, 2.0f, LocalGain, 2.0f, 0.0f, MinW); break;
            case ETerrainNoiseType::Billow: N = Billow(P, LocalSeed, LocalOctaves, 2.0f, LocalGain, MinW); break;
            }
            Out.Data[Index] = N * LocalHeight;
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Voronoi
// ---------------------------------------------------------------------------

FText UTerrainDesignerVoronoiNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("VoronoiTitle", "Voronoi");
}

TSharedPtr<FTerrainOp> UTerrainDesignerVoronoiNode::CreateOp() const
{
    const float FrequencyPerMeter = 1.0f / FMath::Max(1.0f, ScaleMeters);
    const float LocalJitter = FMath::Clamp(Jitter, 0.0f, 1.0f);
    const ETerrainVoronoiMode LocalMode = Mode;
    const bool bLocalInvert = bInvert;
    const float LocalHeight = FMath::Clamp(Height, 0.0f, 1.0f);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!InitSingleOutput(Context, Outputs, OutError))
        {
            return false;
        }
        const FVector2f Offset = SeedOffset(LocalSeed);
        FTerrainHeightfield& Out = Outputs[0];
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVoronoiSample S = Voronoi(
                FVector2f(U - 0.5f, V - 0.5f) * (Context.TerrainScaleMeters * FrequencyPerMeter) + Offset, LocalSeed, LocalJitter);
            float N = 0.0f;
            switch (LocalMode)
            {
            case ETerrainVoronoiMode::F1:    N = S.F1 / 0.9f; break;
            case ETerrainVoronoiMode::F2:    N = S.F2 / 1.3f; break;
            case ETerrainVoronoiMode::Edges: N = (S.F2 - S.F1) * 1.6f; break;
            case ETerrainVoronoiMode::Cells: N = S.CellValue; break;
            }
            N = FMath::Clamp(N, 0.0f, 1.0f);
            Out.Data[Index] = (bLocalInvert ? 1.0f - N : N) * LocalHeight;
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Gradient
// ---------------------------------------------------------------------------

FText UTerrainDesignerGradientNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("GradientTitle", "Gradient");
}

TSharedPtr<FTerrainOp> UTerrainDesignerGradientNode::CreateOp() const
{
    const float Radians = FMath::DegreesToRadians(Angle);
    const FVector2f Dir(FMath::Cos(Radians), FMath::Sin(Radians));

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!InitSingleOutput(Context, Outputs, OutError))
        {
            return false;
        }
        const float MaxProjection = 0.5f * (FMath::Abs(Dir.X) + FMath::Abs(Dir.Y));
        FTerrainHeightfield& Out = Outputs[0];
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const float Projection = (U - 0.5f) * Dir.X + (V - 0.5f) * Dir.Y;
            Out.Data[Index] = FMath::Clamp(Projection / MaxProjection * 0.5f + 0.5f, 0.0f, 1.0f);
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Shape
// ---------------------------------------------------------------------------

FText UTerrainDesignerShapeNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("ShapeTitle", "Shape");
}

TSharedPtr<FTerrainOp> UTerrainDesignerShapeNode::CreateOp() const
{
    const ETerrainShapeType LocalType = Type;
    const float Radius = FMath::Max(0.005f, Size * 0.5f);
    const float LocalFalloff = FMath::Clamp(Falloff, 0.0f, 1.0f);
    const FVector2f Center(0.5f + X * 0.5f, 0.5f + Y * 0.5f);

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!InitSingleOutput(Context, Outputs, OutError))
        {
            return false;
        }
        FTerrainHeightfield& Out = Outputs[0];
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVector2f C(FMath::Abs(U - Center.X), FMath::Abs(V - Center.Y));
            float D = 0.0f;
            switch (LocalType)
            {
            case ETerrainShapeType::Circle:  D = C.Size(); break;
            case ETerrainShapeType::Square:  D = FMath::Max(C.X, C.Y); break;
            case ETerrainShapeType::Diamond: D = (C.X + C.Y) * 0.7071f; break;
            }
            D /= Radius;
            Out.Data[Index] = 1.0f - SmoothStep(1.0f - LocalFalloff, 1.0f, D);
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Constant
// ---------------------------------------------------------------------------

FText UTerrainDesignerConstantNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("ConstantTitle", "Constant");
}

TSharedPtr<FTerrainOp> UTerrainDesignerConstantNode::CreateOp() const
{
    const float LocalValue = Value;
    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!InitSingleOutput(Context, Outputs, OutError))
        {
            return false;
        }
        for (float& V : Outputs[0].Data)
        {
            V = LocalValue;
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE

// ---------------------------------------------------------------------------
// Units migration (graphs saved with sizes relative to the terrain)
// ---------------------------------------------------------------------------

void UTerrainDesignerMountainNode::MigrateRelativeUnitsToMeters(float TerrainScaleMeters)
{
    // Old: footprint diameter = Scale * terrain; center = 0.5 + X * 0.5 (UV).
    SizeMeters = FMath::Max(10.0f, Scale * TerrainScaleMeters);
    PositionMeters = FVector2D(X * 0.5f * TerrainScaleMeters, Y * 0.5f * TerrainScaleMeters);
}

void UTerrainDesignerPerlinNode::MigrateRelativeUnitsToMeters(float TerrainScaleMeters)
{
    ScaleMeters = FMath::Max(1.0f, Scale * TerrainScaleMeters);
}

void UTerrainDesignerVoronoiNode::MigrateRelativeUnitsToMeters(float TerrainScaleMeters)
{
    ScaleMeters = FMath::Max(1.0f, Scale * TerrainScaleMeters);
}
