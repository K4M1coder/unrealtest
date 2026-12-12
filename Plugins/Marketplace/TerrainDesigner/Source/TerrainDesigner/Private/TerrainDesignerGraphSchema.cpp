// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerGraphSchema.h"

#include "TerrainDesignerGraphEvaluator.h"
#include "TerrainDesignerTypes.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "Nodes/TerrainDesignerOutputNode.h"
#include "Nodes/TerrainDesignerRerouteNode.h"

#include "EdGraphNode_Comment.h"
#include "GraphEditor.h"
#include "ScopedTransaction.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "UObject/UObjectIterator.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerGraphSchema"

namespace
{
    // Adds a comment box, wrapping the selected nodes when there are any.
    struct FTerrainSchemaAction_NewComment : public FEdGraphSchemaAction
    {
        using FEdGraphSchemaAction::FEdGraphSchemaAction;

        virtual UEdGraphNode* PerformAction(UEdGraph* ParentGraph, UEdGraphPin* FromPin, const FVector2f& Location, bool bSelectNewNode) override
        {
            UEdGraphNode_Comment* Template = NewObject<UEdGraphNode_Comment>();
            FVector2f SpawnLocation = Location;
            FSlateRect Bounds;
            const TSharedPtr<SGraphEditor> Editor = SGraphEditor::FindGraphEditorForGraph(ParentGraph);
            if (Editor.IsValid() && Editor->GetBoundsForSelectedNodes(Bounds, 50.0f))
            {
                Template->SetBounds(Bounds);
                SpawnLocation = FVector2f(Bounds.GetTopLeft());
            }
            return FEdGraphSchemaAction_NewNode::SpawnNodeFromTemplate<UEdGraphNode_Comment>(
                ParentGraph, Template, SpawnLocation, bSelectNewNode);
        }
    };
}

// ==========================================
// RIGHT CLICK - NODE CREATION MENU
// ==========================================

void UTerrainDesignerGraphSchema::GetGraphContextActions(
    FGraphContextMenuBuilder& ContextMenuBuilder
) const
{
    UObject* TemplateOuter = ContextMenuBuilder.OwnerOfTemporaries;
    if (!TemplateOuter)
    {
        TemplateOuter = GetTransientPackage();
    }

    const bool bGraphHasOutput =
        FTerrainDesignerGraphEvaluator::FindOutputNode(ContextMenuBuilder.CurrentGraph) != nullptr;

    // Every concrete node class shows up automatically.
    for (TObjectIterator<UClass> It; It; ++It)
    {
        UClass* NodeClass = *It;
        if (!NodeClass->IsChildOf(UTerrainDesignerNodeBase::StaticClass()) ||
            NodeClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists) ||
            NodeClass->GetName().StartsWith(TEXT("SKEL_")) ||
            NodeClass->GetName().StartsWith(TEXT("REINST_")))
        {
            continue;
        }

        if (bGraphHasOutput && NodeClass->IsChildOf(UTerrainDesignerOutputNode::StaticClass()))
        {
            continue; // Only one output per graph.
        }

        const UTerrainDesignerNodeBase* CDO = NodeClass->GetDefaultObject<UTerrainDesignerNodeBase>();
        const FText Title = NodeClass->GetDisplayNameText();

        TSharedPtr<FEdGraphSchemaAction_NewNode> Action = MakeShared<FEdGraphSchemaAction_NewNode>(
            CDO->GetMenuCategory(),
            Title,
            FText::Format(LOCTEXT("NewNodeTooltip", "Add a {0} node"), Title),
            0
        );
        Action->NodeTemplate = NewObject<UTerrainDesignerNodeBase>(TemplateOuter, NodeClass);
        ContextMenuBuilder.AddAction(Action);
    }

    if (!ContextMenuBuilder.FromPin)
    {
        ContextMenuBuilder.AddAction(GetCreateCommentAction());
    }
}

// ==========================================
// NODE CONNECTION RULES
// ==========================================

const FPinConnectionResponse UTerrainDesignerGraphSchema::CanCreateConnection(
    const UEdGraphPin* A,
    const UEdGraphPin* B
) const
{
    if (!A || !B)
    {
        return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Invalid pins"));
    }

    if (A->GetOwningNode() == B->GetOwningNode())
    {
        return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Cannot connect node to itself"));
    }

    if (A->Direction == B->Direction)
    {
        return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Connect an output to an input"));
    }

    if (A->PinType.PinCategory != B->PinType.PinCategory)
    {
        return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Incompatible terrain data types"));
    }

    const UEdGraphPin* InputPin = A->Direction == EGPD_Input ? A : B;
    const UEdGraphPin* OutputPin = A->Direction == EGPD_Input ? B : A;

    // Linking Output -> Input creates a cycle if the input's node already feeds the output's node.
    if (FTerrainDesignerGraphEvaluator::IsReachableDownstream(
        InputPin->GetOwningNode(), OutputPin->GetOwningNode()))
    {
        return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("This connection would create a cycle"));
    }

    // Each input supports one connection.
    if (InputPin->LinkedTo.Num() > 0)
    {
        return FPinConnectionResponse(
            A->Direction == EGPD_Input ? CONNECT_RESPONSE_BREAK_OTHERS_A : CONNECT_RESPONSE_BREAK_OTHERS_B,
            TEXT("Replace existing input connection")
        );
    }

    return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
}

