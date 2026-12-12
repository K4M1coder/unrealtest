// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerWaterNodes.h"

#include "Hydrology/TerrainHydrology.h"

#include "Async/ParallelFor.h"
#include "Math/RandomStream.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerWaterNodes"

const FName UTerrainDesignerRiversNode::RiversPinName(TEXT("Rivers"));
const FName UTerrainDesignerRiversNode::DepthPinName(TEXT("Depth"));
const FName UTerrainDesignerLakesNode::WaterPinName(TEXT("Water"));
const FName UTerrainDesignerLakesNode::DepthPinName(TEXT("Depth"));
const FName UTerrainDesignerLakesNode::ShorePinName(TEXT("Shore"));
const FName UTerrainDesignerSeaNode::WaterPinName(TEXT("Water"));
const FName UTerrainDesignerSeaNode::ShorePinName(TEXT("Shore"));
const FName UTerrainDesignerSeaNode::DepthPinName(TEXT("Depth"));

namespace
{
    using FInputs = TConstArrayView<const FTerrainHeightfield*>;
    using FOutputs = TArray<FTerrainHeightfield>;

    void SetOutput(FTerrainHeightfield& Out, int32 Size, TArray<float>&& Data)
    {
        Out.Size = Size;
        Out.Data = MoveTemp(Data);
    }

    float CellAreaM2(const FTerrainDesignerEvalContext& Context)
    {
        return Context.PixelSizeMeters() * Context.PixelSizeMeters();
    }
}

FText UTerrainDesignerWaterNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Water");
}

// ---------------------------------------------------------------------------
// FlowMap
// ---------------------------------------------------------------------------

FText UTerrainDesignerFlowMapNode::GetMenuCategory() const
{
    return LOCTEXT("DataCategory", "Data");
}

TSharedPtr<FTerrainOp> UTerrainDesignerFlowMapNode::CreateOp() const
{
    const float Exponent = 1.0f / FMath::Clamp(Intensity, 0.1f, 4.0f);
    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs Inputs, FOutputs& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        TerrainHydrology::FDrainage Drainage;
        if (!TerrainHydrology::ComputeDrainage(Input, Context, Drainage))
        {
            OutError = TEXT("Cancelled");
            return false;
        }

        TArray<float> Area;
        TerrainHydrology::AccumulateFlow(Drainage, Input.Size, CellAreaM2(Context), Inputs[1], Area);

        // Normalized against the whole terrain area, so it does not depend on resolution.
        constexpr float ReferenceArea = 1000.0f;
        const float TotalArea = Context.TerrainScaleMeters * Context.TerrainScaleMeters;
        const float InvMax = 1.0f / FMath::Loge(1.0f + TotalArea / ReferenceArea);
        ParallelFor(Input.Size, [&](int32 Y)
        {
            for (float& V : TArrayView<float>(Area.GetData() + Y * Input.Size, Input.Size))
            {
                V = FMath::Pow(FMath::Clamp(FMath::Loge(1.0f + V / ReferenceArea) * InvMax, 0.0f, 1.0f), Exponent);
            }
        });
        SetOutput(Outputs[0], Input.Size, MoveTemp(Area));
        return true;
    });
}

// ---------------------------------------------------------------------------
// Rivers
// ---------------------------------------------------------------------------

TerrainHydrology::FRiverParams UTerrainDesignerRiversNode::MakeRiverParams() const
{
    TerrainHydrology::FRiverParams Params;
    Params.Water = Water;
    Params.WidthMeters = WidthMeters;
    Params.DepthMeters = DepthMeters;
    Params.Meander = Meander;
    Params.Seed = uint32(FMath::Max(0, Seed));
    return Params;
}

