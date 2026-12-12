// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerColorize.h"

#include "TerrainDesignerPlayability.h"

#include "Async/ParallelFor.h"

namespace
{
    struct FColorStop
    {
        float T;
        FLinearColor Color; // sRGB-space values
    };

    // Natural terrain gradient by relative height: lowland -> rock -> snow.
    const FColorStop HeightStops[] = {
        { 0.00f, FLinearColor(0.16f, 0.20f, 0.11f) },
        { 0.25f, FLinearColor(0.29f, 0.34f, 0.17f) },
        { 0.50f, FLinearColor(0.44f, 0.39f, 0.29f) },
        { 0.75f, FLinearColor(0.55f, 0.53f, 0.50f) },
        { 0.92f, FLinearColor(0.86f, 0.86f, 0.89f) },
        { 1.00f, FLinearColor(0.97f, 0.97f, 1.00f) },
    };

    // Mask / slope heat map: black -> blue -> teal -> yellow -> white.
    const FColorStop HeatStops[] = {
        { 0.00f, FLinearColor(0.02f, 0.02f, 0.04f) },
        { 0.25f, FLinearColor(0.10f, 0.20f, 0.55f) },
        { 0.50f, FLinearColor(0.10f, 0.60f, 0.60f) },
        { 0.75f, FLinearColor(0.95f, 0.85f, 0.25f) },
        { 1.00f, FLinearColor(1.00f, 1.00f, 0.95f) },
    };

    template <int32 N>
    FLinearColor SampleStops(const FColorStop (&Stops)[N], float T)
    {
        T = FMath::Clamp(T, 0.0f, 1.0f);
        for (int32 I = 1; I < N; ++I)
        {
            if (T <= Stops[I].T)
            {
                const float A = (T - Stops[I - 1].T) / FMath::Max(Stops[I].T - Stops[I - 1].T, 1e-6f);
                return FMath::Lerp(Stops[I - 1].Color, Stops[I].Color, A);
            }
        }
        return Stops[N - 1].Color;
    }

    FORCEINLINE FLinearColor SRGBToLinear(const FLinearColor& C)
    {
        auto Convert = [](float V)
        {
            return V <= 0.04045f ? V / 12.92f : FMath::Pow((V + 0.055f) / 1.055f, 2.4f);
        };
        return FLinearColor(Convert(C.R), Convert(C.G), Convert(C.B), 1.0f);
    }

    const FLinearColor RockColor(0.40f, 0.37f, 0.33f);
}

void TerrainDesignerColorize::Build(
    const FTerrainHeightfield& Geometry,
    const FTerrainHeightfield* Mask,
    const FTerrainDesignerEvalContext& Context,
    ETerrainPreviewMode Mode,
    bool bApplyShade,
    TArray<FLinearColor>& OutColors
)
{
    OutColors.SetNumUninitialized(Geometry.Num());
    if (!Geometry.IsValid())
    {
        return;
    }

    const bool bUseMask = Mask && Mask->Size == Geometry.Size;
    if (Mode == ETerrainPreviewMode::Auto)
    {
        Mode = bUseMask ? ETerrainPreviewMode::Grayscale : ETerrainPreviewMode::Color;
    }

    float MinHeight, MaxHeight;
    Geometry.GetMinMax(MinHeight, MaxHeight);
    const float InvRange = 1.0f / FMath::Max(MaxHeight - MinHeight, 1e-6f);

    // Light from the north-west, 40 degrees above the horizon.
    const FVector3f LightDir = FVector3f(-0.6f, -0.6f, 0.75f).GetSafeNormal();
    const float HeightScale = Context.TerrainHeightMeters / Context.PixelSizeMeters();
    const int32 Size = Geometry.Size;

    ParallelFor(Size, [&](int32 Y)
    {
        for (int32 X = 0; X < Size; ++X)
        {
            const int32 I = Y * Size + X;
            float GX, GY;
            Geometry.Gradient(X, Y, GX, GY);
            const float SlopeDeg = Context.SlopeDegrees(GX, GY);

            FLinearColor Color;
            if (bUseMask)
            {
                const float M = FMath::Clamp(Mask->Data[I], 0.0f, 1.0f);
                Color = Mode == ETerrainPreviewMode::Grayscale
                    ? FLinearColor(M, M, M) * 0.92f + FLinearColor(0.04f, 0.04f, 0.05f)
                    : SampleStops(HeatStops, M);
            }
            else
            {
                switch (Mode)
                {
                case ETerrainPreviewMode::Grayscale:
                {
                    const float V = FMath::Clamp(Geometry.Data[I], 0.0f, 1.0f);
                    Color = FLinearColor(V, V, V);
                    break;
                }
                case ETerrainPreviewMode::Slope:
                    Color = SampleStops(HeatStops, SlopeDeg / 60.0f);
                    break;
                case ETerrainPreviewMode::Walkable:
                    Color = TerrainDesignerPlayability::WalkableColor(SlopeDeg);
                    break;
                case ETerrainPreviewMode::Color:
                default:
                {
                    const float T = (Geometry.Data[I] - MinHeight) * InvRange;
                    const float RockAmount = FMath::SmoothStep(28.0f, 45.0f, SlopeDeg) * (1.0f - FMath::SmoothStep(0.88f, 0.97f, T) * 0.6f);
                    Color = FMath::Lerp(SampleStops(HeightStops, T), RockColor, RockAmount);
                    break;
                }
                }
            }

            if (bApplyShade)
            {
                const FVector3f Normal = FVector3f(-GX * HeightScale, -GY * HeightScale, 1.0f).GetSafeNormal();
                const float Lambert = FMath::Max(0.0f, FVector3f::DotProduct(Normal, LightDir));
                Color *= 0.30f + 0.85f * Lambert;
            }

            Color.A = 1.0f;
            OutColors[I] = SRGBToLinear(Color);
        }
    });
}

void TerrainDesignerColorize::ApplyWaterTint(TArray<FLinearColor>& InOutColors, const FTerrainHeightfield& Water)
{
    if (Water.Num() != InOutColors.Num())
    {
        return;
    }

    // sRGB water blue (FColor -> FLinearColor converts to linear).
    const FLinearColor WaterColor(FColor(38, 104, 158));
    ParallelFor(InOutColors.Num(), [&](int32 I)
    {
        const float W = Water.Data[I];
        if (W <= 0.0f)
        {
            return;
        }
        // Soft river edges fade in; full water keeps a little relief shading.
        const float Alpha = 0.85f * FMath::Clamp(W * 3.0f, 0.0f, 1.0f);
        const FLinearColor Base = InOutColors[I];
        const float Shade = FMath::Clamp(0.75f + 0.5f * Base.GetLuminance(), 0.75f, 1.15f);
        FLinearColor Tinted = FMath::Lerp(Base, WaterColor * Shade, Alpha);
        Tinted.A = 1.0f;
        InOutColors[I] = Tinted;
    });
}
