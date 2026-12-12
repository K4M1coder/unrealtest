// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerRerouteNode.h"

#include "EdGraph/EdGraphPin.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerRerouteNode"

FText UTerrainDesignerRerouteNode::GetMenuCategory() const
{
    return LOCTEXT("Category", "Utility");
}

FText UTerrainDesignerRerouteNode::GetTerrainNodeTitle() const
{
    return LOCTEXT("Title", "Reroute");
}

bool UTerrainDesignerRerouteNode::ShouldDrawNodeAsControlPointOnly(int32& OutInputPinIndex, int32& OutOutputPinIndex) const
{
    OutInputPinIndex = Pins.IndexOfByPredicate([](const UEdGraphPin* Pin) { return Pin && Pin->Direction == EGPD_Input; });
    OutOutputPinIndex = Pins.IndexOfByPredicate([](const UEdGraphPin* Pin) { return Pin && Pin->Direction == EGPD_Output; });
    return OutInputPinIndex != INDEX_NONE && OutOutputPinIndex != INDEX_NONE;
}

UEdGraphPin* UTerrainDesignerRerouteNode::GetInPin() const
{
    return FindInputPin(InputPinName);
}

UEdGraphPin* UTerrainDesignerRerouteNode::GetOutPin() const
{
    for (UEdGraphPin* Pin : Pins)
    {
        if (Pin && Pin->Direction == EGPD_Output)
        {
            return Pin;
        }
    }
    return nullptr;
}

// Only used when the reroute itself is previewed; chains skip it.
TSharedPtr<FTerrainOp> UTerrainDesignerRerouteNode::CreateOp() const
{
    return MakeTerrainOp([](const FTerrainDesignerEvalContext&, TConstArrayView<const FTerrainHeightfield*> Inputs,
        TArray<FTerrainHeightfield>& Outputs, FString&)
    {
        Outputs[0] = *Inputs[0];
        return true;
    });
}

#undef LOCTEXT_NAMESPACE
