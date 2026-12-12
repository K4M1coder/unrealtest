// Copyright 2026 Anjo. All Rights Reserved.

#include "Editor/TerrainDesignerAssetEditorToolkit.h"

#include "STerrainDesigner2DView.h"
#include "STerrainDesignerPreviewViewport.h"
#include "TerrainDesignerGraphAsset.h"
#include "TerrainDesignerGraphEvaluator.h"
#include "TerrainDesignerResultCache.h"
#include "Landscape/TerrainDesignerLandscapeWriter.h"
#include "Landscape.h"
#include "LandscapeLayerInfoObject.h"
#include "Nodes/TerrainDesignerPaintLayerNode.h"
#include "Nodes/TerrainDesignerMaskExportNode.h"
#include "Nodes/TerrainDesignerRerouteNode.h"
#include "Nodes/TerrainDesignerWaterNodes.h"
#include "Nodes/TerrainDesignerOutputNode.h"
#include "TerrainDesignerPlayability.h"
#include "PCG/TerrainDesignerPCG.h"
#include "Export/TerrainDesignerExport.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"

namespace
{
    // One Paint Layer node compiled for a landscape write.
    struct FPaintLayerJob
    {
        FTerrainCompiledGraph Compiled;
        TerrainDesignerLandscapeWriter::FPaintLayer Layer;
    };

    // One Rivers / Lakes / Sea node compiled for the UE Water export.
    enum class EWaterJobKind : uint8 { River, Lake, Sea };
    struct FWaterJob
    {
        EWaterJobKind Kind = EWaterJobKind::River;
        float SeaLevelMeters = 0.0f;
        FTerrainCompiledGraph Input;  // terrain entering the node (sea: its water mask)
        FTerrainCompiledGraph Second; // rivers: headwaters (optional); lakes: the node's water mask
        bool bHasSecond = false;
        TerrainHydrology::FRiverParams Params;
        float MinAreaM2 = 0.0f;       // lakes: the node's Min Area
    };

    // Source node / output of an input pin, following reroutes.
    bool FindPinSource(const UTerrainDesignerNodeBase* Node, FName PinName,
        const UTerrainDesignerNodeBase*& OutNode, int32& OutOutput)
    {
        const UEdGraphPin* Pin = Node ? Node->FindInputPin(PinName) : nullptr;
        const UEdGraphPin* Source = (Pin && !Pin->LinkedTo.IsEmpty()) ? Pin->LinkedTo[0] : nullptr;
        for (int32 Hops = 0; Source && Hops < 256; ++Hops)
        {
            const UTerrainDesignerRerouteNode* Reroute = Cast<UTerrainDesignerRerouteNode>(Source->GetOwningNode());
            if (!Reroute)
            {
                break;
            }
            const UEdGraphPin* In = Reroute->GetInPin();
            Source = (In && !In->LinkedTo.IsEmpty()) ? In->LinkedTo[0] : nullptr;
        }
        OutNode = Source ? Cast<UTerrainDesignerNodeBase>(Source->GetOwningNode()) : nullptr;
        if (!OutNode)
        {
            return false;
        }
        const TArray<FTerrainPinDesc> Outputs = OutNode->GetOutputPins();
        OutOutput = FMath::Max(0, Outputs.IndexOfByPredicate([Source](const FTerrainPinDesc& D) { return D.Name == Source->PinName; }));
        return true;
    }
}

// Extra results of a full build (paint layers, export data), handed to the game thread.
struct FTerrainBuildExtras
{
    TArray<TerrainDesignerLandscapeWriter::FPaintLayer> PaintLayers;
    TerrainDesignerExport::FWaterShapes Water;
    FTerrainHeightfield SculptBase; // output before the sculpt layer (when it was applied)
};
#include "TerrainDesignerSculpt.h"
#include "TerrainDesignerSettings.h"
#include "Nodes/TerrainDesignerNodeBase.h"

#include "Async/Async.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraphUtilities.h"
#include "Editor.h"
#include "Framework/Commands/GenericCommands.h"
#include "GraphEditorActions.h"
#include "Engine/Texture2D.h"
#include "TerrainDesignerColorize.h"
#include "TerrainDesignerGraphSchema.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "IDetailsView.h"
#include "Misc/ScopeLock.h"
#include "PropertyEditorModule.h"
#include "ScopedTransaction.h"
#include "Styling/AppStyle.h"
#include "Tasks/Task.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerAssetEditor"

namespace TerrainDesignerEditorTabs
{
    static const FName AppId(TEXT("TerrainDesignerEditorApp"));
    static const FName Graph(TEXT("TerrainDesigner_Graph"));
    static const FName Details(TEXT("TerrainDesigner_Details"));
    static const FName Preview(TEXT("TerrainDesigner_Preview"));
    static const FName View2D(TEXT("TerrainDesigner_2DView"));
}

// ==========================================
// LIFETIME
// ==========================================

FTerrainDesignerAssetEditorToolkit::~FTerrainDesignerAssetEditorToolkit()
{
    PreviewSlot.Cancel();
    FullBuildSlot.Cancel();

    if (PreviewTickerHandle.IsValid())
    {
        FTSTicker::RemoveTicker(PreviewTickerHandle);
    }

    if (UTerrainDesignerNodeBase* Locked = LockedNode.Get())
    {
        Locked->bViewLocked = false;
    }

    if (UEdGraph* Graph = GetGraph())
    {
        Graph->RemoveOnGraphChangedHandler(GraphChangedHandle);
    }

    FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(LevelObjectChangedHandle);
    if (GEngine)
    {
        GEngine->OnActorMoved().Remove(ActorMovedHandle);
    }

    if (GEditor)
    {
        GEditor->UnregisterForUndo(this);
    }
    if (PreviewViewport.IsValid())
    {
        PreviewViewport->SetSculptHooks(FTerrainSculptHooks()); // the hooks point at this toolkit
    }
    SculptTransaction.Reset();
}

void FTerrainDesignerAssetEditorToolkit::OnLevelObjectChanged(UObject* Object)
{
    // Splines / actors read by level input nodes: refresh the preview.
    UEdGraph* Graph = GetGraph();
    if (!Object || !Graph || Object->IsIn(Asset))
    {
        return;
    }
    for (const UEdGraphNode* Node : Graph->Nodes)
    {
        const UTerrainDesignerNodeBase* TerrainNode = Cast<UTerrainDesignerNodeBase>(Node);
        if (TerrainNode && TerrainNode->DependsOnLevelObject(Object))
        {
            RequestPreviewRefresh();
            return;
        }
    }
}

void FTerrainDesignerAssetEditorToolkit::InitTerrainEditor(
    EToolkitMode::Type Mode,
    const TSharedPtr<IToolkitHost>& InitToolkitHost,
    UTerrainDesignerGraphAsset* InAsset
)
{
    check(InAsset && InAsset->Graph);
    Asset = InAsset;
    Asset->SetFlags(RF_Transactional);
    Asset->Graph->SetFlags(RF_Transactional);

    LevelObjectChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddLambda(
        [this](UObject* Object, FPropertyChangedEvent&) { OnLevelObjectChanged(Object); });
    if (GEngine)
    {
        ActorMovedHandle = GEngine->OnActorMoved().AddLambda([this](AActor* Actor) { OnLevelObjectChanged(Actor); });
    }
    Asset->Graph->bEditable = true;

    ResultCache = MakeShared<FTerrainDesignerResultCache>();

    // Migrate nodes saved with an older pin layout or relative (pre-meter) sizes.
    bool bMigratedUnits = false;
    for (UEdGraphNode* Node : Asset->Graph->Nodes)
    {
        UTerrainDesignerNodeBase* TerrainNode = Cast<UTerrainDesignerNodeBase>(Node);
        if (!TerrainNode)
        {
            continue;
        }
        if (TerrainNode->NeedsPinReconstruction())
        {
            TerrainNode->ReconstructNode();
        }
        bMigratedUnits |= TerrainNode->MigrateUnits(Asset->TerrainScaleMeters);
    }
    if (bMigratedUnits)
    {
        Asset->MarkPackageDirty();
    }

    GEditor->RegisterForUndo(this);

    GraphChangedHandle = Asset->Graph->AddOnGraphChangedHandler(
        FOnGraphChanged::FDelegate::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::OnGraphChanged));

    BindGraphCommands();
    GraphEditor = CreateGraphEditorWidget();

    FPropertyEditorModule& PropertyEditorModule =
        FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
    FDetailsViewArgs DetailsArgs;
    DetailsArgs.bUpdatesFromSelection = false;
    DetailsArgs.bLockable = false;
    DetailsArgs.bAllowSearch = true;
    DetailsArgs.bHideSelectionTip = true;
    DetailsArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
    DetailsView = PropertyEditorModule.CreateDetailView(DetailsArgs);
    DetailsView->SetObject(Asset.Get());

    SAssignNew(PreviewViewport, STerrainDesignerPreviewViewport);
    PreviewViewport->SetSculptHooks(MakeSculptHooks());
    SAssignNew(View2D, STerrainDesigner2DView);

    TSharedPtr<FExtender> ToolbarExtender = MakeShared<FExtender>();
    ToolbarExtender->AddToolBarExtension(
        "Asset",
        EExtensionHook::After,
        GetToolkitCommands(),
        FToolBarExtensionDelegate::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::FillToolbar));
    AddToolbarExtender(ToolbarExtender);

    const TSharedRef<FTabManager::FLayout> Layout =
        FTabManager::NewLayout("Standalone_TerrainDesignerEditor_Layout_v2")
        ->AddArea(
            FTabManager::NewPrimaryArea()
            ->SetOrientation(Orient_Horizontal)
            ->Split(
                FTabManager::NewSplitter()
                ->SetOrientation(Orient_Vertical)
                ->SetSizeCoefficient(0.5f)
                ->Split(
                    FTabManager::NewStack()
                    ->SetSizeCoefficient(0.65f)
                    ->SetHideTabWell(true)
                    ->AddTab(TerrainDesignerEditorTabs::Graph, ETabState::OpenedTab))
                ->Split(
                    FTabManager::NewStack()
                    ->SetSizeCoefficient(0.35f)
                    ->AddTab(TerrainDesignerEditorTabs::Details, ETabState::OpenedTab)))
            ->Split(
                FTabManager::NewStack()
                ->SetSizeCoefficient(0.5f)
                ->AddTab(TerrainDesignerEditorTabs::Preview, ETabState::OpenedTab)
                ->AddTab(TerrainDesignerEditorTabs::View2D, ETabState::OpenedTab)
                ->SetForegroundTab(TerrainDesignerEditorTabs::Preview)));

    InitAssetEditor(Mode, InitToolkitHost, TerrainDesignerEditorTabs::AppId, Layout,
        /*bCreateDefaultStandaloneMenu*/ true, /*bCreateDefaultToolbar*/ true, Asset.Get());

    StartBuild(/*bFullBuild*/ false);
}

