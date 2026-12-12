// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerMaskExportNode.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerMaskExportNode"

FText UTerrainDesignerMaskExportNode::GetTerrainNodeTitle() const
{
    return FText::Format(LOCTEXT("Title", "Mask Export: {0}"), FText::FromString(ExportName));
}

FText UTerrainDesignerMaskExportNode::GetMenuCategory() const
{
    return LOCTEXT("Category", "Output");
}

TSharedPtr<FTerrainOp> UTerrainDesignerMaskExportNode::CreateOp() const
{
    return MakeTerrainOp([](const FTerrainDesignerEvalContext& Context,
        TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
    {
        FTerrainHeightfield& Out = Outputs[0];
        if (!Out.Initialize(Context.Resolution))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        const FTerrainHeightfield* Mask = Inputs[0];
        for (int32 I = 0; I < Out.Num(); ++I)
        {
            Out.Data[I] = Mask ? FMath::Clamp(Mask->Data[I], 0.0f, 1.0f) : 0.0f;
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
