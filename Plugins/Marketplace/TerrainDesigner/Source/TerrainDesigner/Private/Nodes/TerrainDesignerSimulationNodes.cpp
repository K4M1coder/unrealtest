// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerSimulationNodes.h"

#include "Async/ParallelFor.h"
#include "Hydrology/TerrainHydrology.h"
#include "Math/RandomStream.h"
#include "TerrainDesignerCompute.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerSimulationNodes"

const FName UTerrainDesignerErosionNode::FlowPinName(TEXT("Flow"));
const FName UTerrainDesignerErosionNode::WearPinName(TEXT("Wear"));
const FName UTerrainDesignerErosionNode::DepositsPinName(TEXT("Deposits"));

FText UTerrainDesignerSimulationNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Simulate");
}

namespace
{
    // Scales accumulated values to a 0..1 mask using the 99.5th percentile,
    // so a few extreme cells do not wash out the rest.
    void NormalizeToMask(TArray<float>& Values, bool bLog)
    {
        if (bLog)
        {
            for (float& V : Values)
            {
                V = FMath::Loge(1.0f + FMath::Max(0.0f, V));
            }
        }

        const int32 Stride = FMath::Max(1, Values.Num() / 65536);
        TArray<float> Samples;
        Samples.Reserve(Values.Num() / Stride + 1);
        float MaxValue = 0.0f;
        for (int32 I = 0; I < Values.Num(); I += Stride)
        {
            if (Values[I] > 0.0f)
            {
                Samples.Add(Values[I]);
                MaxValue = FMath::Max(MaxValue, Values[I]);
            }
        }
        if (Samples.IsEmpty())
        {
            FMemory::Memzero(Values.GetData(), Values.Num() * sizeof(float));
            return;
        }
        Samples.Sort();
        float Reference = Samples[FMath::FloorToInt32(0.995f * (Samples.Num() - 1))];
        if (Reference <= 0.0f)
        {
            Reference = MaxValue;
        }
        const float Inv = 1.0f / Reference;
        for (float& V : Values)
        {
            V = FMath::Clamp(V * Inv, 0.0f, 1.0f);
        }
    }

    struct FHeightAndGradient
    {
        float Height;
        float GradX;
        float GradY;
    };

    FORCEINLINE FHeightAndGradient SampleHeightAndGradient(const TArray<float>& H, int32 Size, float PX, float PY)
    {
        const int32 X0 = int32(PX);
        const int32 Y0 = int32(PY);
        const float FX = PX - X0;
        const float FY = PY - Y0;
        const int32 I = Y0 * Size + X0;
        const float NW = H[I], NE = H[I + 1], SW = H[I + Size], SE = H[I + Size + 1];
        return {
            NW * (1 - FX) * (1 - FY) + NE * FX * (1 - FY) + SW * (1 - FX) * FY + SE * FX * FY,
            (NE - NW) * (1 - FY) + (SE - SW) * FY,
            (SW - NW) * (1 - FX) + (SE - NE) * FX
        };
    }
}

// ---------------------------------------------------------------------------
// Erosion
// ---------------------------------------------------------------------------
//
// Droplet erosion on a world-space simulation grid ("Feature Scale"):
//  - the input is resampled to a grid with cell = Feature Scale / 4, which
//    depends only on the terrain size, never on the output resolution;
//  - heights are meters, capacity comes from the real slope (tan) and a
//    bounded speed, and no step can cut below the next cell;
//  - erosion and deposition both use the same smooth brush;
//  - only the (slightly smoothed) height change is upsampled onto the
//    full-resolution input, so its detail is kept and no pixel noise appears.

namespace
{
    struct FErosionGrid
    {
        int32 Size = 0;           // cells per side
        float Cell = 1.0f;        // meters
        float BrushRadius = 2.0f; // cells
    };

    FErosionGrid MakeErosionGrid(float TerrainScaleMeters, float FeatureScale)
    {
        constexpr int32 MinCells = 65;
        constexpr int32 MaxCells = 2049;
        FErosionGrid Grid;
        const float TargetCell = FMath::Max(0.5f, FeatureScale * 0.25f);
        Grid.Size = FMath::Clamp(FMath::RoundToInt32(TerrainScaleMeters / TargetCell) + 1, MinCells, MaxCells);
        Grid.Cell = TerrainScaleMeters / float(Grid.Size - 1);
        // Brush diameter = Feature Scale / 2 (radius of two cells on the nominal grid).
        Grid.BrushRadius = FMath::Clamp(FeatureScale * 0.25f / Grid.Cell * 2.0f, 1.0f, 4.0f);
        return Grid;
    }

