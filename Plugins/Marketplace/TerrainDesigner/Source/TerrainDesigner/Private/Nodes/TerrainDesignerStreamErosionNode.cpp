// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerStreamErosionNode.h"

#include "Async/ParallelFor.h"
#include "Hydrology/TerrainHydrology.h"

const FName UTerrainDesignerStreamErosionNode::FlowPinName(TEXT("Flow"));
const FName UTerrainDesignerStreamErosionNode::ErosionPinName(TEXT("Erosion"));

namespace
{
    int32 SimSize(ETerrainSimQuality Quality)
    {
        switch (Quality)
        {
        case ETerrainSimQuality::Draft: return 257;
        case ETerrainSimQuality::High:  return 1025;
        default:                        return 513;
        }
    }

}

TSharedPtr<FTerrainOp> UTerrainDesignerStreamErosionNode::CreateOp() const
{
    struct FParams
    {
        int32 Iterations;
        float Kn;          // nondimensional stream power coefficient
        float UpliftTotal; // fraction of terrain height added over the run (scaled by input)
        float Diffusion;   // explicit hillslope diffusion per iteration (<= 0.25 stable)
        int32 Size;
    };
    const FParams P{
        FMath::RoundToInt32(FMath::Lerp(5.0f, 80.0f, FMath::Clamp(Duration, 0.0f, 1.0f))),
        0.05f * FMath::Clamp(Strength, 0.0f, 1.0f),
        0.5f * FMath::Clamp(Uplift, 0.0f, 1.0f),
        0.2f * FMath::Clamp(Softness, 0.0f, 1.0f),
        SimSize(Quality) };

    return MakeTerrainOp([P](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        const FTerrainHeightfield* Mask = Inputs[1]; // erodibility
        const int32 N = P.Size;
        const int32 Num = N * N;
        const float HeightM = Context.TerrainHeightMeters;
        const float Dx = Context.TerrainScaleMeters / float(N - 1);

        // Simulation grid in meters.
        FTerrainHeightfield H0;
        TerrainOpUtils::ResampleField(Input, N, H0);
        FTerrainHeightfield Erodibility;
        if (Mask)
        {
            TerrainOpUtils::ResampleField(*Mask, N, Erodibility);
        }
        float MaxInput = 1e-6f;
        for (float& V : H0.Data)
        {
            MaxInput = FMath::Max(MaxInput, V);
            V *= HeightM;
        }

        FTerrainHeightfield H = H0;
        TArray<float> Eroded;
        Eroded.SetNumZeroed(Num);
        TArray<float> Scratch;
        Scratch.SetNumUninitialized(Num);
        TArray<float> Area;
        TerrainHydrology::FDrainage Drainage;

        const float UpliftPerIter = P.UpliftTotal * HeightM / float(FMath::Max(1, P.Iterations)) / MaxInput;
        const float Diagonal = UE_SQRT_2 * Dx;

        for (int32 Iter = 0; Iter < P.Iterations; ++Iter)
        {
            if (Context.IsCancelled() || !TerrainHydrology::ComputeDrainage(H, Context, Drainage))
            {
                OutError = TEXT("Cancelled");
                return false;
            }
            TerrainHydrology::AccumulateFlow(Drainage, N, Dx * Dx, nullptr, Area);

            // Uplift shaped by the input (ranges stay high, lowlands stay low).
            if (UpliftPerIter > 0.0f)
            {
                for (int32 I = 0; I < Num; ++I)
                {
                    H.Data[I] += UpliftPerIter * H0.Data[I] / HeightM;
                }
            }

            // Implicit stream power (Braun & Willett 2013), n = 1, m = 0.5.
            // Receivers come first in flood order, so each update sees its
            // receiver's new height. Border outlets stay fixed (base level).
            for (const int32 Cell : Drainage.Order)
            {
                const int32 Down = Drainage.Receiver[Cell];
                if (Down == INDEX_NONE || H.Data[Cell] <= H.Data[Down])
                {
                    continue; // outlet, or pit/flat: left for lakes
                }
                const bool bDiagonal = (Cell % N != Down % N) && (Cell / N != Down / N);
                const float Dist = bDiagonal ? Diagonal : Dx;
                const float K = Mask ? P.Kn * FMath::Clamp(Erodibility.Data[Cell], 0.0f, 1.0f) : P.Kn;
                const float F = K * FMath::Sqrt(Area[Cell]) / Dist;
                const float Before = H.Data[Cell];
                const float After = (Before + F * H.Data[Down]) / (1.0f + F);
                H.Data[Cell] = After;
                Eroded[Cell] += Before - After;
            }

            // Hillslope diffusion (interior only).
            if (P.Diffusion > 0.0f)
            {
                ParallelFor(N, [&](int32 Y)
                {
                    for (int32 X = 0; X < N; ++X)
                    {
                        const int32 I = Y * N + X;
                        if (X == 0 || Y == 0 || X == N - 1 || Y == N - 1)
                        {
                            Scratch[I] = H.Data[I];
                            continue;
                        }
                        const float Lap = H.Data[I - 1] + H.Data[I + 1] + H.Data[I - N] + H.Data[I + N] - 4.0f * H.Data[I];
                        Scratch[I] = H.Data[I] + P.Diffusion * Lap;
                    }
                });
                Swap(H.Data, Scratch);
            }
        }

        // Final drainage for the Flow mask.
        if (!TerrainHydrology::ComputeDrainage(H, Context, Drainage))
        {
            OutError = TEXT("Cancelled");
            return false;
        }
        TerrainHydrology::AccumulateFlow(Drainage, N, Dx * Dx, nullptr, Area);

        // Sim-resolution change (normalized), flow and erosion masks.
        FTerrainHeightfield Delta, Flow, Erosion;
        Delta.Initialize(N);
        Flow.Initialize(N);
        Erosion.Initialize(N);
        constexpr float ReferenceArea = 1000.0f;
        const float InvLogTotal = 1.0f / FMath::Loge(1.0f + Context.TerrainScaleMeters * Context.TerrainScaleMeters / ReferenceArea);
        float MaxEroded = 1e-6f;
        for (const float E : Eroded)
        {
            MaxEroded = FMath::Max(MaxEroded, E);
        }
        for (int32 I = 0; I < Num; ++I)
        {
            Delta.Data[I] = (H.Data[I] - H0.Data[I]) / HeightM;
            Flow.Data[I] = FMath::Clamp(FMath::Loge(1.0f + Area[I] / ReferenceArea) * InvLogTotal, 0.0f, 1.0f);
            Erosion.Data[I] = FMath::Sqrt(FMath::Clamp(Eroded[I] / MaxEroded, 0.0f, 1.0f));
        }

        // Apply to the full-resolution input so its fine detail is kept.
        const int32 Size = Input.Size;
        Outputs[0].Initialize(Size);
        Outputs[1].Initialize(Size);
        Outputs[2].Initialize(Size);
        const float Inv = 1.0f / float(Size - 1);
        ParallelFor(Size, [&](int32 Y)
        {
            for (int32 X = 0; X < Size; ++X)
            {
                const float U = X * Inv, V = Y * Inv;
                const int32 I = Y * Size + X;
                Outputs[0].Data[I] = Input.Data[I] + Delta.SampleUV(U, V);
                Outputs[1].Data[I] = Flow.SampleUV(U, V);
                Outputs[2].Data[I] = Erosion.SampleUV(U, V);
            }
        });
        return true;
    });
}