static void NotifyOwningGraph(const UEdGraphPin* Pin)
{
    const UEdGraphNode* Node = Pin ? Pin->GetOwningNodeUnchecked() : nullptr;
    if (UEdGraph* Graph = Node ? Node->GetGraph() : nullptr)
    {
        Graph->NotifyGraphChanged();
    }
}

bool UTerrainDesignerGraphSchema::TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const
{
    const bool bModified = Super::TryCreateConnection(A, B);
    if (bModified)
    {
        NotifyOwningGraph(A);
    }
    return bModified;
}

void UTerrainDesignerGraphSchema::BreakPinLinks(UEdGraphPin& TargetPin, bool bSendsNodeNotification) const
{
    Super::BreakPinLinks(TargetPin, bSendsNodeNotification);
    NotifyOwningGraph(&TargetPin);
}

void UTerrainDesignerGraphSchema::BreakSinglePinLink(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin) const
{
    Super::BreakSinglePinLink(SourcePin, TargetPin);
    NotifyOwningGraph(SourcePin);
}

// ==========================================
// DEFAULT NODES / VISUALS
// ==========================================

void UTerrainDesignerGraphSchema::CreateDefaultNodesForGraph(UEdGraph& Graph) const
{
    if (FTerrainDesignerGraphEvaluator::FindOutputNode(&Graph))
    {
        return;
    }

    FGraphNodeCreator<UTerrainDesignerOutputNode> NodeCreator(Graph);
    UTerrainDesignerOutputNode* OutputNode = NodeCreator.CreateNode();
    OutputNode->NodePosX = 400;
    OutputNode->NodePosY = 0;
    NodeCreator.Finalize();
}

FLinearColor UTerrainDesignerGraphSchema::GetPinTypeColor(const FEdGraphPinType& PinType) const
{
    if (PinType.PinCategory == TerrainDesignerPinCategories::Height)
    {
        return PinType.PinSubCategory == TerrainDesignerPinCategories::MaskSubCategory
            ? FLinearColor(0.75f, 0.75f, 0.8f)   // mask: light gray
            : FLinearColor(0.85f, 0.65f, 0.3f);  // height: amber
    }
    return Super::GetPinTypeColor(PinType);
}


TSharedPtr<FEdGraphSchemaAction> UTerrainDesignerGraphSchema::GetCreateCommentAction() const
{
    return MakeShared<FTerrainSchemaAction_NewComment>(
        LOCTEXT("UtilityCategory", "Utility"),
        LOCTEXT("AddComment", "Add Comment"),
        LOCTEXT("AddCommentTooltip", "Add a comment box (around the selected nodes). Shortcut: C"),
        1);
}

void UTerrainDesignerGraphSchema::OnPinConnectionDoubleCicked(UEdGraphPin* PinA, UEdGraphPin* PinB, const FVector2f& GraphPosition) const
{
    if (!PinA || !PinB)
    {
        return;
    }
    UEdGraphPin* OutPin = PinA->Direction == EGPD_Output ? PinA : PinB;
    UEdGraphPin* InPin = PinA->Direction == EGPD_Output ? PinB : PinA;
    UEdGraph* Graph = OutPin->GetOwningNode()->GetGraph();

    const FScopedTransaction Transaction(LOCTEXT("InsertReroute", "Insert Reroute"));
    Graph->Modify();
    OutPin->GetOwningNode()->Modify();
    InPin->GetOwningNode()->Modify();

    FGraphNodeCreator<UTerrainDesignerRerouteNode> Creator(*Graph);
    UTerrainDesignerRerouteNode* Reroute = Creator.CreateNode();
    Reroute->NodePosX = FMath::RoundToInt32(GraphPosition.X) - 8;
    Reroute->NodePosY = FMath::RoundToInt32(GraphPosition.Y) - 8;
    Creator.Finalize();

    OutPin->BreakLinkTo(InPin);
    OutPin->MakeLinkTo(Reroute->GetInPin());
    Reroute->GetOutPin()->MakeLinkTo(InPin);
    Graph->NotifyGraphChanged();
}

#undef LOCTEXT_NAMESPACE
