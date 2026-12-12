// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerSculpt.h"

#include "Async/ParallelFor.h"

float FTerrainDesignerSculptLayer::SampleMeters(float U, float V) const
{
    if (IsEmpty())
    {
        return 0.0f;
    }
    const float Max = float(Size - 1);
    const float PX = FMath::Clamp(U, 0.0f, 1.0f) * Max;
    const float PY = FMath::Clamp(V, 0.0f, 1.0f) * Max;
    const int32 X0 = FMath::Min(int32(PX), Size - 2);
    const int32 Y0 = FMath::Min(int32(PY), Size - 2);
    const float FX = PX - X0, FY = PY - Y0;
    const float* Row0 = DeltaMeters.GetData() + Y0 * Size + X0;
    const float* Row1 = Row0 + Size;
    return FMath::Lerp(FMath::Lerp(Row0[0], Row0[1], FX), FMath::Lerp(Row1[0], Row1[1], FX), FY);
}

int32 TerrainDesignerSculpt::ChooseLayerSize(float TerrainScaleMeters)
{
    return TerrainScaleMeters <= 5120.0f ? 1025 : 2049;
}

void TerrainDesignerSculpt::EnsureLayer(FTerrainDesignerSculptLayer& Layer, float TerrainScaleMeters)
{
    if (Layer.IsEmpty())
    {
        Layer.Size = ChooseLayerSize(TerrainScaleMeters);
        Layer.DeltaMeters.SetNumZeroed(Layer.Size * Layer.Size);
    }
}

void TerrainDesignerSculpt::Apply(const FTerrainDesignerSculptLayer& Layer, const FTerrainDesignerEvalContext& Context,
    FTerrainHeightfield& InOut)
{
    if (Layer.IsEmpty() || !InOut.IsValid())
    {
        return;
    }
    const int32 Size = InOut.Size;
    const float Inv = 1.0f / float(Size - 1);
    const float InvHeight = 1.0f / FMath::Max(1.0f, Context.TerrainHeightMeters);
    ParallelFor(Size, [&](int32 Y)
    {
        float* Row = InOut.Data.GetData() + Y * Size;
        for (int32 X = 0; X < Size; ++X)
        {
            const float D = Layer.SampleMeters(X * Inv, Y * Inv);
            if (D != 0.0f)
            {
                Row[X] = FMath::Clamp(Row[X] + D * InvHeight, 0.0f, 1.0f);
            }
        }
    });
}

void TerrainDesignerSculpt::ApplyRegion(const FTerrainDesignerSculptLayer& Layer, const FTerrainDesignerEvalContext& Context,
    const FTerrainHeightfield& Base, FTerrainHeightfield& InOut, const FBox2f& UVBox)
{
    if (!UVBox.bIsValid || !Base.IsValid() || Base.Size != InOut.Size)
    {
        return;
    }
    const int32 Size = InOut.Size;
    const float Max = float(Size - 1);
    const int32 X0 = FMath::Clamp(FMath::FloorToInt32(UVBox.Min.X * Max) - 1, 0, Size - 1);
    const int32 X1 = FMath::Clamp(FMath::CeilToInt32(UVBox.Max.X * Max) + 1, 0, Size - 1);
    const int32 Y0 = FMath::Clamp(FMath::FloorToInt32(UVBox.Min.Y * Max) - 1, 0, Size - 1);
    const int32 Y1 = FMath::Clamp(FMath::CeilToInt32(UVBox.Max.Y * Max) + 1, 0, Size - 1);
    const float Inv = 1.0f / Max;
    const float InvHeight = 1.0f / FMath::Max(1.0f, Context.TerrainHeightMeters);
    ParallelFor(Y1 - Y0 + 1, [&](int32 Row)
    {
        const int32 Y = Y0 + Row;
        for (int32 X = X0; X <= X1; ++X)
        {
            const int32 I = Y * Size + X;
            InOut.Data[I] = FMath::Clamp(Base.Data[I] + Layer.SampleMeters(X * Inv, Y * Inv) * InvHeight, 0.0f, 1.0f);
        }
    });
}

float TerrainDesignerSculpt::HeightMetersAt(const FTerrainDesignerSculptLayer& Layer, const FTerrainHeightfield& Base,
    const FTerrainDesignerEvalContext& Context, const FVector2f& UV)
{
    const float BaseH = Base.IsValid() ? Base.SampleUV(UV.X, UV.Y) : 0.0f;
    return FMath::Clamp(BaseH * Context.TerrainHeightMeters + Layer.SampleMeters(UV.X, UV.Y), 0.0f, Context.TerrainHeightMeters);
}