    void BuildBrush(float Radius, TArray<FIntPoint>& OutOffsets, TArray<float>& OutWeights)
    {
        const int32 RadiusCeil = FMath::CeilToInt32(Radius);
        float WeightSum = 0.0f;
        for (int32 DY = -RadiusCeil; DY <= RadiusCeil; ++DY)
        {
            for (int32 DX = -RadiusCeil; DX <= RadiusCeil; ++DX)
            {
                const float Dist = FMath::Sqrt(float(DX * DX + DY * DY));
                if (Dist <= Radius)
                {
                    // Smooth (cosine) falloff: no ring at the brush edge.
                    const float W = 0.5f + 0.5f * FMath::Cos(UE_PI * Dist / (Radius + 1.0f));
                    OutOffsets.Add(FIntPoint(DX, DY));
                    OutWeights.Add(W);
                    WeightSum += W;
                }
            }
        }
        for (float& W : OutWeights)
        {
            W /= WeightSum;
        }
    }

    // Separable 3-tap gaussian (sigma 0.75 cells).
    void SmallBlur(FTerrainHeightfield& Field)
    {
        const float Side = FMath::Exp(-1.0f / (2.0f * 0.75f * 0.75f));
        const float W0 = 1.0f / (1.0f + 2.0f * Side);
        const float W1 = Side * W0;
        const int32 Size = Field.Size;
        TArray<float> Temp;
        Temp.SetNumUninitialized(Field.Num());
        ParallelFor(Size, [&](int32 Y)
        {
            const float* Row = &Field.Data[Y * Size];
            for (int32 X = 0; X < Size; ++X)
            {
                Temp[Y * Size + X] = W0 * Row[X] + W1 * (Row[FMath::Max(X - 1, 0)] + Row[FMath::Min(X + 1, Size - 1)]);
            }
        });
        ParallelFor(Size, [&](int32 Y)
        {
            const int32 Up = FMath::Max(Y - 1, 0) * Size;
            const int32 Down = FMath::Min(Y + 1, Size - 1) * Size;
            for (int32 X = 0; X < Size; ++X)
            {
                Field.Data[Y * Size + X] = W0 * Temp[Y * Size + X] + W1 * (Temp[Up + X] + Temp[Down + X]);
            }
        });
    }
}

void UTerrainDesignerErosionNode::PostLoad()
{
    Super::PostLoad();

    // Old graphs: brush radius was ErosionScale / 200 m. Mapped so the old
    // default (5000) becomes the new default Feature Scale (30 m).
    if (ErosionScale > 0.0f)
    {
        FeatureScale = FMath::Clamp(ErosionScale * 0.006f, 5.0f, 200.0f);
        ErosionScale = 0.0f;
    }
}