// ==========================================
// TABS
// ==========================================

void FTerrainDesignerAssetEditorToolkit::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(LOCTEXT("WorkspaceMenu", "Terrain Designer"));
    const TSharedRef<FWorkspaceItem> Category = WorkspaceMenuCategory.ToSharedRef();

    FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

    InTabManager->RegisterTabSpawner(TerrainDesignerEditorTabs::Graph,
            FOnSpawnTab::CreateSP(this, &FTerrainDesignerAssetEditorToolkit::SpawnGraphTab))
        .SetDisplayName(LOCTEXT("GraphTab", "Graph"))
        .SetGroup(Category)
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "GraphEditor.EventGraph_16x"));

    InTabManager->RegisterTabSpawner(TerrainDesignerEditorTabs::Details,
            FOnSpawnTab::CreateSP(this, &FTerrainDesignerAssetEditorToolkit::SpawnDetailsTab))
        .SetDisplayName(LOCTEXT("DetailsTab", "Details"))
        .SetGroup(Category)
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Details"));

    InTabManager->RegisterTabSpawner(TerrainDesignerEditorTabs::Preview,
            FOnSpawnTab::CreateSP(this, &FTerrainDesignerAssetEditorToolkit::SpawnPreviewTab))
        .SetDisplayName(LOCTEXT("PreviewTab", "3D View"))
        .SetGroup(Category)
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Viewports"));

    InTabManager->RegisterTabSpawner(TerrainDesignerEditorTabs::View2D,
            FOnSpawnTab::CreateSP(this, &FTerrainDesignerAssetEditorToolkit::Spawn2DTab))
        .SetDisplayName(LOCTEXT("View2DTab", "2D View"))
        .SetGroup(Category)
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Viewports"));
}

void FTerrainDesignerAssetEditorToolkit::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
    InTabManager->UnregisterTabSpawner(TerrainDesignerEditorTabs::Graph);
    InTabManager->UnregisterTabSpawner(TerrainDesignerEditorTabs::Details);
    InTabManager->UnregisterTabSpawner(TerrainDesignerEditorTabs::Preview);
    InTabManager->UnregisterTabSpawner(TerrainDesignerEditorTabs::View2D);
}

TSharedRef<SDockTab> FTerrainDesignerAssetEditorToolkit::SpawnGraphTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab).Label(LOCTEXT("GraphTabLabel", "Graph"))[GraphEditor.ToSharedRef()];
}

TSharedRef<SDockTab> FTerrainDesignerAssetEditorToolkit::SpawnDetailsTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab).Label(LOCTEXT("DetailsTabLabel", "Details"))[DetailsView.ToSharedRef()];
}

TSharedRef<SWidget> FTerrainDesignerAssetEditorToolkit::MakeStatusBar()
{
    return SNew(STextBlock)
        .Text_Raw(this, &FTerrainDesignerAssetEditorToolkit::GetStatusText)
        .ColorAndOpacity_Lambda([this]()
        {
            return bPreviewHasError && !PreviewSlot.IsRunning()
                ? FSlateColor(FLinearColor(1.0f, 0.35f, 0.3f))
                : FSlateColor::UseSubduedForeground();
        });
}

TSharedRef<SDockTab> FTerrainDesignerAssetEditorToolkit::SpawnPreviewTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab)
        .Label(LOCTEXT("PreviewTabLabel", "3D View"))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().FillHeight(1.0f)[PreviewViewport.ToSharedRef()]
            + SVerticalBox::Slot().AutoHeight().Padding(6.0f, 4.0f)[MakeStatusBar()]
        ];
}

TSharedRef<SDockTab> FTerrainDesignerAssetEditorToolkit::Spawn2DTab(const FSpawnTabArgs& Args)
{
    return SNew(SDockTab)
        .Label(LOCTEXT("View2DTabLabel", "2D View"))
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot().FillHeight(1.0f)[View2D.ToSharedRef()]
            + SVerticalBox::Slot().AutoHeight().Padding(6.0f, 4.0f)[MakeStatusBar()]
        ];
}

FName FTerrainDesignerAssetEditorToolkit::GetToolkitFName() const
{
    return FName("TerrainDesignerEditor");
}

FText FTerrainDesignerAssetEditorToolkit::GetBaseToolkitName() const
{
    return LOCTEXT("ToolkitName", "Terrain Designer");
}

FString FTerrainDesignerAssetEditorToolkit::GetWorldCentricTabPrefix() const
{
    return TEXT("TerrainDesigner ");
}

FLinearColor FTerrainDesignerAssetEditorToolkit::GetWorldCentricTabColorScale() const
{
    return FLinearColor(0.3f, 0.6f, 0.3f, 0.5f);
}

// ==========================================
// GRAPH WIDGET / TOOLBAR
// ==========================================

UEdGraph* FTerrainDesignerAssetEditorToolkit::GetGraph() const
{
    return Asset ? Asset->Graph.Get() : nullptr;
}

TSharedRef<SGraphEditor> FTerrainDesignerAssetEditorToolkit::CreateGraphEditorWidget()
{
    FGraphAppearanceInfo Appearance;
    Appearance.CornerText = LOCTEXT("GraphCornerText", "TERRAIN");

    SGraphEditor::FGraphEditorEvents GraphEvents;
    GraphEvents.OnSelectionChanged = SGraphEditor::FOnSelectionChanged::CreateRaw(
        this, &FTerrainDesignerAssetEditorToolkit::OnSelectionChanged);

    return SNew(SGraphEditor)
        .AdditionalCommands(GraphEditorCommands)
        .Appearance(Appearance)
        .GraphToEdit(GetGraph())
        .GraphEvents(GraphEvents)
        .IsEditable(true)
        .ShowGraphStateOverlay(false);
}

void FTerrainDesignerAssetEditorToolkit::BindGraphCommands()
{
    GraphEditorCommands = MakeShared<FUICommandList>();
    const FGenericCommands& Commands = FGenericCommands::Get();

    GraphEditorCommands->MapAction(Commands.SelectAll,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::SelectAllNodes));
    GraphEditorCommands->MapAction(Commands.Delete,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::DeleteSelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CanDeleteNodes));
    GraphEditorCommands->MapAction(Commands.Copy,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CopySelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CanCopyNodes));
    GraphEditorCommands->MapAction(Commands.Cut,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CutSelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CanCutNodes));
    GraphEditorCommands->MapAction(Commands.Paste,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::PasteNodes),
        FCanExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CanPasteNodes));
    GraphEditorCommands->MapAction(Commands.Duplicate,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::DuplicateNodes),
        FCanExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CanDuplicateNodes));

    FGraphEditorCommands::Register();
    GraphEditorCommands->MapAction(FGraphEditorCommands::Get().CreateComment,
        FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CreateComment));
}

