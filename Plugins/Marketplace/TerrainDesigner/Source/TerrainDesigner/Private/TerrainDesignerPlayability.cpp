// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerPlayability.h"

#include "Async/ParallelFor.h"

FString TerrainDesignerPlayability::FStats::GetWarning() const
{
    TArray<FString> Problems;
    if (EasyPercent < TargetEasyPercent)
    {
        Problems.Add(FString::Printf(TEXT("only %.0f%% of the area is below %.0f deg (target %.0f%%)"),
            EasyPercent, EasySlope, TargetEasyPercent));
    }
    if (SteepPercent > TargetSteepMaxPercent)
    {
        Problems.Add(FString::Printf(TEXT("%.0f%% is steeper than %.0f deg, not walkable (target < %.0f%%)"),
            SteepPercent, WalkableSlope, TargetSteepMaxPercent));
    }
    if (Problems.IsEmpty())
    {
        return FString();
    }
    return TEXT("Too steep for a game map: ") + FString::Join(Problems, TEXT("; "))
        + TEXT(". Lower the Terrain Definition height or add Thermal / Erosion.");
}

TerrainDesignerPlayability::FStats TerrainDesignerPlayability::Compute(
    const FTerrainHeightfield& Heights, const FTerrainDesignerEvalContext& Context)
{
    FStats Stats;
    if (!Heights.IsValid())
    {
        return Stats;
    }
    const int32 Size = Heights.Size;
    Stats.Resolution = Size;

    FTerrainDesignerEvalContext SizeContext = Context;
    SizeContext.Resolution = Size; // slope must use this heightfield's pixel size

    struct FRow
    {
        int32 Easy = 0, Medium = 0, Steep = 0;
        double SlopeSum = 0.0;
        float MaxSlope = 0.0f;
    };
    TArray<FRow> Rows;
    Rows.SetNum(Size);
    ParallelFor(Size, [&](int32 Y)
    {
        FRow& Row = Rows[Y];
        for (int32 X = 0; X < Size; ++X)
        {
            float GX, GY;
            Heights.Gradient(X, Y, GX, GY);
            const float Slope = SizeContext.SlopeDegrees(GX, GY);
            Row.Easy += Slope < EasySlope ? 1 : 0;
            Row.Medium += (Slope >= EasySlope && Slope <= WalkableSlope) ? 1 : 0;
            Row.Steep += Slope > WalkableSlope ? 1 : 0;
            Row.SlopeSum += Slope;
            Row.MaxSlope = FMath::Max(Row.MaxSlope, Slope);
        }
    });

    int64 Easy = 0, Medium = 0, Steep = 0;
    double SlopeSum = 0.0;
    for (const FRow& Row : Rows)
    {
        Easy += Row.Easy;
        Medium += Row.Medium;
        Steep += Row.Steep;
        SlopeSum += Row.SlopeSum;
        Stats.MaxSlope = FMath::Max(Stats.MaxSlope, Row.MaxSlope);
    }
    const double Total = double(Heights.Num());
    Stats.EasyPercent = float(100.0 * Easy / Total);
    Stats.MediumPercent = float(100.0 * Medium / Total);
    Stats.SteepPercent = float(100.0 * Steep / Total);
    Stats.MeanSlope = float(SlopeSum / Total);
    return Stats;
}

FLinearColor TerrainDesignerPlayability::WalkableColor(float SlopeDegrees)
{
    static const FLinearColor Green(0.10f, 0.55f, 0.12f);
    static const FLinearColor Yellow(0.85f, 0.70f, 0.05f);
    static const FLinearColor Red(0.75f, 0.06f, 0.04f);
    if (SlopeDegrees < EasySlope + 0.5f)
    {
        return FMath::Lerp(Green, Yellow, FMath::SmoothStep(EasySlope - 0.5f, EasySlope + 0.5f, SlopeDegrees));
    }
    return FMath::Lerp(Yellow, Red, FMath::SmoothStep(WalkableSlope - 0.5f, WalkableSlope + 0.5f, SlopeDegrees));
}