TSharedPtr<FTerrainOp> UTerrainDesignerErosionNode::CreateOp() const
{
    struct FParams
    {
        float Duration, Downcutting, FeatureScale, SuspendedLoad, BedLoad, CoarseSediments;
        int32 Seed;
    };
    const FParams P{
        FMath::Clamp(Duration, 0.01f, 1.0f), FMath::Clamp(Downcutting, 0.0f, 1.0f),
        FMath::Clamp(FeatureScale, 5.0f, 200.0f), FMath::Clamp(SuspendedLoad, 0.0f, 1.0f),
        FMath::Clamp(BedLoad, 0.0f, 1.0f), FMath::Clamp(CoarseSediments, 0.0f, 1.0f), Seed };

    return MakeTerrainOp([P](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        const FTerrainHeightfield* Mask = Inputs[1];
        const int32 Size = Input.Size;
        const int32 Num = Input.Num();
        const float HeightM = FMath::Max(1.0f, Context.TerrainHeightMeters);

        // World-space simulation grid, heights in meters.
        const FErosionGrid Grid = MakeErosionGrid(Context.TerrainScaleMeters, P.FeatureScale);
        const int32 N = Grid.Size;
        const int32 NumCells = N * N;
        FTerrainHeightfield SimInput;
        TerrainOpUtils::ResampleField(Input, N, SimInput);
        for (float& V : SimInput.Data)
        {
            V = FMath::Max(0.0f, V) * HeightM;
        }
        TArray<float> H = SimInput.Data;

        TArray<float> Flow, Wear, Deposits;
        Flow.SetNumZeroed(NumCells);
        Wear.SetNumZeroed(NumCells);
        Deposits.SetNumZeroed(NumCells);

        TArray<FIntPoint> BrushOffsets;
        TArray<float> BrushWeights;
        BuildBrush(Grid.BrushRadius, BrushOffsets, BrushWeights);

        const float Inertia = 0.05f;
        const float CapacityFactor = FMath::Lerp(2.0f, 10.0f, P.BedLoad);
        const float MinCapacity = 0.01f; // meters
        const float ErodeSpeed = FMath::Lerp(0.1f, 0.7f, P.Downcutting);
        const float DepositSpeed = FMath::Lerp(0.05f, 0.6f, P.CoarseSediments) * (1.0f - 0.75f * P.SuspendedLoad);
        const float Evaporation = 0.02f;
        const float Gravity = 4.0f;
        const float MaxSpeed = 4.0f;
        const float InvCell = 1.0f / Grid.Cell;
        const int32 MaxLifetime = 48; // steps of one cell (= 12 Feature Scales)
        const int32 NumDroplets = FMath::Max(1, int32(P.Duration * float(NumCells) * 0.6f));
        const float MaxPos = float(N - 1) - 0.001f;

        // GPU: droplets in parallel batches (statistically the same erosion).
        bool bDoneOnGpu = false;
        if (Context.bUseGPU && TerrainDesignerCompute::IsAvailable())
        {
            TerrainDesignerCompute::FErosionParams Gpu;
            Gpu.Size = N;
            Gpu.NumDroplets = NumDroplets;
            Gpu.MaxLifetime = MaxLifetime;
            Gpu.Inertia = Inertia;
            Gpu.CapacityFactor = CapacityFactor;
            Gpu.MinCapacity = MinCapacity;
            Gpu.ErodeSpeed = ErodeSpeed;
            Gpu.DepositSpeed = DepositSpeed;
            Gpu.Evaporation = Evaporation;
            Gpu.Gravity = Gravity;
            Gpu.MaxSpeed = MaxSpeed;
            Gpu.InvCellSize = InvCell;
            Gpu.Seed = uint32(FMath::Max(0, P.Seed));
            Gpu.BrushOffsets = BrushOffsets;
            Gpu.BrushWeights = BrushWeights;
            bDoneOnGpu = TerrainDesignerCompute::RunErosion(H, Flow, Wear, Deposits, Gpu, Context.CancelFlag);
            if (!bDoneOnGpu)
            {
                if (Context.IsCancelled())
                {
                    OutError = TEXT("Cancelled");
                    return false;
                }
                // Fall back to the CPU from a clean state.
                H = SimInput.Data;
                Flow.Init(0.0f, NumCells);
                Wear.Init(0.0f, NumCells);
                Deposits.Init(0.0f, NumCells);
            }
        }

        // Adds Amount (meters; negative = erode) with the brush around a cell.
        // Returns the amount actually applied (heights never go below zero).
        auto ApplyBrush = [&](int32 CX, int32 CY, float Amount, TArray<float>& Accum) -> float
        {
            float Applied = 0.0f;
            for (int32 B = 0; B < BrushOffsets.Num(); ++B)
            {
                const int32 X = CX + BrushOffsets[B].X;
                const int32 Y = CY + BrushOffsets[B].Y;
                if (X < 0 || Y < 0 || X >= N || Y >= N)
                {
                    continue;
                }
                const int32 I = Y * N + X;
                float D = Amount * BrushWeights[B];
                if (D < 0.0f)
                {
                    D = -FMath::Min(H[I], -D);
                }
                H[I] += D;
                Accum[I] += FMath::Abs(D);
                Applied += D;
            }
            return Applied;
        };

        FRandomStream Random(P.Seed);
        for (int32 Droplet = 0; Droplet < (bDoneOnGpu ? 0 : NumDroplets); ++Droplet)
        {
            if ((Droplet & 2047) == 0 && Context.IsCancelled())
            {
                OutError = TEXT("Cancelled");
                return false;
            }

            float PX = Random.FRandRange(0.0f, MaxPos);
            float PY = Random.FRandRange(0.0f, MaxPos);
            float DirX = 0.0f, DirY = 0.0f;
            float Speed = 1.0f, Water = 1.0f, Sediment = 0.0f;

            for (int32 Life = 0; Life < MaxLifetime; ++Life)
            {
                const int32 CellIndex = int32(PY) * N + int32(PX);
                const int32 BX = FMath::RoundToInt32(PX);
                const int32 BY = FMath::RoundToInt32(PY);

                const FHeightAndGradient Here = SampleHeightAndGradient(H, N, PX, PY);

                DirX = DirX * Inertia - Here.GradX * (1.0f - Inertia);
                DirY = DirY * Inertia - Here.GradY * (1.0f - Inertia);
                const float Len = FMath::Sqrt(DirX * DirX + DirY * DirY);
                if (Len < 1e-6f)
                {
                    break;
                }
                DirX /= Len;
                DirY /= Len;
                PX += DirX;
                PY += DirY;

                if (PX < 0.0f || PY < 0.0f || PX >= MaxPos || PY >= MaxPos)
                {
                    break;
                }

                Flow[CellIndex] += Water;

                const float NewHeight = SampleHeightAndGradient(H, N, PX, PY).Height;
                const float DeltaH = NewHeight - Here.Height; // meters over one cell
                const float Slope = -DeltaH * InvCell;        // tan, > 0 downhill
                const float Capacity = FMath::Max(
                    FMath::Max(Slope, 0.0f) * FMath::Min(Speed, MaxSpeed) * Water * CapacityFactor, MinCapacity);

                if (DeltaH > 0.0f || Sediment > Capacity)
                {
                    // Deposit: fill the pit when moving uphill, else settle the excess.
                    const float Amount = DeltaH > 0.0f ? FMath::Min(DeltaH, Sediment) : (Sediment - Capacity) * DepositSpeed;
                    Sediment -= ApplyBrush(BX, BY, Amount, Deposits);
                }
                else
                {
                    // Erode, never below the next cell.
                    const float Amount = FMath::Min((Capacity - Sediment) * ErodeSpeed, -DeltaH * 0.5f);
                    Sediment -= ApplyBrush(BX, BY, -Amount, Wear);
                }

                Speed = FMath::Min(MaxSpeed, FMath::Sqrt(FMath::Max(0.0f, Speed * Speed + Slope * Gravity)));
                Water *= (1.0f - Evaporation);
            }
            // Remaining sediment is carried away (suspended load).
        }

        // Height change on the sim grid, lightly smoothed, then onto the full-res input.
        FTerrainHeightfield Delta;
        Delta.Initialize(N);
        const float InvHeight = 1.0f / HeightM;
        for (int32 I = 0; I < NumCells; ++I)
        {
            Delta.Data[I] = (H[I] - SimInput.Data[I]) * InvHeight;
        }
        SmallBlur(Delta);
        FTerrainHeightfield DeltaOut;
        TerrainOpUtils::ResampleField(Delta, Size, DeltaOut, /*bCubic*/ true);

        FTerrainHeightfield& Out = Outputs[0];
        Out.Initialize(Size);
        for (int32 I = 0; I < Num; ++I)
        {
            Out.Data[I] = Input.Data[I] + DeltaOut.Data[I];
        }

        // Droplets leave tiny closed dips (and the input may have float-level
        // ones). Fill those shallower than a few cm: no micro pits, no micro lakes.
        constexpr float MicroPitDepthMeters = 0.05f;
        if (!TerrainHydrology::FillShallowDepressions(Out, MicroPitDepthMeters / HeightM, Context))
        {
            OutError = TEXT("Cancelled");
            return false;
        }
        TerrainOpUtils::ApplyMask(Input, Mask, Out);

        NormalizeToMask(Flow, /*bLog*/ true);
        NormalizeToMask(Wear, false);
        NormalizeToMask(Deposits, false);

        TArray<float>* Masks[3] = { &Flow, &Wear, &Deposits };
        for (int32 M = 0; M < 3; ++M)
        {
            FTerrainHeightfield SimMask;
            SimMask.Size = N;
            SimMask.Data = MoveTemp(*Masks[M]);
            FTerrainHeightfield& MaskOut = Outputs[M + 1];
            TerrainOpUtils::ResampleField(SimMask, Size, MaskOut);
            for (int32 I = 0; I < Num; ++I)
            {
                const float Weight = Mask ? FMath::Clamp(Mask->Data[I], 0.0f, 1.0f) : 1.0f;
                MaskOut.Data[I] = FMath::Clamp(MaskOut.Data[I], 0.0f, 1.0f) * Weight;
            }
        }
        return true;
    });
}

