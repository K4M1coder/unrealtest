// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerCombineNode.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerCombineNode"

const FName UTerrainDesignerCombineNode::Input2PinName(TEXT("Input2"));

FText UTerrainDesignerCombineNode::GetMenuCategory() const
{
    return LOCTEXT("Category", "Combine");
}

FText UTerrainDesignerCombineNode::GetTerrainNodeTitle() const
{
    return FText::Format(
        LOCTEXT("TitleWithMode", "Combine ({0})"),
        StaticEnum<ETerrainCombineMode>()->GetDisplayNameTextByValue(int64(Mode)));
}

static float CombineValues(ETerrainCombineMode Mode, float A, float B)
{
    switch (Mode)
    {
    case ETerrainCombineMode::Blend:      return B;
    case ETerrainCombineMode::Add:        return A + B;
    case ETerrainCombineMode::Screen:     return 1.0f - (1.0f - A) * (1.0f - B);
    case ETerrainCombineMode::Subtract:   return A - B;
    case ETerrainCombineMode::Difference: return FMath::Abs(A - B);
    case ETerrainCombineMode::Multiply:   return A * B;
    case ETerrainCombineMode::Divide:     return B > 1e-4f ? A / B : A;
    case ETerrainCombineMode::Max:        return FMath::Max(A, B);
    case ETerrainCombineMode::Min:        return FMath::Min(A, B);
    case ETerrainCombineMode::HardLight:
        return B < 0.5f ? 2.0f * A * B : 1.0f - 2.0f * (1.0f - A) * (1.0f - B);
    case ETerrainCombineMode::SoftLight:
        return (1.0f - 2.0f * B) * A * A + 2.0f * B * A;
    }
    return A;
}

TSharedPtr<FTerrainOp> UTerrainDesignerCombineNode::CreateOp() const
{
    const ETerrainCombineMode LocalMode = Mode;
    const float LocalRatio = FMath::Clamp(Ratio, 0.0f, 1.0f);
    const ETerrainPostProcess LocalClamp = Clamp;

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
    {
        const FTerrainHeightfield& A = *Inputs[0];
        const FTerrainHeightfield& B = *Inputs[1];
        const FTerrainHeightfield* Mask = Inputs[2];

        if (A.Size != B.Size || (Mask && Mask->Size != A.Size))
        {
            OutError = TEXT("Combine: input sizes do not match.");
            return false;
        }

        FTerrainHeightfield& Out = Outputs[0];
        Out.Initialize(A.Size);
        TerrainOpUtils::ForEachPixel(Context, A.Size, [&](int32, int32, float, float, int32 I)
        {
            const float ValueA = A.Data[I];
            const float Result = FMath::Lerp(ValueA, CombineValues(LocalMode, ValueA, B.Data[I]), LocalRatio);
            const float M = Mask ? FMath::Clamp(Mask->Data[I], 0.0f, 1.0f) : 1.0f;
            Out.Data[I] = FMath::Lerp(ValueA, Result, M);
        });

        if (LocalClamp == ETerrainPostProcess::Clamp)
        {
            Out.Clamp01();
        }
        else if (LocalClamp == ETerrainPostProcess::Normalize)
        {
            Out.Normalize();
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
