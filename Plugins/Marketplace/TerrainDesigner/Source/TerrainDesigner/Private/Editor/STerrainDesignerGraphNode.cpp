// Copyright 2026 Anjo. All Rights Reserved.

#include "Editor/STerrainDesignerGraphNode.h"

#include "Nodes/TerrainDesignerNodeBase.h"
#include "Nodes/TerrainDesignerRerouteNode.h"
#include "TerrainDesignerGraphAsset.h"

#include "Engine/Texture2D.h"
#include "SGraphNodeKnot.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

namespace
{
    constexpr float ThumbnailSize = 96.0f;
}

void STerrainDesignerGraphNode::Construct(const FArguments& InArgs, UTerrainDesignerNodeBase* InNode)
{
    GraphNode = InNode;
    ThumbnailBrush.DrawAs = ESlateBrushDrawType::Image;
    ThumbnailBrush.ImageSize = FVector2D(ThumbnailSize);
    SetCursor(EMouseCursor::CardinalCross);
    UpdateGraphNode();
}

void STerrainDesignerGraphNode::CreateBelowPinControls(TSharedPtr<SVerticalBox> MainBox)
{
    MainBox->AddSlot()
    .AutoHeight()
    .HAlign(HAlign_Center)
    .Padding(4.0f, 2.0f, 4.0f, 6.0f)
    [
        SNew(SBox)
        .WidthOverride(ThumbnailSize)
        .HeightOverride(ThumbnailSize)
        .Visibility(this, &STerrainDesignerGraphNode::GetThumbnailVisibility)
        [
            SNew(SImage)
            .Image(this, &STerrainDesignerGraphNode::GetThumbnailBrush)
        ]
    ];
}

const FSlateBrush* STerrainDesignerGraphNode::GetThumbnailBrush() const
{
    const UTerrainDesignerNodeBase* Node = Cast<UTerrainDesignerNodeBase>(GraphNode);
    UTexture2D* Texture = Node ? Node->ThumbnailTexture.Get() : nullptr;
    if (ThumbnailBrush.GetResourceObject() != Texture)
    {
        ThumbnailBrush.SetResourceObject(Texture);
    }
    return &ThumbnailBrush;
}

EVisibility STerrainDesignerGraphNode::GetThumbnailVisibility() const
{
    const UTerrainDesignerNodeBase* Node = Cast<UTerrainDesignerNodeBase>(GraphNode);
    const UTerrainDesignerGraphAsset* Asset = Node ? Node->GetTypedOuter<UTerrainDesignerGraphAsset>() : nullptr;
    const bool bShow = Node && Node->ThumbnailTexture && (!Asset || Asset->bShowNodeThumbnails);
    return bShow ? EVisibility::Visible : EVisibility::Collapsed;
}

TSharedPtr<SGraphNode> FTerrainDesignerGraphNodeFactory::CreateNode(UEdGraphNode* Node) const
{
    if (UTerrainDesignerRerouteNode* Reroute = Cast<UTerrainDesignerRerouteNode>(Node))
    {
        return SNew(SGraphNodeKnot, Reroute);
    }
    if (UTerrainDesignerNodeBase* TerrainNode = Cast<UTerrainDesignerNodeBase>(Node))
    {
        return SNew(STerrainDesignerGraphNode, TerrainNode);
    }
    return nullptr;
}