// ---------------------------------------------------------------------------
// Thermal
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerThermalNode::CreateOp() const
{
    const float LocalTalus = FMath::Clamp(TalusAngle, 1.0f, 89.0f);
    const float Rate = FMath::Clamp(Strength, 0.0f, 1.0f) * 0.5f;
    const int32 LocalIterations = FMath::Clamp(Iterations, 1, 500);

    return MakeModifierOp([=](const FTerrainDesignerEvalContext& Context, FTerrainHeightfield& Out, FString& OutError)
    {
        const int32 Size = Out.Size;
        const int32 Num = Out.Num();
        const int32 Iters = FMath::Clamp(FMath::RoundToInt32(LocalIterations * Context.ResolutionScale()), 1, 4000);
        const float Talus = Context.SlopeToHeightDeltaPerPixel(LocalTalus);

        static const FIntPoint Offsets[8] = {
            { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };
        static const float Distance[8] = { 1, 1, 1, 1, UE_SQRT_2, UE_SQRT_2, UE_SQRT_2, UE_SQRT_2 };

        // GPU first: identical algorithm, much faster at high resolution.
        if (Context.bUseGPU && TerrainDesignerCompute::IsAvailable())
        {
            TerrainDesignerCompute::FThermalParams GpuParams;
            GpuParams.Size = Size;
            GpuParams.Iterations = Iters;
            GpuParams.Talus = Talus;
            GpuParams.Rate = Rate;
            if (TerrainDesignerCompute::RunThermal(Out.Data, GpuParams, Context.CancelFlag))
            {
                return true;
            }
            if (Context.IsCancelled())
            {
                OutError = TEXT("Cancelled");
                return false;
            }
        }

        // CPU: per cell only the outflow factor is stored; flows are recomputed from heights.
        TArray<float> Amount;
        Amount.SetNumZeroed(Num);
        TArray<float> Next;
        Next.SetNumUninitialized(Num);

        for (int32 Iter = 0; Iter < Iters; ++Iter)
        {
            if (Context.IsCancelled())
            {
                OutError = TEXT("Cancelled");
                return false;
            }

            // Pass 1: share of the excess each cell sends downhill.
            ParallelFor(Size, [&](int32 Y)
            {
                for (int32 X = 0; X < Size; ++X)
                {
                    const int32 I = Y * Size + X;
                    const float Here = Out.Data[I];
                    float Sum = 0.0f, MaxExcess = 0.0f;
                    for (int32 K = 0; K < 8; ++K)
                    {
                        const int32 NX = X + Offsets[K].X, NY = Y + Offsets[K].Y;
                        if (NX >= 0 && NY >= 0 && NX < Size && NY < Size)
                        {
                            const float Diff = Here - Out.Data[NY * Size + NX] - Talus * Distance[K];
                            if (Diff > 0.0f)
                            {
                                Sum += Diff;
                                MaxExcess = FMath::Max(MaxExcess, Diff);
                            }
                        }
                    }
                    Amount[I] = Sum > 0.0f ? Rate * MaxExcess / Sum : 0.0f;
                }
            });

            // Pass 2: outflow to lower neighbours, inflow from higher ones.
            ParallelFor(Size, [&](int32 Y)
            {
                for (int32 X = 0; X < Size; ++X)
                {
                    const int32 I = Y * Size + X;
                    const float Here = Out.Data[I];
                    float Value = Here;
                    for (int32 K = 0; K < 8; ++K)
                    {
                        const int32 NX = X + Offsets[K].X, NY = Y + Offsets[K].Y;
                        if (NX >= 0 && NY >= 0 && NX < Size && NY < Size)
                        {
                            const int32 N = NY * Size + NX;
                            const float There = Out.Data[N];
                            const float OutDiff = Here - There - Talus * Distance[K];
                            if (OutDiff > 0.0f)
                            {
                                Value -= OutDiff * Amount[I];
                            }
                            const float InDiff = There - Here - Talus * Distance[K];
                            if (InDiff > 0.0f)
                            {
                                Value += InDiff * Amount[N];
                            }
                        }
                    }
                    Next[I] = Value;
                }
            });
            Swap(Out.Data, Next);
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