FBox2f TerrainDesignerSculpt::ApplyDab(FTerrainDesignerSculptLayer& Layer, const FDab& Dab,
    const FTerrainHeightfield& Base, const FTerrainDesignerEvalContext& Context)
{
    EnsureLayer(Layer, Context.TerrainScaleMeters);
    const int32 N = Layer.Size;
    const float CellM = Context.TerrainScaleMeters / float(N - 1);
    const float R = FMath::Max(0.75f, Dab.RadiusMeters / CellM); // cells
    const float Inner = R * (1.0f - FMath::Clamp(Dab.Falloff, 0.0f, 1.0f));
    const FVector2f C = Dab.UV * float(N - 1);

    const int32 X0 = FMath::Clamp(FMath::FloorToInt32(C.X - R) - 1, 0, N - 1);
    const int32 X1 = FMath::Clamp(FMath::CeilToInt32(C.X + R) + 1, 0, N - 1);
    const int32 Y0 = FMath::Clamp(FMath::FloorToInt32(C.Y - R) - 1, 0, N - 1);
    const int32 Y1 = FMath::Clamp(FMath::CeilToInt32(C.Y + R) + 1, 0, N - 1);
    if (X1 <= X0 || Y1 <= Y0)
    {
        return FBox2f(ForceInit);
    }
    const int32 W = X1 - X0 + 1, H = Y1 - Y0 + 1;
    const float Inv = 1.0f / float(N - 1);
    const float HeightM = Context.TerrainHeightMeters;

    // Brush weight per cell (1 inside the hard core, smooth to 0 at the radius).
    TArray<float> Weight;
    Weight.SetNumUninitialized(W * H);
    for (int32 Y = 0; Y < H; ++Y)
    {
        for (int32 X = 0; X < W; ++X)
        {
            const float D = FVector2f::Distance(FVector2f(float(X0 + X), float(Y0 + Y)), C);
            Weight[Y * W + X] = D <= Inner ? 1.0f : 1.0f - FMath::SmoothStep(Inner, R, D);
        }
    }

    // Current heights (generated + sculpt) for the tools that pull towards a target.
    TArray<float> Current;
    if (Dab.Tool == ETerrainSculptTool::Smooth || Dab.Tool == ETerrainSculptTool::Flatten)
    {
        Current.SetNumUninitialized(W * H);
        ParallelFor(H, [&](int32 Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                const float U = (X0 + X) * Inv, V = (Y0 + Y) * Inv;
                const float BaseH = Base.IsValid() ? Base.SampleUV(U, V) * HeightM : 0.0f;
                Current[Y * W + X] = BaseH + Layer.DeltaMeters[(Y0 + Y) * N + X0 + X];
            }
        });
    }

    // Rate-based like Landscape mode: holding the brush keeps working.
    const float S = FMath::Clamp(Dab.Strength, 0.0f, 1.0f);
    const float Dt = FMath::Clamp(Dab.DeltaTime, 0.0f, 0.1f);
    const float Pull = 1.0f - FMath::Exp(-6.0f * S * Dt); // fraction towards the target per dab

    switch (Dab.Tool)
    {
    case ETerrainSculptTool::Sculpt:
    {
        // Height change per second scales with the brush, so a big brush shapes hills
        // and a small one shapes details at the same speed relative to its size.
        const float Amount = 0.1f * Dab.RadiusMeters * S * Dt * (Dab.bInvert ? -1.0f : 1.0f);
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                float& D = Layer.DeltaMeters[(Y0 + Y) * N + X0 + X];
                D = FMath::Clamp(D + Amount * Weight[Y * W + X], -HeightM, HeightM);
            }
        }
        break;
    }
    case ETerrainSculptTool::Flatten:
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                const int32 L = Y * W + X;
                Layer.DeltaMeters[(Y0 + Y) * N + X0 + X] += (Dab.FlattenHeightMeters - Current[L]) * Pull * Weight[L];
            }
        }
        break;
    case ETerrainSculptTool::Smooth:
    {
        // Separable box blur of the current heights, radius ~20% of the brush.
        const int32 K = FMath::Clamp(FMath::RoundToInt32(0.2f * R), 1, 64);
        TArray<float> Temp, Blurred;
        Temp.SetNumUninitialized(W * H);
        Blurred.SetNumUninitialized(W * H);
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                float Sum = 0.0f;
                int32 Count = 0;
                for (int32 DX = FMath::Max(0, X - K); DX <= FMath::Min(W - 1, X + K); ++DX)
                {
                    Sum += Current[Y * W + DX];
                    ++Count;
                }
                Temp[Y * W + X] = Sum / Count;
            }
        }
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                float Sum = 0.0f;
                int32 Count = 0;
                for (int32 DY = FMath::Max(0, Y - K); DY <= FMath::Min(H - 1, Y + K); ++DY)
                {
                    Sum += Temp[DY * W + X];
                    ++Count;
                }
                Blurred[Y * W + X] = Sum / Count;
            }
        }
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                const int32 L = Y * W + X;
                Layer.DeltaMeters[(Y0 + Y) * N + X0 + X] += (Blurred[L] - Current[L]) * Pull * Weight[L];
            }
        }
        break;
    }
    case ETerrainSculptTool::Erase:
        for (int32 Y = 0; Y < H; ++Y)
        {
            for (int32 X = 0; X < W; ++X)
            {
                Layer.DeltaMeters[(Y0 + Y) * N + X0 + X] *= 1.0f - Pull * Weight[Y * W + X];
            }
        }
        break;
    }

    return FBox2f(FVector2f(X0 * Inv, Y0 * Inv), FVector2f(X1 * Inv, Y1 * Inv));
}
