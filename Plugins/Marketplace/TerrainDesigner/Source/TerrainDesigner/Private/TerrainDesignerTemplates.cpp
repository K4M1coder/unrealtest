// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerTemplates.h"

#include "TerrainDesignerGraphEvaluator.h"
#include "Nodes/TerrainDesignerCombineNode.h"
#include "Nodes/TerrainDesignerDataNodes.h"
#include "Nodes/TerrainDesignerLandformNodes.h"
#include "Nodes/TerrainDesignerOutputNode.h"
#include "Nodes/TerrainDesignerPaintLayerNode.h"
#include "Nodes/TerrainDesignerMaskExportNode.h"
#include "Nodes/TerrainDesignerPlacementNode.h"
#include "Nodes/TerrainDesignerSimulationNodes.h"
#include "Nodes/TerrainDesignerStreamErosionNode.h"
#include "Nodes/TerrainDesignerWaterNodes.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "EdGraphNode_Comment.h"

namespace
{
    template <typename NodeType>
    NodeType* AddNode(UEdGraph& Graph, int32 X, int32 Y, TFunctionRef<void(NodeType&)> Setup)
    {
        FGraphNodeCreator<NodeType> Creator(Graph);
        NodeType* Node = Creator.CreateNode();
        Node->NodePosX = X;
        Node->NodePosY = Y;
        Setup(*Node);
        Creator.Finalize();
        return Node;
    }

    template <typename NodeType>
    NodeType* AddNode(UEdGraph& Graph, int32 X, int32 Y)
    {
        return AddNode<NodeType>(Graph, X, Y, [](NodeType&) {});
    }

    void Link(UEdGraph& Graph, UEdGraphNode* From, FName OutPin, UEdGraphNode* To, FName InPin)
    {
        UEdGraphPin* Out = From ? From->FindPin(OutPin, EGPD_Output) : nullptr;
        UEdGraphPin* In = To ? To->FindPin(InPin, EGPD_Input) : nullptr;
        if (Out && In)
        {
            Graph.GetSchema()->TryCreateConnection(Out, In);
        }
    }

    void AddComment(UEdGraph& Graph, const FString& Text, int32 X, int32 Y, int32 Width, int32 Height, FLinearColor Color)
    {
        FGraphNodeCreator<UEdGraphNode_Comment> Creator(Graph);
        UEdGraphNode_Comment* Comment = Creator.CreateNode();
        Comment->NodeComment = Text;
        Comment->NodePosX = X;
        Comment->NodePosY = Y;
        Comment->NodeWidth = Width;
        Comment->NodeHeight = Height;
        Comment->CommentColor = Color;
        Creator.Finalize();
    }
}

