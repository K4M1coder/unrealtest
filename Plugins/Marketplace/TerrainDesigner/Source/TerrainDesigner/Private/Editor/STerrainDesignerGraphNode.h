// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraphUtilities.h"
#include "SGraphNode.h"
#include "Styling/SlateBrush.h"

class UTerrainDesignerNodeBase;

// Graph node widget: the default node plus a thumbnail of its last result.
class STerrainDesignerGraphNode : public SGraphNode
{
public:
    SLATE_BEGIN_ARGS(STerrainDesignerGraphNode) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs, UTerrainDesignerNodeBase* InNode);

protected:
    virtual void CreateBelowPinControls(TSharedPtr<SVerticalBox> MainBox) override;

private:
    const FSlateBrush* GetThumbnailBrush() const;
    EVisibility GetThumbnailVisibility() const;

    mutable FSlateBrush ThumbnailBrush;
};

// Creates widgets for Terrain Designer nodes (thumbnails, reroute knots).
struct FTerrainDesignerGraphNodeFactory : public FGraphPanelNodeFactory
{
    virtual TSharedPtr<SGraphNode> CreateNode(UEdGraphNode* Node) const override;
};
