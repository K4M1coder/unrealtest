// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphSchema.h"
#include "TerrainDesignerGraphSchema.generated.h"

UCLASS()
class TERRAINDESIGNER_API UTerrainDesignerGraphSchema : public UEdGraphSchema
{
    GENERATED_BODY()

public:
    virtual void GetGraphContextActions(FGraphContextMenuBuilder& ContextMenuBuilder) const override;

    virtual const FPinConnectionResponse CanCreateConnection(
        const UEdGraphPin* A,
        const UEdGraphPin* B
    ) const override;

    // Link edits notify the graph so the asset editor refreshes its preview.
    virtual bool TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const override;
    virtual void BreakPinLinks(UEdGraphPin& TargetPin, bool bSendsNodeNotification) const override;
    virtual void BreakSinglePinLink(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin) const override;

    virtual void CreateDefaultNodesForGraph(UEdGraph& Graph) const override;

    virtual FLinearColor GetPinTypeColor(const FEdGraphPinType& PinType) const override;

    // Comments (right-click menu, C key) and reroute knots (double-click a wire).
    virtual TSharedPtr<FEdGraphSchemaAction> GetCreateCommentAction() const override;
    virtual void OnPinConnectionDoubleCicked(UEdGraphPin* PinA, UEdGraphPin* PinB, const FVector2f& GraphPosition) const override;
};