void TerrainDesignerTemplates::BuildStarterGraph(UEdGraph& Graph)
{
    using UNode = UTerrainDesignerNodeBase;
    const FName Out = UNode::OutputPinName;
    const FName In = UNode::InputPinName;
    const FName Mask = UNode::MaskPinName;

    UTerrainDesignerOutputNode* Output = FTerrainDesignerGraphEvaluator::FindOutputNode(&Graph);
    if (!Output)
    {
        Graph.GetSchema()->CreateDefaultNodesForGraph(Graph);
        Output = FTerrainDesignerGraphEvaluator::FindOutputNode(&Graph);
    }

    // 1. Shape
    auto* Landmass = AddNode<UTerrainDesignerLandmassNode>(Graph, -1600, -300);
    auto* Range = AddNode<UTerrainDesignerMountainRangeNode>(Graph, -1600, 0);
    auto* Hills = AddNode<UTerrainDesignerHillsNode>(Graph, -1600, 300);
    auto* Peaks = AddNode<UTerrainDesignerCombineNode>(Graph, -1250, -150, [](UTerrainDesignerCombineNode& N)
    {
        N.Mode = ETerrainCombineMode::Max;
        N.Ratio = 1.0f;
    });
    auto* Rolling = AddNode<UTerrainDesignerCombineNode>(Graph, -950, 0, [](UTerrainDesignerCombineNode& N)
    {
        N.Mode = ETerrainCombineMode::Add;
        N.Ratio = 0.5f;
    });
    Link(Graph, Landmass, Out, Peaks, In);
    Link(Graph, Range, Out, Peaks, UTerrainDesignerCombineNode::Input2PinName);
    Link(Graph, Peaks, Out, Rolling, In);
    Link(Graph, Hills, Out, Rolling, UTerrainDesignerCombineNode::Input2PinName);

    // 2. Erosion and water
    auto* Erosion = AddNode<UTerrainDesignerStreamErosionNode>(Graph, -600, 0);
    auto* Rivers = AddNode<UTerrainDesignerRiversNode>(Graph, -300, 0, [](UTerrainDesignerRiversNode& N)
    {
        N.WidthMeters = 15.0f;
        N.DepthMeters = 4.0f;
        N.RiverValley = 0.4f;
    });
    auto* Lakes = AddNode<UTerrainDesignerLakesNode>(Graph, 0, 0);
    Link(Graph, Rolling, Out, Erosion, In);
    Link(Graph, Erosion, Out, Rivers, In);
    Link(Graph, Rivers, Out, Lakes, In);
    if (Output)
    {
        Output->NodePosX = 350;
        Output->NodePosY = 0;
        Link(Graph, Lakes, Out, Output, UTerrainDesignerOutputNode::HeightPinName);
    }

    // 3. Paint layers (written by Create / Update Landscape)
    auto PaintLayer = [&](const TCHAR* Name, int32 Order, int32 Y)
    {
        return AddNode<UTerrainDesignerPaintLayerNode>(Graph, 750, Y, [Name, Order](UTerrainDesignerPaintLayerNode& N)
        {
            N.LayerName = Name;
            N.Order = Order;
        });
    };
    PaintLayer(TEXT("Grass"), 0, 450);
    auto* Rock = PaintLayer(TEXT("Rock"), 1, 650);
    auto* Sand = PaintLayer(TEXT("Sand"), 2, 850);
    auto* RiverBed = PaintLayer(TEXT("RiverBed"), 3, 1050);
    auto* Snow = PaintLayer(TEXT("Snow"), 4, 1250);

    auto* Slope = AddNode<UTerrainDesignerSlopeSelectorNode>(Graph, 400, 650, [](UTerrainDesignerSlopeSelectorNode& N)
    {
        N.MinAngle = 30.0f;
        N.MaxAngle = 90.0f;
        N.Falloff = 5.0f;
    });
    auto* High = AddNode<UTerrainDesignerHeightSelectorNode>(Graph, 400, 1250, [](UTerrainDesignerHeightSelectorNode& N)
    {
        N.Min = 0.75f;
        N.Max = 1.0f;
        N.Falloff = 0.05f;
    });
    Link(Graph, Lakes, Out, Slope, In);
    Link(Graph, Lakes, Out, High, In);
    Link(Graph, Slope, Out, Rock, Mask);
    Link(Graph, Lakes, UTerrainDesignerLakesNode::ShorePinName, Sand, Mask);
    Link(Graph, Rivers, UTerrainDesignerRiversNode::RiversPinName, RiverBed, Mask);
    Link(Graph, High, Out, Snow, Mask);

    AddComment(Graph, TEXT("1. Shape: landmass + mountain range + hills"), -1680, -380, 960, 1000, FLinearColor(0.35f, 0.3f, 0.2f));
    AddComment(Graph, TEXT("2. Erosion and water"), -680, -80, 1300, 440, FLinearColor(0.2f, 0.3f, 0.45f));
    AddComment(Graph, TEXT("3. Paint layers (Create / Update Landscape)"), 330, 380, 720, 1200, FLinearColor(0.25f, 0.4f, 0.25f));
}

