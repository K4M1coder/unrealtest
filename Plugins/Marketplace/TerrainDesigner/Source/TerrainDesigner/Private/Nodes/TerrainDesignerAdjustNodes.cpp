// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerAdjustNodes.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerAdjustNodes"

FText UTerrainDesignerAdjustNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Adjustments");
}

TSharedPtr<FTerrainOp> UTerrainDesignerClampNode::CreateOp() const
{
    const float Lo = FMath::Min(Min, Max);
    const float Hi = FMath::Max(Min, Max);
    const bool bLocalRemap = bRemap;
    return MakeModifierOp([=](const FTerrainDesignerEvalContext&, FTerrainHeightfield& Out, FString&)
    {
        const float Range = FMath::Max(Hi - Lo, 1e-6f);
        for (float& V : Out.Data)
        {
            V = FMath::Clamp(V, Lo, Hi);
            if (bLocalRemap)
            {
                V = (V - Lo) / Range;
            }
        }
        return true;
    });
}

TSharedPtr<FTerrainOp> UTerrainDesignerAutoLevelNode::CreateOp() const
{
    return MakeModifierOp([](const FTerrainDesignerEvalContext&, FTerrainHeightfield& Out, FString&)
    {
        Out.Normalize();
        return true;
    });
}

TSharedPtr<FTerrainOp> UTerrainDesignerInvertNode::CreateOp() const
{
    return MakeModifierOp([](const FTerrainDesignerEvalContext&, FTerrainHeightfield& Out, FString&)
    {
        for (float& V : Out.Data)
        {
            V = 1.0f - V;
        }
        return true;
    });
}

TSharedPtr<FTerrainOp> UTerrainDesignerLevelsNode::CreateOp() const
{
    const float LocalInMin = InMin;
    const float LocalInRange = FMath::Max(InMax - InMin, 1e-4f);
    const float InvGamma = 1.0f / FMath::Max(0.1f, Gamma);
    const float LocalOutMin = OutMin;
    const float LocalOutMax = OutMax;
    return MakeModifierOp([=](const FTerrainDesignerEvalContext&, FTerrainHeightfield& Out, FString&)
    {
        for (float& V : Out.Data)
        {
            const float T = FMath::Clamp((V - LocalInMin) / LocalInRange, 0.0f, 1.0f);
            V = FMath::Lerp(LocalOutMin, LocalOutMax, FMath::Pow(T, InvGamma));
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
