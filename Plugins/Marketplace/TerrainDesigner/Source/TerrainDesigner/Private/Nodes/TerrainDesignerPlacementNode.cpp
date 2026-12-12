// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerPlacementNode.h"

#include "Async/ParallelFor.h"
#include "Noise/TerrainNoise.h"

const FName UTerrainDesignerPlacementNode::FlowPinName(TEXT("Flow"));
const FName UTerrainDesignerPlacementNode::WearPinName(TEXT("Wear"));
const FName UTerrainDesignerPlacementNode::DepositsPinName(TEXT("Deposits"));
const FName UTerrainDesignerPlacementNode::WaterPinName(TEXT("Water"));
const FName UTerrainDesignerPlacementNode::ExcludePinName(TEXT("Exclude"));
const FName UTerrainDesignerPlacementNode::NoSpawnPinName(TEXT("NoSpawn"));
const FName UTerrainDesignerPlacementNode::TreePinName(TEXT("TreeDensity"));
const FName UTerrainDesignerPlacementNode::RockPinName(TEXT("RockOutcrop"));
const FName UTerrainDesignerPlacementNode::OrePinName(TEXT("OreSpots"));
const FName UTerrainDesignerPlacementNode::GrassPinName(TEXT("GrassDensity"));

namespace
{
    FORCEINLINE float Saturate(float V) { return FMath::Clamp(V, 0.0f, 1.0f); }

    // 1 below Limit, 0 above, soft over +-Falloff/2.
    FORCEINLINE float Below(float V, float Limit, float Falloff)
    {
        return Falloff > 0.0f ? 1.0f - FMath::SmoothStep(Limit - 0.5f * Falloff, Limit + 0.5f * Falloff, V) : (V < Limit ? 1.0f : 0.0f);
    }

    FORCEINLINE float Band(float V, float Lo, float Hi, float Falloff)
    {
        return (1.0f - Below(V, Lo, Falloff)) * Below(V, Hi, Falloff);
    }

    // Value of the Percentile-th sample of Values (> 0 entries only), strided for speed.
    float PercentileOf(const TArray<float>& Values, float Percentile)
    {
        const int32 Stride = FMath::Max(1, Values.Num() / 65536);
        TArray<float> Samples;
        Samples.Reserve(Values.Num() / Stride + 1);
        for (int32 I = 0; I < Values.Num(); I += Stride)
        {
            Samples.Add(Values[I]);
        }
        if (Samples.IsEmpty())
        {
            return 0.0f;
        }
        Samples.Sort();
        return Samples[FMath::Clamp(FMath::FloorToInt32(Percentile * (Samples.Num() - 1)), 0, Samples.Num() - 1)];
    }
}

