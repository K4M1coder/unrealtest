// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerRerouteNode.generated.h"

// Wire knot for tidy graphs. Double-click a wire to insert one.
// The evaluator follows reroutes directly, so they cost nothing.
UCLASS(meta = (DisplayName = "Reroute", ToolTip = "Wire knot to route connections. Tip: double-click a wire."))
class TERRAINDESIGNER_API UTerrainDesignerRerouteNode : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual TArray<FTerrainPinDesc> GetInputPins() const override { return { TerrainPins::In(InputPinName) }; }
    virtual FText GetMenuCategory() const override;
    virtual FText GetTerrainNodeTitle() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.4f, 0.4f, 0.4f); }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

    virtual bool ShouldDrawNodeAsControlPointOnly(int32& OutInputPinIndex, int32& OutOutputPinIndex) const override;
    virtual bool ShouldOverridePinNames() const override { return true; }
    virtual FText GetPinNameOverride(const UEdGraphPin& Pin) const override { return FText::GetEmpty(); }
    virtual bool CanSplitPin(const UEdGraphPin* Pin) const override { return false; }

    UEdGraphPin* GetInPin() const;
    UEdGraphPin* GetOutPin() const;
};
