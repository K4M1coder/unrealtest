// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerOutputNode.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerOutputNode"

const FName UTerrainDesignerOutputNode::HeightPinName(TEXT("Height"));

FText UTerrainDesignerOutputNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("Title", "Landscape Output");
}

FText UTerrainDesignerOutputNode::GetMenuCategory() const
{
    return LOCTEXT("Category", "Output");
}

TSharedPtr<FTerrainOp> UTerrainDesignerOutputNode::CreateOp() const
{
    const ETerrainPostProcess LocalPostProcess = PostProcess;
    return MakeTerrainOp([=](const FTerrainDesignerEvalContext&, TConstArrayView<const FTerrainHeightfield*> Inputs,
        TArray<FTerrainHeightfield>& Outputs, FString&)
    {
        Outputs[0] = *Inputs[0];
        if (LocalPostProcess == ETerrainPostProcess::Clamp)
        {
            Outputs[0].Clamp01();
        }
        else if (LocalPostProcess == ETerrainPostProcess::Normalize)
        {
            Outputs[0].Normalize();
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