void TerrainDesignerTemplates::BuildGameMapGraph(UEdGraph& Graph)
{
    using UNode = UTerrainDesignerNodeBase;
    const FName Out = UNode::OutputPinName;
    const FName In = UNode::InputPinName;
    const FName Mask = UNode::MaskPinName;

    UTerrainDesignerOutputNode* Output = FTerrainDesignerGraphEvaluator::FindOutputNode(&Graph);
    if (!Output)
    {
        Graph.GetSchema()->CreateDefaultNodesForGraph(Graph);
        Output = FTerrainDesignerGraphEvaluator::FindOutputNode(&Graph);
    }

    // 1. Shape: broad landmass, one rounded range, rolling hills.
    auto* Landmass = AddNode<UTerrainDesignerLandmassNode>(Graph, -2200, -300);
    auto* Range = AddNode<UTerrainDesignerMountainRangeNode>(Graph, -2200, 0, [](UTerrainDesignerMountainRangeNode& N)
    {
        N.Smoothness = 0.8f;
    });
    auto* Hills = AddNode<UTerrainDesignerHillsNode>(Graph, -2200, 300);
    auto* Peaks = AddNode<UTerrainDesignerCombineNode>(Graph, -1850, -150, [](UTerrainDesignerCombineNode& N)
    {
        N.Mode = ETerrainCombineMode::Max;
        N.Ratio = 1.0f;
    });
    auto* Rolling = AddNode<UTerrainDesignerCombineNode>(Graph, -1550, 0, [](UTerrainDesignerCombineNode& N)
    {
        N.Mode = ETerrainCombineMode::Add;
        N.Ratio = 0.5f;
    });
    Link(Graph, Landmass, Out, Peaks, In);
    Link(Graph, Range, Out, Peaks, UTerrainDesignerCombineNode::Input2PinName);
    Link(Graph, Peaks, Out, Rolling, In);
    Link(Graph, Hills, Out, Rolling, UTerrainDesignerCombineNode::Input2PinName);

    // 2. Multi-pass erosion: valleys (stream power) -> talus (walkable slopes) -> gullies (droplets).
    auto* Stream = AddNode<UTerrainDesignerStreamErosionNode>(Graph, -1250, 0, [](UTerrainDesignerStreamErosionNode& N)
    {
        N.Quality = ETerrainSimQuality::Normal;
    });
    auto* Thermal = AddNode<UTerrainDesignerThermalNode>(Graph, -950, 0, [](UTerrainDesignerThermalNode& N)
    {
        N.TalusAngle = 38.0f;
        N.Strength = 0.4f;
    });
    auto* Erosion = AddNode<UTerrainDesignerErosionNode>(Graph, -650, 0, [](UTerrainDesignerErosionNode& N)
    {
        N.FeatureScale = 30.0f;
        N.Duration = 0.15f;
    });
    Link(Graph, Rolling, Out, Stream, In);
    Link(Graph, Stream, Out, Thermal, In);
    Link(Graph, Thermal, Out, Erosion, In);

    // 3. Water.
    auto* Rivers = AddNode<UTerrainDesignerRiversNode>(Graph, -300, 0, [](UTerrainDesignerRiversNode& N)
    {
        N.WidthMeters = 20.0f;
        N.DepthMeters = 4.0f;
        N.RiverValley = 0.4f;
    });
    auto* Lakes = AddNode<UTerrainDesignerLakesNode>(Graph, 0, 0, [](UTerrainDesignerLakesNode& N)
    {
        N.MinAreaM2 = 20000.0f;
    });
    Link(Graph, Erosion, Out, Rivers, In);
    Link(Graph, Rivers, Out, Lakes, In);
    if (Output)
    {
        Output->NodePosX = 350;
        Output->NodePosY = 0;
        Link(Graph, Lakes, Out, Output, UTerrainDesignerOutputNode::HeightPinName);
    }

    // 4. Masks (Slope, Height; Flow / Deposits come from the Erosion node) and paint layers.
    auto PaintLayer = [&](const TCHAR* Name, int32 Order, int32 Y)
    {
        return AddNode<UTerrainDesignerPaintLayerNode>(Graph, 750, Y, [Name, Order](UTerrainDesignerPaintLayerNode& N)
        {
            N.LayerName = Name;
            N.Order = Order;
        });
    };
    PaintLayer(TEXT("Grass"), 0, 450);
    auto* Rock = PaintLayer(TEXT("Rock"), 1, 650);
    auto* Sand = PaintLayer(TEXT("Sand"), 2, 850);
    auto* Snow = PaintLayer(TEXT("Snow"), 3, 1050);
    auto* RiverBed = PaintLayer(TEXT("RiverBed"), 4, 1250);

    auto* Slope = AddNode<UTerrainDesignerSlopeSelectorNode>(Graph, 400, 650, [](UTerrainDesignerSlopeSelectorNode& N)
    {
        N.MinAngle = 35.0f;
        N.MaxAngle = 90.0f;
        N.Falloff = 5.0f;
    });
    auto* High = AddNode<UTerrainDesignerHeightSelectorNode>(Graph, 400, 1050, [](UTerrainDesignerHeightSelectorNode& N)
    {
        N.Min = 0.7f;
        N.Max = 1.0f;
        N.Falloff = 0.05f;
    });
    Link(Graph, Lakes, Out, Slope, In);
    Link(Graph, Lakes, Out, High, In);
    Link(Graph, Slope, Out, Rock, Mask);
    Link(Graph, Lakes, UTerrainDesignerLakesNode::ShorePinName, Sand, Mask);
    Link(Graph, High, Out, Snow, Mask);
    Link(Graph, Rivers, UTerrainDesignerRiversNode::RiversPinName, RiverBed, Mask);

    // 5. PCG: placement masks -> density layers (not weight-blended, read by
    //    PCG_TerrainScatter) and mask textures (Export > Mask Textures).
    auto* AllWater = AddNode<UTerrainDesignerCombineNode>(Graph, 400, 1500, [](UTerrainDesignerCombineNode& N)
    {
        N.Mode = ETerrainCombineMode::Max;
        N.Ratio = 1.0f;
    });
    Link(Graph, Lakes, UTerrainDesignerLakesNode::WaterPinName, AllWater, In);
    Link(Graph, Rivers, UTerrainDesignerRiversNode::RiversPinName, AllWater, UTerrainDesignerCombineNode::Input2PinName);

    auto* Placement = AddNode<UTerrainDesignerPlacementNode>(Graph, 750, 1500);
    Link(Graph, Lakes, Out, Placement, In);
    Link(Graph, Erosion, UTerrainDesignerErosionNode::FlowPinName, Placement, UTerrainDesignerPlacementNode::FlowPinName);
    Link(Graph, Erosion, UTerrainDesignerErosionNode::WearPinName, Placement, UTerrainDesignerPlacementNode::WearPinName);
    Link(Graph, Erosion, UTerrainDesignerErosionNode::DepositsPinName, Placement, UTerrainDesignerPlacementNode::DepositsPinName);
    Link(Graph, AllWater, Out, Placement, UTerrainDesignerPlacementNode::WaterPinName);

    int32 DensityY = 1500;
    for (const TPair<FName, const TCHAR*>& Density : TArray<TPair<FName, const TCHAR*>>{
        { UTerrainDesignerPlacementNode::TreePinName, TEXT("TreeDensity") },
        { UTerrainDesignerPlacementNode::RockPinName, TEXT("RockOutcrop") },
        { UTerrainDesignerPlacementNode::OrePinName, TEXT("OreSpots") } })
    {
        const TCHAR* Name = Density.Value;
        auto* Layer = AddNode<UTerrainDesignerPaintLayerNode>(Graph, 1150, DensityY, [Name, DensityY](UTerrainDesignerPaintLayerNode& N)
        {
            N.LayerName = Name;
            N.Order = 10 + (DensityY - 1500) / 200;
            N.bWeightBlended = false;
        });
        Link(Graph, Placement, Density.Key, Layer, Mask);
        DensityY += 200;
    }

    int32 ExportY = 1500;
    auto MaskExport = [&](UEdGraphNode* From, FName Pin, const TCHAR* Name)
    {
        auto* Export = AddNode<UTerrainDesignerMaskExportNode>(Graph, 1550, ExportY, [Name](UTerrainDesignerMaskExportNode& N)
        {
            N.ExportName = Name;
        });
        Link(Graph, From, Pin, Export, Mask);
        ExportY += 160;
    };
    MaskExport(Placement, UTerrainDesignerPlacementNode::TreePinName, TEXT("TreeDensity"));
    MaskExport(Placement, UTerrainDesignerPlacementNode::RockPinName, TEXT("RockOutcrop"));
    MaskExport(Placement, UTerrainDesignerPlacementNode::OrePinName, TEXT("OreSpots"));
    MaskExport(Placement, UTerrainDesignerPlacementNode::GrassPinName, TEXT("GrassDensity"));
    MaskExport(Placement, UTerrainDesignerPlacementNode::NoSpawnPinName, TEXT("NoSpawn"));
    MaskExport(Erosion, UTerrainDesignerErosionNode::FlowPinName, TEXT("Flow"));
    MaskExport(Erosion, UTerrainDesignerErosionNode::DepositsPinName, TEXT("Deposits"));

    AddComment(Graph, TEXT("5. PCG: placement masks -> density layers (Weight Blended off) + mask textures"), 330, 1420, 1500, 1200, FLinearColor(0.2f, 0.4f, 0.35f));
    AddComment(Graph, TEXT("1. Shape: landmass + rounded mountain range + hills"), -2280, -380, 960, 1000, FLinearColor(0.35f, 0.3f, 0.2f));
    AddComment(Graph, TEXT("2. Erosion: valleys -> talus 38 deg -> gullies (Flow / Wear / Deposits masks)"), -1330, -80, 960, 440, FLinearColor(0.45f, 0.25f, 0.2f));
    AddComment(Graph, TEXT("3. Water"), -380, -80, 1000, 440, FLinearColor(0.2f, 0.3f, 0.45f));
    AddComment(Graph, TEXT("4. Masks and paint layers (Create / Update Landscape)"), 330, 380, 720, 1000, FLinearColor(0.25f, 0.4f, 0.25f));
}