TSharedPtr<FTerrainOp> UTerrainDesignerPlacementNode::CreateOp() const
{
    struct FParams
    {
        float TreeMaxSlope, TreeMinHeight, TreeMaxHeight, TreeFlowExclusion, TreeVariation, TreeVariationScale;
        float RockMinSlope;
        float OreMinSlope, OreMaxSlope, OreMinHeight, OreMaxHeight, OreSpacing, OreSpotRadius, OreCellChance;
        float GrassMaxSlope, SlopeFalloff;
        uint32 Seed;
    };
    const FParams P{
        TreeMaxSlope, Saturate(FMath::Min(TreeMinHeight, TreeMaxHeight)), Saturate(FMath::Max(TreeMinHeight, TreeMaxHeight)),
        FMath::Clamp(TreeFlowExclusionPercent, 0.0f, 50.0f) / 100.0f, Saturate(TreeVariation), FMath::Max(10.0f, TreeVariationScaleMeters),
        RockMinSlope,
        FMath::Min(OreMinSlope, OreMaxSlope), FMath::Max(OreMinSlope, OreMaxSlope),
        Saturate(FMath::Min(OreMinHeight, OreMaxHeight)), Saturate(FMath::Max(OreMinHeight, OreMaxHeight)),
        FMath::Max(20.0f, OreSpacingMeters), FMath::Max(1.0f, OreSpotRadiusMeters), Saturate(OreCellChance),
        GrassMaxSlope, FMath::Max(0.0f, SlopeFalloff), uint32(FMath::Max(0, Seed)) };

    return MakeTerrainOp([P](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Height = *Inputs[0];
        const int32 Size = Height.Size;
        auto Optional = [&](int32 Index) -> const FTerrainHeightfield*
        {
            const FTerrainHeightfield* F = Inputs[Index];
            return F && F->Size == Size ? F : nullptr;
        };
        const FTerrainHeightfield* Flow = Optional(1);
        const FTerrainHeightfield* Wear = Optional(2);
        const FTerrainHeightfield* Deposits = Optional(3);
        const FTerrainHeightfield* Water = Optional(4);
        const FTerrainHeightfield* Exclude = Optional(5);
        for (FTerrainHeightfield& Out : Outputs)
        {
            Out.Initialize(Size);
        }

        float MinH, MaxH;
        Height.GetMinMax(MinH, MaxH);
        const float InvRange = MaxH > MinH ? 1.0f / (MaxH - MinH) : 0.0f;

        // Main flow lines: the top TreeFlowExclusion share of the Flow mask.
        float FlowLo = 2.0f, FlowHi = 3.0f;
        if (Flow && P.TreeFlowExclusion > 0.0f)
        {
            const float Cut = PercentileOf(Flow->Data, 1.0f - P.TreeFlowExclusion);
            FlowLo = Cut * 0.9f;
            FlowHi = FMath::Max(Cut * 1.1f, FlowLo + 1e-4f);
        }

        // Context sized to this heightfield (slope in real degrees).
        FTerrainDesignerEvalContext SizeContext = Context;
        SizeContext.Resolution = Size;
        const FVector2f Offset(float(TerrainNoise::Hash01(TerrainNoise::Pcg(P.Seed))) * 1000.0f,
                               float(TerrainNoise::Hash01(TerrainNoise::Pcg(P.Seed ^ 0x5A5A5A5Au))) * 1000.0f);

        TerrainOpUtils::ForEachPixel(Context, Size, [&](int32 X, int32 Y, float U, float V, int32 I)
        {
            float GX, GY;
            Height.Gradient(X, Y, GX, GY);
            const float Slope = SizeContext.SlopeDegrees(GX, GY);
            const float H = (Height.Data[I] - MinH) * InvRange;
            const float NoSpawn = Saturate(FMath::Max(Water ? Water->Data[I] : 0.0f, Exclude ? Exclude->Data[I] : 0.0f));
            const float Free = 1.0f - NoSpawn;
            const FVector2f World((U - 0.5f) * Context.TerrainScaleMeters, (V - 0.5f) * Context.TerrainScaleMeters);

            // Trees.
            const float Variation = TerrainNoise::Fbm(World / P.TreeVariationScale + Offset, P.Seed + 101u, 4, 2.0f, 0.5f);
            const float Patches = FMath::Lerp(1.0f, FMath::SmoothStep(0.3f, 0.7f, Variation), P.TreeVariation);
            const float NotStream = Flow ? 1.0f - FMath::SmoothStep(FlowLo, FlowHi, Flow->Data[I]) : 1.0f;
            const float Tree = Below(Slope, P.TreeMaxSlope, P.SlopeFalloff) * Band(H, P.TreeMinHeight, P.TreeMaxHeight, 0.03f)
                * NotStream * Patches * Free;

            // Rocks: steep, worn ground.
            const float Rock = (1.0f - Below(Slope, P.RockMinSlope, P.SlopeFalloff))
                * (Wear ? FMath::SmoothStep(0.0f, 0.5f, Wear->Data[I]) : 1.0f) * Free;

            // Ore: sparse islands around Voronoi feature points, on medium slopes.
            const TerrainNoise::FVoronoiSample Cell = TerrainNoise::Voronoi(World / P.OreSpacing + Offset, P.Seed + 202u, 0.8f);
            const float SpotRadius = P.OreSpotRadius / P.OreSpacing; // in cell units
            const float Island = Cell.CellValue < P.OreCellChance
                ? 1.0f - FMath::SmoothStep(SpotRadius * 0.6f, SpotRadius, Cell.F1) : 0.0f;
            const FTerrainHeightfield* OreSource = Deposits ? Deposits : Wear;
            const float Ore = Island * Band(Slope, P.OreMinSlope, P.OreMaxSlope, P.SlopeFalloff)
                * Band(H, P.OreMinHeight, P.OreMaxHeight, 0.03f)
                * (OreSource ? FMath::SmoothStep(0.0f, 0.3f, OreSource->Data[I]) : 1.0f) * Free;

            // Grass: gentle ground, thinner under trees, never in water.
            const float Grass = Below(Slope, P.GrassMaxSlope, P.SlopeFalloff) * (1.0f - Tree * 0.5f)
                * (1.0f - Saturate(Water ? Water->Data[I] : 0.0f));

            Outputs[0].Data[I] = Saturate(Tree);
            Outputs[1].Data[I] = Saturate(Rock);
            Outputs[2].Data[I] = Saturate(Ore);
            Outputs[3].Data[I] = Saturate(Grass);
            Outputs[4].Data[I] = NoSpawn;
        });
        return true;
    });
}