TSharedPtr<FTerrainOp> UTerrainDesignerRiversNode::CreateOp() const
{
    const TerrainHydrology::FRiverParams Params = MakeRiverParams();
    const float LocalValley = FMath::Clamp(RiverValley, 0.0f, 1.0f);

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs Inputs, FOutputs& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        const int32 Size = Input.Size;
        const int32 Num = Input.Num();
        const float PixelM = Context.PixelSizeMeters();
        const float HeightM = Context.TerrainHeightMeters;

        TArray<TerrainHydrology::FRiverPath> Paths;
        if (!TerrainHydrology::BuildRiverPaths(Input, Inputs[1], Context, Params, Paths))
        {
            OutError = TEXT("Cancelled");
            return false;
        }

        // Valley side slope: 35 deg (narrow) .. 6 deg (wide), in normalized height per pixel.
        const float SideTan = FMath::Tan(FMath::DegreesToRadians(FMath::Lerp(35.0f, 6.0f, LocalValley))) * PixelM / HeightM;

        // Per pixel: lowest carve target and strongest blend weight (order independent).
        TArray<float> Target, Weight, RiverMask, DepthMask;
        Target.Init(TNumericLimits<float>::Max(), Num);
        Weight.SetNumZeroed(Num);
        RiverMask.SetNumZeroed(Num);
        DepthMask.SetNumZeroed(Num);

        for (const TerrainHydrology::FRiverPath& Path : Paths)
        {
            if (Context.IsCancelled())
            {
                OutError = TEXT("Cancelled");
                return false;
            }
            const TArray<FVector2f>& Points = Path.Points;
            const int32 Count = Points.Num();

            // Stamp channel + valley capsules along the reach.
            int32 Prev = 0;
            for (int32 I = 1; I < Count; ++I)
            {
                const float StampR = Path.HalfWidthPx[I] * (2.0f + 10.0f * LocalValley) + 2.0f;
                const bool bLast = I == Count - 1;
                if (!bLast && FVector2f::Distance(Points[Prev], Points[I]) < FMath::Max(1.0f, StampR * 0.25f))
                {
                    continue;
                }
                const FVector2f P0 = Points[Prev], P1 = Points[I];
                const float R0 = Path.HalfWidthPx[Prev], R1 = Path.HalfWidthPx[I];
                const float B0 = Path.Bed[Prev], B1 = Path.Bed[I];
                const float D0 = Path.DepthN[Prev], D1 = Path.DepthN[I];
                const FVector2f Seg = P1 - P0;
                const float SegLen2 = FMath::Max(1e-6f, Seg.SizeSquared());

                const int32 MinX = FMath::Max(0, FMath::FloorToInt32(FMath::Min(P0.X, P1.X) - StampR));
                const int32 MaxX = FMath::Min(Size - 1, FMath::CeilToInt32(FMath::Max(P0.X, P1.X) + StampR));
                const int32 MinY = FMath::Max(0, FMath::FloorToInt32(FMath::Min(P0.Y, P1.Y) - StampR));
                const int32 MaxY = FMath::Min(Size - 1, FMath::CeilToInt32(FMath::Max(P0.Y, P1.Y) + StampR));
                for (int32 Y = MinY; Y <= MaxY; ++Y)
                {
                    for (int32 X = MinX; X <= MaxX; ++X)
                    {
                        const FVector2f P{ float(X), float(Y) };
                        const float T = FMath::Clamp(FVector2f::DotProduct(P - P0, Seg) / SegLen2, 0.0f, 1.0f);
                        const float D = FVector2f::Distance(P, P0 + Seg * T);
                        if (D >= StampR)
                        {
                            continue;
                        }
                        const float R = FMath::Lerp(R0, R1, T);
                        const float Bed = FMath::Lerp(B0, B1, T);
                        const float Depth = FMath::Lerp(D0, D1, T);
                        const int32 Index = Y * Size + X;

                        float Tgt, Channel;
                        if (D <= R)
                        {
                            const float Q = 1.0f - (D / R) * (D / R); // parabolic channel
                            Tgt = Bed - Depth * Q;
                            Channel = 1.0f;
                            DepthMask[Index] = FMath::Max(DepthMask[Index], Q);
                        }
                        else
                        {
                            Tgt = Bed + (D - R) * SideTan; // valley side
                            Channel = FMath::Clamp(R + 1.0f - D, 0.0f, 1.0f);
                        }
                        Target[Index] = FMath::Min(Target[Index], Tgt);
                        Weight[Index] = FMath::Max(Weight[Index], 1.0f - FMath::SmoothStep(0.7f * StampR, StampR, D));
                        RiverMask[Index] = FMath::Max(RiverMask[Index], Channel);
                    }
                }
                Prev = I;
            }
        }

        TArray<float> Carved;
        Carved.SetNumUninitialized(Num);
        ParallelFor(Num, [&](int32 I)
        {
            const float H = Input.Data[I];
            Carved[I] = Weight[I] > 0.0f ? FMath::Lerp(H, FMath::Min(H, Target[I]), Weight[I]) : H;
        });

        SetOutput(Outputs[0], Size, MoveTemp(Carved));
        SetOutput(Outputs[1], Size, MoveTemp(RiverMask));
        SetOutput(Outputs[2], Size, MoveTemp(DepthMask));
        return true;
    });
}