void FTerrainDesignerAssetEditorToolkit::FillToolbar(FToolBarBuilder& ToolbarBuilder)
{
    ToolbarBuilder.BeginSection("TerrainDesigner");

    ToolbarBuilder.AddToolBarButton(
        FUIAction(FExecuteAction::CreateLambda([this]()
        {
            bWriteLandscapeAfterBuild = false;
            PendingExport = ETerrainExportAction::None;
            StartBuild(/*bFullBuild*/ true);
        })),
        NAME_None,
        LOCTEXT("Build", "Build"),
        LOCTEXT("BuildTooltip", "Evaluate the graph output at the Build Resolution."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"));

    ToolbarBuilder.AddToolBarButton(
        FUIAction(FExecuteAction::CreateLambda([this]()
        {
            bWriteLandscapeAfterBuild = true;
            PendingExport = ETerrainExportAction::None;
            StartBuild(/*bFullBuild*/ true);
        })),
        NAME_None,
        TAttribute<FText>::CreateLambda([this]()
        {
            return Asset && Asset->TargetLandscape.Get()
                ? LOCTEXT("UpdateLandscape", "Update Landscape")
                : LOCTEXT("CreateLandscape", "Create Landscape");
        }),
        LOCTEXT("LandscapeTooltip",
            "Build the graph output at the Build Resolution and write it into the current level.\n"
            "Updates the Target Landscape when it exists and has the same size, otherwise creates a new one\n"
            "(scale and Z offset come from the Terrain Definition)."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.Landscape"));

    ToolbarBuilder.AddComboButton(
        FUIAction(),
        FOnGetContent::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::MakeExportMenu),
        LOCTEXT("Export", "Export"),
        LOCTEXT("ExportTooltip", "Heightmap / mask files, mask textures for PCG, UE Water rivers and lakes."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Save"));

    ToolbarBuilder.AddToolBarButton(
        FUIAction(
            FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::ToggleLockView),
            FCanExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::CanToggleLockView),
            FIsActionChecked::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::IsViewLocked)),
        NAME_None,
        LOCTEXT("LockView", "Lock View"),
        LOCTEXT("LockViewTooltip", "Keep showing the selected node in the viewport while selecting others."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Lock"),
        EUserInterfaceActionType::ToggleButton);

    ToolbarBuilder.AddToolBarButton(
        FUIAction(
            FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::ToggleSculptMode),
            FCanExecuteAction(),
            FIsActionChecked::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::IsSculptMode)),
        NAME_None,
        LOCTEXT("Sculpt", "Sculpt"),
        LOCTEXT("SculptTooltip",
            "Hand-edit the terrain in the 3D View like Landscape mode Sculpt:\n"
            "left mouse paints (Shift: lower), [ and ] change the brush size, Alt + mouse moves the camera.\n"
            "Tool, size, strength and falloff are in the Details panel. Edits sit on top of the graph output\n"
            "and go into Create / Update Landscape and exports."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"),
        EUserInterfaceActionType::ToggleButton);

    ToolbarBuilder.AddToolBarButton(
        FUIAction(
            FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::ClearSculpt),
            FCanExecuteAction::CreateLambda([this]() { return Asset && !Asset->Sculpt.IsEmpty(); })),
        NAME_None,
        LOCTEXT("ClearSculpt", "Clear Sculpt"),
        LOCTEXT("ClearSculptTooltip", "Remove every sculpt edit (undoable)."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Delete"));

    ToolbarBuilder.AddComboButton(
        FUIAction(),
        FOnGetContent::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::MakeOutputMenu),
        TAttribute<FText>::CreateLambda([this]()
        {
            const UTerrainDesignerNodeBase* Target = GetPreviewTarget();
            return Target
                ? FText::FromName(Target->GetOpOutputName(PreviewOutputIndex))
                : LOCTEXT("OutputLabel", "Out");
        }),
        LOCTEXT("OutputTooltip", "Which output of the viewed node to display."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Visible"),
        false,
        NAME_None,
        TAttribute<EVisibility>::CreateLambda([this]()
        {
            const UTerrainDesignerNodeBase* Target = GetPreviewTarget();
            return Target && Target->GetNumOpOutputs() > 1 ? EVisibility::Visible : EVisibility::Collapsed;
        }));

    ToolbarBuilder.AddComboButton(
        FUIAction(),
        FOnGetContent::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::MakeDisplayModeMenu),
        TAttribute<FText>::CreateLambda([this]()
        {
            return StaticEnum<ETerrainPreviewMode>()->GetDisplayNameTextByValue(int64(PreviewMode));
        }),
        LOCTEXT("DisplayModeTooltip", "How the viewport colors the terrain."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Palette"));

    ToolbarBuilder.EndSection();
}

TSharedRef<SWidget> FTerrainDesignerAssetEditorToolkit::MakeOutputMenu()
{
    FMenuBuilder MenuBuilder(true, nullptr);
    if (const UTerrainDesignerNodeBase* Target = GetPreviewTarget())
    {
        for (int32 Index = 0; Index < Target->GetNumOpOutputs(); ++Index)
        {
            MenuBuilder.AddMenuEntry(
                FText::FromName(Target->GetOpOutputName(Index)),
                FText::GetEmpty(),
                FSlateIcon(),
                FUIAction(
                    FExecuteAction::CreateLambda([this, Index]()
                    {
                        PreviewOutputIndex = Index;
                        RequestPreviewRefresh();
                    }),
                    FCanExecuteAction(),
                    FIsActionChecked::CreateLambda([this, Index]() { return PreviewOutputIndex == Index; })),
                NAME_None,
                EUserInterfaceActionType::RadioButton);
        }
    }
    return MenuBuilder.MakeWidget();
}

TSharedRef<SWidget> FTerrainDesignerAssetEditorToolkit::MakeDisplayModeMenu()
{
    FMenuBuilder MenuBuilder(true, nullptr);
    const UEnum* ModeEnum = StaticEnum<ETerrainPreviewMode>();
    for (int32 Index = 0; Index < ModeEnum->NumEnums() - 1; ++Index)
    {
        const ETerrainPreviewMode Mode = ETerrainPreviewMode(ModeEnum->GetValueByIndex(Index));
        MenuBuilder.AddMenuEntry(
            ModeEnum->GetDisplayNameTextByIndex(Index),
            FText::GetEmpty(),
            FSlateIcon(),
            FUIAction(
                FExecuteAction::CreateLambda([this, Mode]()
                {
                    PreviewMode = Mode;
                    DisplayLastResult(); // recolor only, no re-evaluation
                }),
                FCanExecuteAction(),
                FIsActionChecked::CreateLambda([this, Mode]() { return PreviewMode == Mode; })),
            NAME_None,
            EUserInterfaceActionType::RadioButton);
    }

    MenuBuilder.AddSeparator();
    MenuBuilder.AddMenuEntry(
        LOCTEXT("WaterOverlay", "Water"),
        LOCTEXT("WaterOverlayTooltip", "Tint water from Rivers, Lakes and Sea nodes in the viewed chain blue."),
        FSlateIcon(),
        FUIAction(
            FExecuteAction::CreateLambda([this]()
            {
                bShowWater = !bShowWater;
                DisplayLastResult(); // recolor only, no re-evaluation
            }),
            FCanExecuteAction(),
            FIsActionChecked::CreateLambda([this]() { return bShowWater; })),
        NAME_None,
        EUserInterfaceActionType::ToggleButton);
    return MenuBuilder.MakeWidget();
}

// ==========================================
// EVENTS
// ==========================================

void FTerrainDesignerAssetEditorToolkit::OnSelectionChanged(const FGraphPanelSelectionSet& Selection)
{
    TArray<UObject*> SelectedObjects;
    for (UObject* SelectedObject : Selection)
    {
        if (SelectedObject)
        {
            SelectedObjects.Add(SelectedObject);
        }
    }

    SelectedNode = SelectedObjects.Num() == 1 ? Cast<UTerrainDesignerNodeBase>(SelectedObjects[0]) : nullptr;

    // Selecting a node leaves Sculpt (the view switches to that node).
    if (bSculptMode && !SelectedObjects.IsEmpty())
    {
        EndSculptStroke();
        bSculptMode = false;
    }

    if (DetailsView.IsValid())
    {
        // Nothing selected: brush settings while sculpting, else the Terrain Definition / build settings.
        if (SelectedObjects.IsEmpty())
        {
            SelectedObjects.Add(bSculptMode && SculptSettings.IsValid()
                ? static_cast<UObject*>(SculptSettings.Get()) : static_cast<UObject*>(Asset.Get()));
        }
        DetailsView->SetObjects(SelectedObjects, true, false);
    }

    if (!IsViewLocked())
    {
        RequestPreviewRefresh();
    }
}

void FTerrainDesignerAssetEditorToolkit::OnGraphChanged(const FEdGraphEditAction& Action)
{
    RequestPreviewRefresh();
}

void FTerrainDesignerAssetEditorToolkit::PostUndo(bool bSuccess)
{
    if (GraphEditor.IsValid())
    {
        GraphEditor->ClearSelectionSet();
        GraphEditor->NotifyGraphChanged();
    }
    RequestPreviewRefresh();
}

void FTerrainDesignerAssetEditorToolkit::PostRedo(bool bSuccess)
{
    PostUndo(bSuccess);
}

// ==========================================
// PREVIEW TARGET / LOCK
// ==========================================

UTerrainDesignerNodeBase* FTerrainDesignerAssetEditorToolkit::GetPreviewTarget() const
{
    const UEdGraph* Graph = GetGraph();
    auto IsInGraph = [Graph](const UTerrainDesignerNodeBase* Node)
    {
        return Node && Graph && Graph->Nodes.Contains(Node);
    };

    if (IsInGraph(LockedNode.Get()))
    {
        return LockedNode.Get();
    }
    if (IsInGraph(SelectedNode.Get()))
    {
        return SelectedNode.Get();
    }
    return nullptr; // graph output
}

bool FTerrainDesignerAssetEditorToolkit::IsViewLocked() const
{
    return LockedNode.IsValid();
}

bool FTerrainDesignerAssetEditorToolkit::CanToggleLockView() const
{
    return IsViewLocked() || SelectedNode.IsValid();
}

void FTerrainDesignerAssetEditorToolkit::ToggleLockView()
{
    SetLockedNode(IsViewLocked() ? nullptr : SelectedNode.Get());
    RequestPreviewRefresh();
}

void FTerrainDesignerAssetEditorToolkit::SetLockedNode(UTerrainDesignerNodeBase* Node)
{
    if (UTerrainDesignerNodeBase* Previous = LockedNode.Get())
    {
        Previous->bViewLocked = false;
        if (GraphEditor.IsValid())
        {
            GraphEditor->RefreshNode(*Previous);
        }
    }

    LockedNode = Node;
    if (Node)
    {
        Node->bViewLocked = true;
        if (GraphEditor.IsValid())
        {
            GraphEditor->RefreshNode(*Node);
        }
    }
}

// ==========================================
// EVALUATION
// ==========================================

void FTerrainDesignerAssetEditorToolkit::RequestPreviewRefresh()
{
    if (PreviewTickerHandle.IsValid())
    {
        return; // Already scheduled.
    }
    PreviewTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
        FTickerDelegate::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::TickPreviewRefresh));
}

bool FTerrainDesignerAssetEditorToolkit::TickPreviewRefresh(float DeltaTime)
{
    PreviewTickerHandle.Reset();
    StartBuild(/*bFullBuild*/ false);
    return false; // One-shot.
}

void FTerrainDesignerAssetEditorToolkit::StartBuild(bool bFullBuild)
{
    if (!Asset)
    {
        return;
    }

    FBuildSlot& Slot = bFullBuild ? FullBuildSlot : PreviewSlot;
    Slot.Cancel();

    const UTerrainDesignerNodeBase* Target = bFullBuild ? nullptr : GetPreviewTarget();
    if (!bFullBuild && Target != LastTargetNode.Get())
    {
        LastTargetNode = const_cast<UTerrainDesignerNodeBase*>(Target);
        PreviewOutputIndex = 0;
    }

    FTerrainDesignerEvalContext Context = Asset->MakeEvalContext(/*bPreview*/ !bFullBuild);

    // Compile on the game thread: nodes -> ops holding parameter copies.
    FTerrainCompiledGraph Compiled;
    FString Error;
    if (!FTerrainDesignerGraphEvaluator::Compile(
        GetGraph(), Target, bFullBuild ? 0 : PreviewOutputIndex, Context, Compiled, Error))
    {
        if (bFullBuild)
        {
            FNotificationInfo Info(FText::FromString(Error));
            Info.ExpireDuration = 5.0f;
            if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
            {
                Item->SetCompletionState(SNotificationItem::CS_Fail);
            }
        }
        else
        {
            ShowError(Error);
        }
        return;
    }

    TSharedPtr<FBuildProgress> Progress = MakeShared<FBuildProgress>();
    Context.CancelFlag = &Progress->bCancel;

    const uint32 BuildId = ++BuildCounter;
    Slot.Progress = Progress;
    Slot.ActiveId = BuildId;
    Slot.StartTime = FPlatformTime::Seconds();

    Slot.Thumbnails.Reset();
    for (int32 StepIndex = 0; StepIndex < Compiled.Steps.Num(); ++StepIndex)
    {
        UTerrainDesignerNodeBase* StepNode = Cast<UTerrainDesignerNodeBase>(Compiled.StepNodes[StepIndex].ResolveObjectPtr());
        if (StepNode)
        {
            Slot.Thumbnails.Add({ StepNode, Compiled.Steps[StepIndex].Hash, StepNode->IsMaskOutput(0) });
        }
    }

    auto FailExtraCompile = [this, &Slot](const FString& Message)
    {
        bWriteLandscapeAfterBuild = false;
        PendingExport = ETerrainExportAction::None;
        Slot.Progress.Reset();
        Slot.ActiveId = 0;
        FNotificationInfo Info(FText::FromString(Message));
        Info.ExpireDuration = 5.0f;
        if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
        {
            Item->SetCompletionState(SNotificationItem::CS_Fail);
        }
    };

    // Landscape write / mask export: also evaluate Paint Layer (and Mask Export) nodes.
    const bool bExportMasks = bFullBuild &&
        (PendingExport == ETerrainExportAction::Files || PendingExport == ETerrainExportAction::Textures);
    TArray<FPaintLayerJob> LayerJobs;
    if (bFullBuild && (bWriteLandscapeAfterBuild || bExportMasks))
    {
        for (UEdGraphNode* Node : GetGraph()->Nodes)
        {
            UTerrainDesignerPaintLayerNode* LayerNode = Cast<UTerrainDesignerPaintLayerNode>(Node);
            UTerrainDesignerMaskExportNode* MaskNode = bExportMasks ? Cast<UTerrainDesignerMaskExportNode>(Node) : nullptr;
            if (!LayerNode && !MaskNode)
            {
                continue;
            }
            UTerrainDesignerNodeBase* JobNode = LayerNode ? static_cast<UTerrainDesignerNodeBase*>(LayerNode) : MaskNode;
            FPaintLayerJob& Job = LayerJobs.AddDefaulted_GetRef();
            if (!FTerrainDesignerGraphEvaluator::Compile(GetGraph(), JobNode, 0, Context, Job.Compiled, Error))
            {
                FailExtraCompile(Error);
                return;
            }
            Job.Layer.Source = JobNode;
            if (LayerNode)
            {
                Job.Layer.Name = LayerNode->LayerName;
                Job.Layer.Order = LayerNode->Order;
                Job.Layer.Info = LayerNode->LayerInfo;
                Job.Layer.bWeightBlended = LayerNode->bWeightBlended;
            }
            else
            {
                Job.Layer.Name = FName(*MaskNode->ExportName);
                Job.Layer.bPaintLayer = false;
                Job.Layer.b16Bit = MaskNode->b16Bit;
                Job.Layer.bGenerateMips = MaskNode->bGenerateMips;
            }
        }
    }

    // UE Water export: terrain entering each Rivers / Lakes node, Sea water masks.
    TArray<FWaterJob> WaterJobs;
    if (bFullBuild && PendingExport == ETerrainExportAction::Water)
    {
        for (UEdGraphNode* Node : GetGraph()->Nodes)
        {
            if (const UTerrainDesignerSeaNode* Sea = Cast<UTerrainDesignerSeaNode>(Node))
            {
                const UTerrainDesignerNodeBase* SeaSource = nullptr;
                int32 SeaSourceOutput = 0;
                if (!FindPinSource(Sea, UTerrainDesignerNodeBase::InputPinName, SeaSource, SeaSourceOutput))
                {
                    continue;
                }
                FWaterJob& Job = WaterJobs.AddDefaulted_GetRef();
                Job.Kind = EWaterJobKind::Sea;
                Job.SeaLevelMeters = FMath::Clamp(Sea->Level, 0.0f, 1.0f) * Context.TerrainHeightMeters + Asset->BaseElevationMeters;
                if (!FTerrainDesignerGraphEvaluator::Compile(GetGraph(), Sea, 1, Context, Job.Input, Error))
                {
                    FailExtraCompile(Error);
                    return;
                }
                continue;
            }
            const UTerrainDesignerRiversNode* Rivers = Cast<UTerrainDesignerRiversNode>(Node);
            const UTerrainDesignerLakesNode* Lakes = Cast<UTerrainDesignerLakesNode>(Node);
            const UTerrainDesignerNodeBase* WaterNode = Rivers ? static_cast<const UTerrainDesignerNodeBase*>(Rivers) : Lakes;
            const UTerrainDesignerNodeBase* SourceNode = nullptr;
            int32 SourceOutput = 0;
            if (!WaterNode || !FindPinSource(WaterNode, UTerrainDesignerNodeBase::InputPinName, SourceNode, SourceOutput))
            {
                continue; // not connected: nothing to export
            }
            FWaterJob& Job = WaterJobs.AddDefaulted_GetRef();
            Job.Kind = Rivers ? EWaterJobKind::River : EWaterJobKind::Lake;
            bool bOk = FTerrainDesignerGraphEvaluator::Compile(GetGraph(), SourceNode, SourceOutput, Context, Job.Input, Error);
            if (bOk && Rivers)
            {
                Job.Params = Rivers->MakeRiverParams();
                const UTerrainDesignerNodeBase* HeadNode = nullptr;
                int32 HeadOutput = 0;
                if (FindPinSource(Rivers, TEXT("Headwaters"), HeadNode, HeadOutput))
                {
                    bOk = FTerrainDesignerGraphEvaluator::Compile(GetGraph(), HeadNode, HeadOutput, Context, Job.Second, Error);
                    Job.bHasSecond = true;
                }
            }
            else if (bOk)
            {
                Job.MinAreaM2 = Lakes->MinAreaM2;
                bOk = FTerrainDesignerGraphEvaluator::Compile(GetGraph(), Lakes, 1, Context, Job.Second, Error);
                Job.bHasSecond = true;
            }
            if (!bOk)
            {
                FailExtraCompile(Error);
                return;
            }
        }
        if (WaterJobs.IsEmpty())
        {
            FailExtraCompile(TEXT("No connected Rivers, Lakes or Sea node to export."));
            return;
        }
    }
    const float BaseElevation = Asset->BaseElevationMeters;

    const bool bIsMask = Compiled.bTargetIsMask;
    TWeakPtr<FTerrainDesignerAssetEditorToolkit> WeakThis =
        StaticCastSharedRef<FTerrainDesignerAssetEditorToolkit>(AsShared());
    TSharedPtr<FTerrainDesignerResultCache> Cache = ResultCache;

    // Sculpt edits go on top of the graph output (not on intermediate nodes or masks).
    const bool bOutputTarget = !bIsMask && (!Target || Target->IsA<UTerrainDesignerOutputNode>());
    TSharedPtr<const FTerrainDesignerSculptLayer> SculptLayer;
    if (bOutputTarget && !Asset->Sculpt.IsEmpty())
    {
        SculptLayer = MakeShared<FTerrainDesignerSculptLayer>(Asset->Sculpt);
    }

    // Execute on a worker thread.
    UE::Tasks::Launch(UE_SOURCE_LOCATION,
        [WeakThis, Compiled = MoveTemp(Compiled), LayerJobs = MoveTemp(LayerJobs), WaterJobs = MoveTemp(WaterJobs),
         Context, Progress, Cache, BuildId, bFullBuild, bIsMask, BaseElevation, bOutputTarget, SculptLayer]() mutable
        {
            auto ReportStep = [&Progress](int32 Step, int32 NumSteps, const FString& StepName)
            {
                FScopeLock Lock(&Progress->Lock);
                Progress->Step = Step + 1;
                Progress->NumSteps = NumSteps;
                Progress->StepName = StepName;
            };

            // The output, every paint layer / mask export and the water export inputs
            // run in one pass: shared steps (Erosion, Rivers...) run once and
            // intermediate results are freed early, which keeps 8k builds in memory.
            TArray<const FTerrainCompiledGraph*> Jobs;
            Jobs.Add(&Compiled);
            for (const FPaintLayerJob& Job : LayerJobs)
            {
                Jobs.Add(&Job.Compiled);
            }
            const int32 FirstWaterJob = Jobs.Num();
            for (const FWaterJob& Job : WaterJobs)
            {
                Jobs.Add(&Job.Input);
                Jobs.Add(Job.bHasSecond ? &Job.Second : &Job.Input);
            }

            TArray<FTerrainExecuteResult> JobResults;
            FString ExecuteError;
            bool bSuccess = FTerrainDesignerGraphEvaluator::ExecuteMulti(
                Jobs, Context, Cache.Get(), JobResults, ExecuteError, ReportStep);
            FTerrainExecuteResult Result = bSuccess ? MoveTemp(JobResults[0]) : FTerrainExecuteResult();

            TSharedPtr<FTerrainBuildExtras> Extras = MakeShared<FTerrainBuildExtras>();
            if (bSuccess && bOutputTarget)
            {
                // Keep the unsculpted output so live strokes can redraw on top of it.
                Extras->SculptBase = Result.Target;
                if (SculptLayer.IsValid())
                {
                    TerrainDesignerSculpt::Apply(*SculptLayer, Context, Result.Target);
                }
            }
            for (int32 L = 0; bSuccess && L < LayerJobs.Num(); ++L)
            {
                FPaintLayerJob& Job = LayerJobs[L];
                Job.Layer.Mask = MoveTemp(JobResults[1 + L].Target);
                Extras->PaintLayers.Add(MoveTemp(Job.Layer));
            }

            for (int32 W = 0; W < WaterJobs.Num(); ++W)
            {
                if (!bSuccess)
                {
                    break;
                }
                FWaterJob& Job = WaterJobs[W];
                FTerrainExecuteResult& InputResult = JobResults[FirstWaterJob + 2 * W];
                FTerrainExecuteResult& SecondResult = JobResults[FirstWaterJob + 2 * W + 1];
                {
                    {
                        FScopeLock Lock(&Progress->Lock);
                        Progress->StepName = Job.Kind == EWaterJobKind::River ? TEXT("Water export: rivers")
                            : Job.Kind == EWaterJobKind::Lake ? TEXT("Water export: lakes") : TEXT("Water export: sea");
                    }
                    switch (Job.Kind)
                    {
                    case EWaterJobKind::River:
                        bSuccess = TerrainDesignerExport::BuildRiverShapes(InputResult.Target,
                            Job.bHasSecond ? &SecondResult.Target : nullptr, Context, Job.Params, BaseElevation, Extras->Water.Rivers);
                        break;
                    case EWaterJobKind::Lake:
                        bSuccess = TerrainDesignerExport::BuildLakeShapes(InputResult.Target, SecondResult.Target, Context,
                            BaseElevation, Extras->Water.Lakes, Job.MinAreaM2);
                        break;
                    case EWaterJobKind::Sea:
                        bSuccess = TerrainDesignerExport::BuildSeaShape(InputResult.Target, Context, Job.SeaLevelMeters,
                            Extras->Water.Oceans);
                        break;
                    }
                    if (!bSuccess)
                    {
                        ExecuteError = TEXT("Cancelled");
                    }
                }
            }
            if (bSuccess && !WaterJobs.IsEmpty())
            {
                TerrainDesignerExport::ConformRiversToLakes(Extras->Water);
            }

            FTerrainDesignerEvalContext ResultContext = Context;
            ResultContext.CancelFlag = nullptr;

            AsyncTask(ENamedThreads::GameThread,
                [WeakThis, BuildId, bFullBuild, bIsMask, bSuccess, Result = MoveTemp(Result),
                 ExecuteError = MoveTemp(ExecuteError), ResultContext, Extras]() mutable
                {
                    if (TSharedPtr<FTerrainDesignerAssetEditorToolkit> This = WeakThis.Pin())
                    {
                        This->OnBuildFinished(bFullBuild, BuildId, bSuccess, MoveTemp(Result),
                            ExecuteError, ResultContext, bIsMask, Extras);
                    }
                });
        });
}

void FTerrainDesignerAssetEditorToolkit::OnBuildFinished(
    bool bFullBuild,
    uint32 BuildId,
    bool bSuccess,
    FTerrainExecuteResult&& Result,
    const FString& Error,
    const FTerrainDesignerEvalContext& Context,
    bool bIsMask,
    TSharedPtr<FTerrainBuildExtras> Extras
)
{
    const ETerrainExportAction ExportAction = bFullBuild ? PendingExport : ETerrainExportAction::None;
    if (bFullBuild && FullBuildSlot.ActiveId == BuildId)
    {
        PendingExport = ETerrainExportAction::None;
    }
    TArray<TerrainDesignerLandscapeWriter::FPaintLayer> PaintLayers;
    TArray<TerrainDesignerExport::FMaskLayer> ExportMasks;
    if (Extras.IsValid())
    {
        for (TerrainDesignerLandscapeWriter::FPaintLayer& Layer : Extras->PaintLayers)
        {
            ExportMasks.Add({ Layer.Name.ToString(), Layer.Mask, Layer.b16Bit, Layer.bGenerateMips });
            if (Layer.bPaintLayer)
            {
                PaintLayers.Add(MoveTemp(Layer));
            }
        }
    }
    FBuildSlot& Slot = bFullBuild ? FullBuildSlot : PreviewSlot;
    if (Slot.ActiveId != BuildId || !Slot.IsRunning())
    {
        return; // Superseded by a newer build.
    }
    const double ElapsedMs = (FPlatformTime::Seconds() - Slot.StartTime) * 1000.0;
    Slot.Progress.Reset();

    const bool bWriteLandscape = bFullBuild && bWriteLandscapeAfterBuild;
    if (bFullBuild)
    {
        bWriteLandscapeAfterBuild = false;
    }

    if (!bSuccess)
    {
        if (Error == TEXT("Cancelled"))
        {
            return;
        }
        if (bFullBuild)
        {
            FNotificationInfo Info(FText::FromString(Error));
            Info.ExpireDuration = 5.0f;
            if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
            {
                Item->SetCompletionState(SNotificationItem::CS_Fail);
            }
        }
        else
        {
            ShowError(Error);
        }
        return;
    }

    UpdateThumbnails(Slot.Thumbnails, Context);
    LastTarget = MoveTemp(Result.Target);
    LastSculptBase = Extras.IsValid() ? MoveTemp(Extras->SculptBase) : FTerrainHeightfield();
    if (!bFullBuild && LastSculptBase.IsValid() && !Asset->Sculpt.IsEmpty())
    {
        // Strokes made while this preview was building are not in its snapshot: re-apply the current layer.
        LastTarget = LastSculptBase;
        TerrainDesignerSculpt::Apply(Asset->Sculpt, Context, LastTarget);
    }
    LastDrape = MoveTemp(Result.Drape);
    LastWater = MoveTemp(Result.Water);
    LastContext = Context;
    bLastIsMask = bIsMask;
    DisplayLastResult();

    // Playability statistics of the final terrain (Terrain Definition panel).
    const UTerrainDesignerNodeBase* StatsTarget = bFullBuild ? nullptr : GetPreviewTarget();
    if (!bIsMask && (!StatsTarget || StatsTarget->IsA<UTerrainDesignerOutputNode>()))
    {
        const TerrainDesignerPlayability::FStats Stats = TerrainDesignerPlayability::Compute(LastTarget, Context);
        Asset->PlayabilityResolution = Stats.Resolution;
        Asset->PlayabilityEasyPercent = Stats.EasyPercent;
        Asset->PlayabilityMediumPercent = Stats.MediumPercent;
        Asset->PlayabilitySteepPercent = Stats.SteepPercent;
        Asset->PlayabilityMeanSlope = Stats.MeanSlope;
        Asset->PlayabilityMaxSlope = Stats.MaxSlope;
        const FString Warning = Stats.GetWarning();
        Asset->PlayabilityStatus = Warning.IsEmpty() ? TEXT("OK: meets the game map targets.") : TEXT("WARNING: ") + Warning;
    }

    if (bWriteLandscape)
    {
        const TerrainDesignerLandscapeWriter::FResult Written =
            TerrainDesignerLandscapeWriter::CreateOrUpdate(Asset, LastTarget, Context, PaintLayers);

        // Remember created / resolved Layer Info assets on their nodes for the next update.
        for (const TerrainDesignerLandscapeWriter::FPaintLayer& Layer : PaintLayers)
        {
            UTerrainDesignerPaintLayerNode* LayerNode = Cast<UTerrainDesignerPaintLayerNode>(Layer.Source.Get());
            if (LayerNode && Layer.Info && LayerNode->LayerInfo != Layer.Info)
            {
                LayerNode->Modify();
                LayerNode->LayerInfo = Layer.Info;
            }
        }

        FString Message = Written.Message;
        if (Written.bSuccess && GetDefault<UTerrainDesignerSettings>()->bAutoBrushSizeFromLandscape)
        {
            // Landscape tool brush big enough for this map: up to half its width.
            const float WantedMeters = FMath::Max(GetDefault<UTerrainDesignerSettings>()->LandscapeBrushSizeMaxMeters,
                0.5f * Context.TerrainScaleMeters);
            if (TerrainDesignerBrushSize::EnsureLandscapeBrushLimit(WantedMeters))
            {
                Message += FString::Printf(TEXT("\nLandscape brush size limit raised to %.0f m (reopen Landscape mode to see it)."),
                    TerrainDesignerBrushSize::GetLandscapeBrushSliderMaxMeters());
            }
        }
        if (Written.bSuccess && Asset->bRegeneratePCGAfterLandscapeUpdate)
        {
            const int32 Regenerated = TerrainDesignerPCG::RegenerateComponents(GEditor ? GEditor->GetEditorWorldContext().World() : nullptr);
            if (Regenerated > 0)
            {
                Message += FString::Printf(TEXT("\nRegenerated %d PCG component(s)."), Regenerated);
            }
        }
        if (Written.bResampled)
        {
            Message += FString::Printf(
                TEXT("\nBuild Resolution %d is not a landscape size; resampled to %d. Use 505/1009/2017/4033 to avoid this."),
                LastTarget.Size, Written.Size);
        }
        FNotificationInfo Info(FText::FromString(Message));
        Info.ExpireDuration = Written.bSuccess ? 8.0f : 6.0f;
        if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
        {
            Item->SetCompletionState(Written.bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
        }
    }
    else if (ExportAction != ETerrainExportAction::None)
    {
        FString Message;
        bool bExported = false;
        switch (ExportAction)
        {
        case ETerrainExportAction::Files:
            bExported = TerrainDesignerExport::WriteFiles(Asset, ExportFolder, LastTarget, ExportMasks, Context, Message);
            break;
        case ETerrainExportAction::Textures:
            bExported = TerrainDesignerExport::CreateMaskTextures(Asset, ExportMasks, Message);
            break;
        case ETerrainExportAction::Water:
            bExported = Extras.IsValid() && TerrainDesignerExport::SpawnWaterBodies(Asset, Extras->Water, Context, Message);
            break;
        default:
            break;
        }
        FNotificationInfo Info(FText::FromString(Message));
        Info.ExpireDuration = 8.0f;
        if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
        {
            Item->SetCompletionState(bExported ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
        }
    }
    else if (bFullBuild)
    {
        float MinValue, MaxValue;
        LastTarget.GetMinMax(MinValue, MaxValue);
        FNotificationInfo Info(FText::FromString(FString::Printf(
            TEXT("Build complete: %d x %d in %.0f ms\nMin %.1f m  |  Max %.1f m"),
            LastTarget.Size, LastTarget.Size, ElapsedMs,
            MinValue * Context.TerrainHeightMeters, MaxValue * Context.TerrainHeightMeters)));
        Info.ExpireDuration = 6.0f;
        if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
        {
            Item->SetCompletionState(SNotificationItem::CS_Success);
        }
    }

    const UTerrainDesignerNodeBase* Target = bFullBuild ? nullptr : GetPreviewTarget();
    PreviewStatus = FText::Format(
        LOCTEXT("PreviewStatus", "{0}  |  {1} x {1}  |  {2} ms  |  {3} computed, {4} cached"),
        Target ? Target->GetNodeTitle(ENodeTitleType::ListView) : LOCTEXT("OutputName", "Output"),
        FText::AsNumber(Context.Resolution),
        FText::AsNumber(FMath::RoundToInt(ElapsedMs)),
        FText::AsNumber(Result.Computed),
        FText::AsNumber(Result.CacheHits));
    bPreviewHasError = false;
}

void FTerrainDesignerAssetEditorToolkit::DisplayLastResult()
{
    if (!LastTarget.IsValid())
    {
        return;
    }

    // Masks are draped over their source terrain when one is available.
    const bool bDrape = bLastIsMask && LastDrape.IsValid() && LastDrape.Size == LastTarget.Size;
    const FTerrainHeightfield& Geometry = bDrape ? LastDrape : LastTarget;
    const FTerrainHeightfield* Mask = bLastIsMask ? &LastTarget : nullptr;
    const FTerrainHeightfield* Water =
        (bShowWater && LastWater.IsValid() && LastWater.Size == Geometry.Size) ? &LastWater : nullptr;

    if (PreviewViewport.IsValid())
    {
        PreviewViewport->UpdateTerrain(Geometry, Mask, Water, LastContext, PreviewMode);
    }
    if (View2D.IsValid())
    {
        View2D->UpdateTerrain(Geometry, Mask, Water, LastContext, PreviewMode);
    }
}

void FTerrainDesignerAssetEditorToolkit::ShowError(const FString& Error)
{
    PreviewStatus = FText::FromString(Error);
    bPreviewHasError = true;

    // Show a flat placeholder instead of a stale terrain.
    if (Asset)
    {
        const FTerrainDesignerEvalContext Context = Asset->MakeEvalContext(true);
        LastTarget.Initialize(Context.Resolution);
        LastDrape = FTerrainHeightfield();
        LastWater = FTerrainHeightfield();
        LastContext = Context;
        bLastIsMask = false;
        DisplayLastResult();
    }
}

FText FTerrainDesignerAssetEditorToolkit::GetStatusText() const
{
    auto Describe = [](const FBuildSlot& Slot, const FText& Prefix) -> FText
    {
        FScopeLock Lock(&Slot.Progress->Lock);
        if (Slot.Progress->NumSteps == 0)
        {
            return FText::Format(LOCTEXT("BuildingStart", "{0}..."), Prefix);
        }
        return FText::Format(LOCTEXT("BuildingStep", "{0}... {1} ({2}/{3})"),
            Prefix, FText::FromString(Slot.Progress->StepName),
            FText::AsNumber(Slot.Progress->Step), FText::AsNumber(Slot.Progress->NumSteps));
    };

    if (FullBuildSlot.IsRunning())
    {
        return Describe(FullBuildSlot, LOCTEXT("BuildingFull", "Building"));
    }
    if (PreviewSlot.IsRunning() && FPlatformTime::Seconds() - PreviewSlot.StartTime > 0.15)
    {
        return Describe(PreviewSlot, LOCTEXT("BuildingPreview", "Updating preview"));
    }
    return PreviewStatus;
}

// ==========================================
// GRAPH COMMANDS
// ==========================================

void FTerrainDesignerAssetEditorToolkit::SelectAllNodes()
{
    if (GraphEditor.IsValid())
    {
        GraphEditor->SelectAllNodes();
    }
}

bool FTerrainDesignerAssetEditorToolkit::CanDeleteNodes() const
{
    if (!GraphEditor.IsValid())
    {
        return false;
    }
    for (UObject* Object : GraphEditor->GetSelectedNodes())
    {
        const UEdGraphNode* Node = Cast<UEdGraphNode>(Object);
        if (Node && Node->CanUserDeleteNode())
        {
            return true;
        }
    }
    return false;
}

void FTerrainDesignerAssetEditorToolkit::DeleteSelectedNodes()
{
    UEdGraph* Graph = GetGraph();
    if (!GraphEditor.IsValid() || !Graph)
    {
        return;
    }

    const FScopedTransaction Transaction(FGenericCommands::Get().Delete->GetDescription());
    Graph->Modify();

    const FGraphPanelSelectionSet Selected = GraphEditor->GetSelectedNodes();
    GraphEditor->ClearSelectionSet();

    for (UObject* Object : Selected)
    {
        UEdGraphNode* Node = Cast<UEdGraphNode>(Object);
        if (Node && Node->CanUserDeleteNode())
        {
            if (Node == LockedNode.Get())
            {
                SetLockedNode(nullptr);
            }
            Node->Modify();
            Node->DestroyNode();
        }
    }
}

bool FTerrainDesignerAssetEditorToolkit::CanCopyNodes() const
{
    if (!GraphEditor.IsValid())
    {
        return false;
    }
    for (UObject* Object : GraphEditor->GetSelectedNodes())
    {
        const UEdGraphNode* Node = Cast<UEdGraphNode>(Object);
        if (Node && Node->CanDuplicateNode())
        {
            return true;
        }
    }
    return false;
}

void FTerrainDesignerAssetEditorToolkit::CopySelectedNodes()
{
    if (!GraphEditor.IsValid())
    {
        return;
    }

    TSet<UObject*> NodesToCopy;
    for (UObject* Object : GraphEditor->GetSelectedNodes())
    {
        UEdGraphNode* Node = Cast<UEdGraphNode>(Object);
        if (Node && Node->CanDuplicateNode())
        {
            Node->PrepareForCopying();
            NodesToCopy.Add(Node);
        }
    }

    FString ExportedText;
    FEdGraphUtilities::ExportNodesToText(NodesToCopy, ExportedText);
    FPlatformApplicationMisc::ClipboardCopy(*ExportedText);
}

bool FTerrainDesignerAssetEditorToolkit::CanCutNodes() const
{
    return CanCopyNodes() && CanDeleteNodes();
}

void FTerrainDesignerAssetEditorToolkit::CutSelectedNodes()
{
    CopySelectedNodes();
    DeleteSelectedNodes();
}

bool FTerrainDesignerAssetEditorToolkit::CanPasteNodes() const
{
    UEdGraph* Graph = GetGraph();
    if (!Graph)
    {
        return false;
    }
    FString ClipboardContent;
    FPlatformApplicationMisc::ClipboardPaste(ClipboardContent);
    return FEdGraphUtilities::CanImportNodesFromText(Graph, ClipboardContent);
}

void FTerrainDesignerAssetEditorToolkit::PasteNodes()
{
    UEdGraph* Graph = GetGraph();
    if (!GraphEditor.IsValid() || !Graph)
    {
        return;
    }

    FString TextToImport;
    FPlatformApplicationMisc::ClipboardPaste(TextToImport);

    const FScopedTransaction Transaction(FGenericCommands::Get().Paste->GetDescription());
    Graph->Modify();
    GraphEditor->ClearSelectionSet();

    TSet<UEdGraphNode*> PastedNodes;
    FEdGraphUtilities::ImportNodesFromText(Graph, TextToImport, PastedNodes);
    if (PastedNodes.IsEmpty())
    {
        return;
    }

    // Keep the pasted group's layout, centered on the paste location.
    FVector2f Average = FVector2f::ZeroVector;
    for (const UEdGraphNode* Node : PastedNodes)
    {
        Average += FVector2f(Node->NodePosX, Node->NodePosY);
    }
    Average /= float(PastedNodes.Num());

    const FVector2f PasteLocation = GraphEditor->GetPasteLocation2f();
    for (UEdGraphNode* Node : PastedNodes)
    {
        Node->NodePosX = int32(Node->NodePosX - Average.X + PasteLocation.X);
        Node->NodePosY = int32(Node->NodePosY - Average.Y + PasteLocation.Y);
        Node->SnapToGrid(16);
        Node->CreateNewGuid();
        if (UTerrainDesignerNodeBase* TerrainNode = Cast<UTerrainDesignerNodeBase>(Node))
        {
            TerrainNode->bViewLocked = false;
        }
        GraphEditor->SetNodeSelection(Node, true);
    }

    GraphEditor->NotifyGraphChanged();
    RequestPreviewRefresh();
}

bool FTerrainDesignerAssetEditorToolkit::CanDuplicateNodes() const
{
    return CanCopyNodes();
}

void FTerrainDesignerAssetEditorToolkit::DuplicateNodes()
{
    CopySelectedNodes();
    PasteNodes();
}


void FTerrainDesignerAssetEditorToolkit::CreateComment()
{
    UEdGraph* Graph = GetGraph();
    const UTerrainDesignerGraphSchema* Schema = Graph ? Cast<UTerrainDesignerGraphSchema>(Graph->GetSchema()) : nullptr;
    if (!Schema || !GraphEditor.IsValid())
    {
        return;
    }
    const FScopedTransaction Transaction(LOCTEXT("AddCommentTransaction", "Add Comment"));
    Graph->Modify();
    if (TSharedPtr<FEdGraphSchemaAction> Action = Schema->GetCreateCommentAction())
    {
        Action->PerformAction(Graph, nullptr, FVector2f(GraphEditor->GetPasteLocation2f()), true);
    }
}

void FTerrainDesignerAssetEditorToolkit::UpdateThumbnails(const TArray<FThumbnailStep>& Steps,
    const FTerrainDesignerEvalContext& Context)
{
    if (!Asset || !Asset->bShowNodeThumbnails || !ResultCache.IsValid())
    {
        return;
    }
    constexpr int32 ThumbSize = 96;
    FTerrainDesignerEvalContext ThumbContext = Context;
    ThumbContext.Resolution = ThumbSize;
    ThumbContext.CancelFlag = nullptr;

    for (const FThumbnailStep& Step : Steps)
    {
        UTerrainDesignerNodeBase* Node = Step.Node.Get();
        const FTerrainDesignerResultCache::FResult Result = Node ? ResultCache->Find(Step.Hash) : nullptr;
        if (!Result.IsValid() || Result->IsEmpty() || !(*Result)[0].IsValid())
        {
            continue;
        }

        const FTerrainHeightfield& Source = (*Result)[0];
        FTerrainHeightfield Small;
        Small.Initialize(ThumbSize);
        const float Inv = 1.0f / float(ThumbSize - 1);
        for (int32 Y = 0; Y < ThumbSize; ++Y)
        {
            for (int32 X = 0; X < ThumbSize; ++X)
            {
                Small.Data[Y * ThumbSize + X] = Source.SampleUV(X * Inv, Y * Inv);
            }
        }

        TArray<FLinearColor> Colors;
        TerrainDesignerColorize::Build(Small, Step.bIsMask ? &Small : nullptr, ThumbContext,
            ETerrainPreviewMode::Auto, /*bApplyShade*/ !Step.bIsMask, Colors);
        if (Colors.Num() != ThumbSize * ThumbSize)
        {
            continue;
        }

        UTexture2D* Texture = Node->ThumbnailTexture;
        if (!Texture)
        {
            Texture = UTexture2D::CreateTransient(ThumbSize, ThumbSize, PF_B8G8R8A8);
            if (!Texture)
            {
                continue;
            }
            Texture->SRGB = true;
            Texture->Filter = TF_Bilinear;
            Node->ThumbnailTexture = Texture;
        }
        FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
        FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
        for (int32 I = 0; I < Colors.Num(); ++I)
        {
            Pixels[I] = Colors[I].ToFColor(/*bSRGB*/ true);
        }
        Mip.BulkData.Unlock();
        Texture->UpdateResource();
    }
}


TSharedRef<SWidget> FTerrainDesignerAssetEditorToolkit::MakeExportMenu()
{
    FMenuBuilder MenuBuilder(/*bShouldCloseWindowAfterMenuSelection*/ true, nullptr);
    MenuBuilder.AddMenuEntry(
        LOCTEXT("ExportFiles", "Heightmap && Mask Files..."),
        LOCTEXT("ExportFilesTooltip",
            "Build and write <Graph>_Height.r16 / .png (16-bit), one PNG per Paint Layer / Mask Export node\n"
            "and <Graph>_ImportSettings.txt (Landscape scale and location) into a folder."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Save"),
        FUIAction(FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::RequestExport, ETerrainExportAction::Files)));
    MenuBuilder.AddMenuEntry(
        LOCTEXT("ExportTextures", "Mask Textures (PCG)"),
        LOCTEXT("ExportTexturesTooltip",
            "Build and create grayscale texture assets for every Paint Layer / Mask Export node\n"
            "in <graph folder>/<Graph>_Masks (PCG Texture Data, material masks...)."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.Texture2D"),
        FUIAction(FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::RequestExport, ETerrainExportAction::Textures)));
    MenuBuilder.AddMenuEntry(
        LOCTEXT("ExportWater", "UE Water Bodies"),
        LOCTEXT("ExportWaterTooltip",
            "Build and place Water Body River actors along the Rivers network and Water Body Lake actors on the lakes.\n"
            "Replaces the water bodies created for this graph before. Requires the Water plugin."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.WaterBodyRiver"),
        FUIAction(FExecuteAction::CreateRaw(this, &FTerrainDesignerAssetEditorToolkit::RequestExport, ETerrainExportAction::Water)));
    MenuBuilder.AddSeparator();
    MenuBuilder.AddMenuEntry(
        LOCTEXT("RegeneratePCG", "Regenerate PCG Components"),
        LOCTEXT("RegeneratePCGTooltip", "Regenerate every PCG component in the level (e.g. after Update Landscape)."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"),
        FUIAction(FExecuteAction::CreateLambda([]()
        {
            const int32 Count = TerrainDesignerPCG::RegenerateComponents(GEditor ? GEditor->GetEditorWorldContext().World() : nullptr);
            FNotificationInfo Info(FText::Format(LOCTEXT("RegeneratedPCG", "Regenerated {0} PCG component(s)."), FText::AsNumber(Count)));
            Info.ExpireDuration = 4.0f;
            FSlateNotificationManager::Get().AddNotification(Info);
        })));
    MenuBuilder.AddMenuEntry(
        LOCTEXT("CreatePCGSample", "Create Sample PCG Scatter Graph"),
        LOCTEXT("CreatePCGSampleTooltip",
            "(Re)creates /TerrainDesigner/PCG/PCG_TerrainScatter: trees, rocks and ore from the TreeDensity,\n"
            "RockOutcrop and OreSpots landscape layers (Paint Layer nodes with Weight Blended off)."),
        FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Plus"),
        FUIAction(FExecuteAction::CreateLambda([]()
        {
            FString Message;
            const bool bOk = TerrainDesignerPCG::CreateScatterGraphAsset(Message);
            FNotificationInfo Info(FText::FromString(Message));
            Info.ExpireDuration = 6.0f;
            if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
            {
                Item->SetCompletionState(bOk ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
            }
        })));
    return MenuBuilder.MakeWidget();
}

void FTerrainDesignerAssetEditorToolkit::RequestExport(ETerrainExportAction Action)
{
    if (Action == ETerrainExportAction::Files)
    {
        IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
        if (!DesktopPlatform)
        {
            return;
        }
        if (ExportFolder.IsEmpty())
        {
            ExportFolder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("TerrainDesigner"));
        }
        FString Chosen;
        const void* ParentWindow = FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr);
        if (!DesktopPlatform->OpenDirectoryDialog(ParentWindow, TEXT("Export heightmap and masks to..."), ExportFolder, Chosen))
        {
            return; // cancelled
        }
        ExportFolder = Chosen;
    }
    bWriteLandscapeAfterBuild = false;
    PendingExport = Action;
    StartBuild(/*bFullBuild*/ true);
}


// ==========================================
// SCULPT (hand edits in the 3D view)
// ==========================================

bool FTerrainDesignerAssetEditorToolkit::IsSculptMode() const
{
    return bSculptMode;
}

void FTerrainDesignerAssetEditorToolkit::ToggleSculptMode()
{
    bSculptMode = !bSculptMode;
    if (bSculptMode)
    {
        if (!SculptSettings.IsValid())
        {
            SculptSettings.Reset(NewObject<UTerrainDesignerSculptSettings>(GetTransientPackage()));
        }
        // Brush proportional to the map: 3% of its width, refitted when the terrain size changes.
        UTerrainDesignerSculptSettings* Settings = SculptSettings.Get();
        if (!FMath::IsNearlyEqual(Settings->FittedTerrainScale, Asset->TerrainScaleMeters))
        {
            Settings->BrushRadiusMeters = FMath::Max(5.0f, 0.03f * Asset->TerrainScaleMeters);
            Settings->FittedTerrainScale = Asset->TerrainScaleMeters;
        }
        // Sculpt edits the final terrain: always show the graph output.
        SetLockedNode(nullptr);
        if (GraphEditor.IsValid())
        {
            GraphEditor->ClearSelectionSet();
        }
        SelectedNode.Reset();
        if (DetailsView.IsValid())
        {
            DetailsView->SetObject(Settings, true);
        }
    }
    else
    {
        EndSculptStroke();
        if (DetailsView.IsValid())
        {
            DetailsView->SetObject(Asset.Get(), true);
        }
    }
    RequestPreviewRefresh();
}

void FTerrainDesignerAssetEditorToolkit::ClearSculpt()
{
    if (!Asset || Asset->Sculpt.IsEmpty())
    {
        return;
    }
    const FScopedTransaction Transaction(LOCTEXT("ClearSculpt", "Clear Terrain Sculpt"));
    Asset->Modify();
    Asset->Sculpt = FTerrainDesignerSculptLayer();
    Asset->Sculpt.Revision = ++SculptRevisionCounter;
    RequestPreviewRefresh();
}

bool FTerrainDesignerAssetEditorToolkit::BeginSculptStroke(const FVector2f& UV)
{
    // Needs the unsculpted output of the last preview (the stroke is drawn on top of it).
    if (!bSculptMode || !Asset || !SculptSettings.IsValid() || bLastIsMask
        || !LastSculptBase.IsValid() || LastSculptBase.Size != LastTarget.Size)
    {
        return false;
    }
    SculptTransaction = MakeUnique<FScopedTransaction>(LOCTEXT("SculptStroke", "Sculpt Terrain"));
    Asset->Modify();
    TerrainDesignerSculpt::EnsureLayer(Asset->Sculpt, LastContext.TerrainScaleMeters);
    FlattenHeightMeters = TerrainDesignerSculpt::HeightMetersAt(Asset->Sculpt, LastSculptBase, LastContext, UV);
    PendingSculptBox = FBox2f(ForceInit);
    return true;
}

void FTerrainDesignerAssetEditorToolkit::SculptDab(const FVector2f& UV, float DeltaTime, bool bInvert)
{
    if (!SculptTransaction.IsValid() || !SculptSettings.IsValid() || LastSculptBase.Size != LastTarget.Size)
    {
        return;
    }
    const UTerrainDesignerSculptSettings* Settings = SculptSettings.Get();
    TerrainDesignerSculpt::FDab Dab;
    Dab.Tool = Settings->Tool;
    Dab.UV = UV;
    Dab.RadiusMeters = Settings->BrushRadiusMeters;
    Dab.Strength = Settings->Strength;
    Dab.Falloff = Settings->Falloff;
    Dab.DeltaTime = DeltaTime;
    Dab.bInvert = bInvert;
    Dab.FlattenHeightMeters = FlattenHeightMeters;
    const FBox2f Changed = TerrainDesignerSculpt::ApplyDab(Asset->Sculpt, Dab, LastSculptBase, LastContext);
    if (!Changed.bIsValid)
    {
        return;
    }
    TerrainDesignerSculpt::ApplyRegion(Asset->Sculpt, LastContext, LastSculptBase, LastTarget, Changed);
    PendingSculptBox += Changed;

    // The mesh rebuild is the expensive part: at most ~15 times a second.
    const double Now = FPlatformTime::Seconds();
    if (Now - LastSculptDisplayTime > 1.0 / 15.0)
    {
        LastSculptDisplayTime = Now;
        DisplayLastResult();
    }
}

void FTerrainDesignerAssetEditorToolkit::EndSculptStroke()
{
    if (!SculptTransaction.IsValid())
    {
        return;
    }
    Asset->Sculpt.Revision = ++SculptRevisionCounter;
    Asset->MarkPackageDirty();
    SculptTransaction.Reset();
    DisplayLastResult();
}

FTerrainSculptHooks FTerrainDesignerAssetEditorToolkit::MakeSculptHooks()
{
    FTerrainSculptHooks Hooks;
    Hooks.IsActive = [this]() { return bSculptMode; };
    Hooks.GetBrush = [this](float& OutRadius, float& OutFalloff)
    {
        OutRadius = SculptSettings.IsValid() ? SculptSettings->BrushRadiusMeters : 0.0f;
        OutFalloff = SculptSettings.IsValid() ? SculptSettings->Falloff : 0.0f;
    };
    Hooks.AdjustRadius = [this](bool bIncrease)
    {
        if (SculptSettings.IsValid() && Asset)
        {
            float& Radius = SculptSettings->BrushRadiusMeters;
            Radius = FMath::Clamp(Radius * (bIncrease ? 1.15f : 1.0f / 1.15f), 1.0f, 0.5f * Asset->TerrainScaleMeters);
            if (DetailsView.IsValid())
            {
                DetailsView->ForceRefresh();
            }
        }
    };
    Hooks.BeginStroke = [this](const FVector2f& UV) { return BeginSculptStroke(UV); };
    Hooks.StrokeDab = [this](const FVector2f& UV, float DeltaTime, bool bInvert) { SculptDab(UV, DeltaTime, bInvert); };
    Hooks.EndStroke = [this]() { EndSculptStroke(); };
    return Hooks;
}

#undef LOCTEXT_NAMESPACE
