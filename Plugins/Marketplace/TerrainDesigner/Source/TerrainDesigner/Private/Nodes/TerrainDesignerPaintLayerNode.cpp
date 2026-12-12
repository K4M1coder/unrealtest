// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerPaintLayerNode.h"

#include "LandscapeLayerInfoObject.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerPaintLayerNode"

FText UTerrainDesignerPaintLayerNode::GetTerrainNodeTitle() const
{
    return FText::Format(LOCTEXT("Title", "Paint Layer: {0}"), FText::FromName(LayerName));
}

FText UTerrainDesignerPaintLayerNode::GetMenuCategory() const
{
    return LOCTEXT("Category", "Output");
}

TSharedPtr<FTerrainOp> UTerrainDesignerPaintLayerNode::CreateOp() const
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
        // Unconnected mask = the layer covers everything (typical for the base layer).
        const FTerrainHeightfield* Mask = Inputs[0];
        for (int32 I = 0; I < Out.Num(); ++I)
        {
            Out.Data[I] = Mask ? FMath::Clamp(Mask->Data[I], 0.0f, 1.0f) : 1.0f;
        }
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