// ---------------------------------------------------------------------------
// Lakes
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerLakesNode::CreateOp() const
{
    const float LocalMinDepth = FMath::Max(0.0f, MinDepthMeters);
    const float LocalMinArea = FMath::Max(0.0f, MinAreaM2);
    const float LocalShore = FMath::Max(1.0f, ShoreWidthMeters);
    const bool bLocalFill = bFillWithWater;

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs Inputs, FOutputs& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        const FTerrainHeightfield* Mask = Inputs[1];
        const int32 Size = Input.Size;
        const int32 Num = Input.Num();

        TerrainHydrology::FDrainage Drainage;
        if (!TerrainHydrology::ComputeDrainage(Input, Context, Drainage))
        {
            OutError = TEXT("Cancelled");
            return false;
        }

        // Group flooded cells into lakes and keep those deep and large enough.
        const float MinDepthNormalized = LocalMinDepth / Context.TerrainHeightMeters;
        const float CellArea = CellAreaM2(Context);
        TArray<float> WaterMask, DepthMask;
        WaterMask.SetNumZeroed(Num);
        DepthMask.SetNumZeroed(Num);
        TBitArray<> Visited(false, Num);
        // Depressions too small or too shallow to be lakes: filled in the output
        // terrain so they neither count as lakes nor stay behind as pits.
        TBitArray<> FillCell(false, Num);
        TArray<int32> Component, Stack;
        float MaxKeptDepth = 0.0f;

        // Flooded = filled at least 1 cm (and at least two flood buckets) above the
        // terrain. Millimetre fills from the bucketed flood order grow with the cell
        // count and would otherwise chain lakes along channels and flats at 4k / 8k.
        float MinH = TNumericLimits<float>::Max(), MaxH = TNumericLimits<float>::Lowest();
        for (const float H : Input.Data)
        {
            MinH = FMath::Min(MinH, H);
            MaxH = FMath::Max(MaxH, H);
        }
        const float FloodEpsilon = FMath::Max(0.01f / Context.TerrainHeightMeters,
            2.0f * (MaxH - MinH) / float((1 << 18) - 1));
        auto IsFlooded = [&](int32 Cell) { return Drainage.Filled[Cell] - Input.Data[Cell] > FloodEpsilon; };

        for (int32 Start = 0; Start < Num; ++Start)
        {
            if (Visited[Start] || !IsFlooded(Start))
            {
                continue;
            }

            Component.Reset();
            Stack.Reset();
            Stack.Add(Start);
            Visited[Start] = true;
            float MaxDepth = 0.0f;
            while (!Stack.IsEmpty())
            {
                const int32 Cell = Stack.Pop(EAllowShrinking::No);
                Component.Add(Cell);
                MaxDepth = FMath::Max(MaxDepth, Drainage.Filled[Cell] - Input.Data[Cell]);

                // 8-connected like the D8 drainage: a lake touching itself diagonally is one lake.
                const int32 X = Cell % Size, Y = Cell / Size;
                for (int32 DY = -1; DY <= 1; ++DY)
                {
                    for (int32 DX = -1; DX <= 1; ++DX)
                    {
                        const int32 NX = X + DX, NY = Y + DY;
                        if ((DX == 0 && DY == 0) || NX < 0 || NY < 0 || NX >= Size || NY >= Size)
                        {
                            continue;
                        }
                        const int32 N = NY * Size + NX;
                        if (!Visited[N] && IsFlooded(N))
                        {
                            Visited[N] = true;
                            Stack.Add(N);
                        }
                    }
                }
            }

            if (MaxDepth < MinDepthNormalized || Component.Num() * CellArea < LocalMinArea)
            {
                for (const int32 Cell : Component)
                {
                    FillCell[Cell] = true;
                }
                continue;
            }
            MaxKeptDepth = FMath::Max(MaxKeptDepth, MaxDepth);
            for (const int32 Cell : Component)
            {
                const float M = Mask ? FMath::Clamp(Mask->Data[Cell], 0.0f, 1.0f) : 1.0f;
                WaterMask[Cell] = M;
                DepthMask[Cell] = (Drainage.Filled[Cell] - Input.Data[Cell]) * M;
            }
        }

        if (Context.IsCancelled())
        {
            OutError = TEXT("Cancelled");
            return false;
        }

        const float InvMaxDepth = MaxKeptDepth > 0.0f ? 1.0f / MaxKeptDepth : 0.0f;
        for (float& D : DepthMask)
        {
            D = FMath::Clamp(D * InvMaxDepth, 0.0f, 1.0f);
        }

        TArray<float> Shore;
        TerrainHydrology::ShoreMask(WaterMask, Size, Context.MetersToPixels(LocalShore), Shore);

        TArray<float> Terrain = Input.Data;
        for (int32 I = 0; I < Num; ++I)
        {
            if (FillCell[I])
            {
                Terrain[I] = Drainage.Filled[I];
            }
            else if (bLocalFill)
            {
                Terrain[I] = FMath::Lerp(Input.Data[I], Drainage.Filled[I], WaterMask[I]);
            }
        }

        SetOutput(Outputs[0], Size, MoveTemp(Terrain));
        SetOutput(Outputs[1], Size, MoveTemp(WaterMask));
        SetOutput(Outputs[2], Size, MoveTemp(DepthMask));
        SetOutput(Outputs[3], Size, MoveTemp(Shore));
        return true;
    });
}

