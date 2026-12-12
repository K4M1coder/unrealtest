// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerFlattenNode.h"

#include "Async/ParallelFor.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerFlattenNode"

const FName UTerrainDesignerFlattenNode::AreaPinName(TEXT("Area"));

FText UTerrainDesignerFlattenNode::GetMenuCategory() const
{
    return LOCTEXT("Category", "Landforms");
}

namespace
{
    // 8-connected regions of Mask > 0.5. Returns the region count; Labels = INDEX_NONE outside.
    int32 LabelRegions(const FTerrainHeightfield& Mask, TArray<int32>& Labels)
    {
        const int32 Size = Mask.Size;
        Labels.Init(INDEX_NONE, Mask.Num());
        TArray<int32> Stack;
        int32 Count = 0;
        for (int32 Start = 0; Start < Mask.Num(); ++Start)
        {
            if (Labels[Start] != INDEX_NONE || Mask.Data[Start] <= 0.5f)
            {
                continue;
            }
            Labels[Start] = Count;
            Stack.Add(Start);
            while (!Stack.IsEmpty())
            {
                const int32 I = Stack.Pop(EAllowShrinking::No);
                const int32 X = I % Size, Y = I / Size;
                for (int32 DY = -1; DY <= 1; ++DY)
                {
                    for (int32 DX = -1; DX <= 1; ++DX)
                    {
                        const int32 NX = X + DX, NY = Y + DY;
                        if (NX < 0 || NY < 0 || NX >= Size || NY >= Size)
                        {
                            continue;
                        }
                        const int32 J = NY * Size + NX;
                        if (Labels[J] == INDEX_NONE && Mask.Data[J] > 0.5f)
                        {
                            Labels[J] = Count;
                            Stack.Add(J);
                        }
                    }
                }
            }
            ++Count;
        }
        return Count;
    }
}

TSharedPtr<FTerrainOp> UTerrainDesignerFlattenNode::CreateOp() const
{
    const ETerrainFlattenTarget LocalTarget = Target;
    const float LocalHeightM = TargetHeightMeters;
    const float LocalFalloff = FMath::Max(0.0f, FalloffMeters);
    const float LocalStrength = FMath::Clamp(Strength, 0.0f, 1.0f);

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        if (!Inputs[1] || Inputs[1]->Size != Input.Size)
        {
            OutError = TEXT("Flatten Area needs an Area mask.");
            return false;
        }
        const int32 Size = Input.Size;
        const int32 Num = Input.Num();

        FTerrainHeightfield Core = *Inputs[1];
        Core.Clamp01();

        // Target height inside the areas (per region mean, or fixed).
        FTerrainHeightfield TargetTimesCore;
        TargetTimesCore.Initialize(Size);
        if (LocalTarget == ETerrainFlattenTarget::Fixed)
        {
            const float T = LocalHeightM / FMath::Max(1.0f, Context.TerrainHeightMeters);
            for (int32 I = 0; I < Num; ++I)
            {
                TargetTimesCore.Data[I] = T * Core.Data[I];
            }
        }
        else
        {
            TArray<int32> Labels;
            const int32 NumRegions = LabelRegions(Core, Labels);
            TArray<double> Sum, Weight;
            Sum.SetNumZeroed(NumRegions);
            Weight.SetNumZeroed(NumRegions);
            for (int32 I = 0; I < Num; ++I)
            {
                if (Labels[I] != INDEX_NONE)
                {
                    Sum[Labels[I]] += double(Input.Data[I]) * Core.Data[I];
                    Weight[Labels[I]] += Core.Data[I];
                }
            }
            for (int32 I = 0; I < Num; ++I)
            {
                // Faint mask values outside any region (< 0.5) do not take part.
                const int32 L = Labels[I];
                if (L == INDEX_NONE)
                {
                    Core.Data[I] = 0.0f;
                    continue;
                }
                TargetTimesCore.Data[I] = float(Sum[L] / FMath::Max(Weight[L], 1e-9)) * Core.Data[I];
            }
        }

        // Soft edges: blur the area and the target the same way (normalized
        // convolution), so the target reaches smoothly into the falloff band.
        FTerrainHeightfield Blend = Core;
        const float SigmaPx = Context.MetersToPixels(LocalFalloff) * 0.5f;
        TerrainOpUtils::GaussianBlur(Blend, SigmaPx);
        TerrainOpUtils::GaussianBlur(TargetTimesCore, SigmaPx);

        Outputs[0].Initialize(Size);
        Outputs[1].Initialize(Size);
        ParallelFor(Num, [&](int32 I)
        {
            const float B = Blend.Data[I];
            const float W = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(B * 2.0f, 0.0f, 1.0f)) * LocalStrength;
            const float TargetValue = B > 1e-6f ? TargetTimesCore.Data[I] / B : Input.Data[I];
            Outputs[0].Data[I] = FMath::Lerp(Input.Data[I], TargetValue, W);
            Outputs[1].Data[I] = W;
        });
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