// ---------------------------------------------------------------------------
// Sea
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerSeaNode::CreateOp() const
{
    const float LocalLevel = FMath::Clamp(Level, 0.0f, 1.0f);
    const float LocalShore = FMath::Max(1.0f, ShoreWidthMeters);
    const float LocalErosion = FMath::Clamp(CoastalErosion, 0.0f, 1.0f);
    const bool bLocalEdgeOnly = bOnlyConnectedToEdge;

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs Inputs, FOutputs& Outputs, FString&)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        const FTerrainHeightfield* Mask = Inputs[1];
        const int32 Size = Input.Size;
        const int32 Num = Input.Num();

        TArray<float> WaterMask;
        WaterMask.SetNumZeroed(Num);
        if (bLocalEdgeOnly)
        {
            // Ocean: below sea level and connected to the map edge.
            TArray<int32> Stack;
            auto TrySeed = [&](int32 Cell)
            {
                if (WaterMask[Cell] == 0.0f && Input.Data[Cell] < LocalLevel)
                {
                    WaterMask[Cell] = 1.0f;
                    Stack.Add(Cell);
                }
            };
            for (int32 I = 0; I < Size; ++I)
            {
                TrySeed(I);
                TrySeed((Size - 1) * Size + I);
                TrySeed(I * Size);
                TrySeed(I * Size + Size - 1);
            }
            while (!Stack.IsEmpty())
            {
                const int32 Cell = Stack.Pop(EAllowShrinking::No);
                // 8-connected (as the drainage): a diagonal-only gap connects at every resolution.
                const int32 X = Cell % Size, Y = Cell / Size;
                for (int32 DY = -1; DY <= 1; ++DY)
                {
                    for (int32 DX = -1; DX <= 1; ++DX)
                    {
                        const int32 NX = X + DX, NY = Y + DY;
                        if ((DX != 0 || DY != 0) && NX >= 0 && NY >= 0 && NX < Size && NY < Size)
                        {
                            TrySeed(NY * Size + NX);
                        }
                    }
                }
            }
        }
        else
        {
            for (int32 I = 0; I < Num; ++I)
            {
                WaterMask[I] = Input.Data[I] < LocalLevel ? 1.0f : 0.0f;
            }
        }

        TArray<float> Shore;
        TerrainHydrology::ShoreMask(WaterMask, Size, Context.MetersToPixels(LocalShore), Shore);

        TArray<float> Terrain;
        TArray<float> DepthMask;
        Terrain.SetNumUninitialized(Num);
        DepthMask.SetNumZeroed(Num);
        const float InvLevel = LocalLevel > 1e-4f ? 1.0f / LocalLevel : 0.0f;
        for (int32 I = 0; I < Num; ++I)
        {
            const float H = Input.Data[I];
            const float M = Mask ? FMath::Clamp(Mask->Data[I], 0.0f, 1.0f) : 1.0f;
            // Beaches: pull land near the waterline towards sea level.
            const float Beach = LocalLevel + (H - LocalLevel) * 0.25f;
            Terrain[I] = FMath::Lerp(H, Beach, Shore[I] * LocalErosion * M);
            DepthMask[I] = WaterMask[I] * FMath::Clamp((LocalLevel - H) * InvLevel, 0.0f, 1.0f);
            WaterMask[I] *= M;
            Shore[I] *= M;
        }

        SetOutput(Outputs[0], Size, MoveTemp(Terrain));
        SetOutput(Outputs[1], Size, MoveTemp(WaterMask));
        SetOutput(Outputs[2], Size, MoveTemp(Shore));
        SetOutput(Outputs[3], Size, MoveTemp(DepthMask));
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
