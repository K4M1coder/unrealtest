// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "EditorUndoClient.h"
#include "Containers/Ticker.h"
#include "GraphEditor.h"
#include "HAL/CriticalSection.h"
#include <atomic>

#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"
#include "STerrainDesignerPreviewViewport.h"
#include "UObject/StrongObjectPtr.h"

class IDetailsView;
class STerrainDesignerPreviewViewport;
class STerrainDesigner2DView;
class UTerrainDesignerGraphAsset;
class UTerrainDesignerNodeBase;
class FTerrainDesignerResultCache;
class FUICommandList;
class FToolBarBuilder;
class FScopedTransaction;
class UTerrainDesignerSculptSettings;
struct FTerrainExecuteResult;
struct FTerrainBuildExtras;

// Optional work done after a full build.
enum class ETerrainExportAction : uint8
{
    None,
    Files,    // R16 / PNG heightmap + mask PNGs
    Textures, // mask texture assets (PCG)
    Water     // UE Water rivers and lakes
};

// Asset editor opened by double-clicking a Terrain Graph asset.
//
// Workflow:
//  - The viewport shows the selected node (or the locked node, or the output).
//  - Evaluation runs on a worker thread; new edits cancel the running build.
//  - Node results are cached, so only nodes downstream of a change recompute.
class FTerrainDesignerAssetEditorToolkit
    : public FAssetEditorToolkit
    , public FEditorUndoClient
{
public:
    virtual ~FTerrainDesignerAssetEditorToolkit() override;

    void InitTerrainEditor(
        EToolkitMode::Type Mode,
        const TSharedPtr<IToolkitHost>& InitToolkitHost,
        UTerrainDesignerGraphAsset* InAsset
    );

    // FAssetEditorToolkit
    virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
    virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
    virtual FName GetToolkitFName() const override;
    virtual FText GetBaseToolkitName() const override;
    virtual FString GetWorldCentricTabPrefix() const override;
    virtual FLinearColor GetWorldCentricTabColorScale() const override;

    // FEditorUndoClient
    virtual void PostUndo(bool bSuccess) override;
    virtual void PostRedo(bool bSuccess) override;

private:
    // Shared with the worker thread.
    struct FBuildProgress
    {
        std::atomic<bool> bCancel{ false };
        FCriticalSection Lock;
        FString StepName;
        int32 Step = 0;
        int32 NumSteps = 0;
    };

    // A compiled step whose cached result becomes a node thumbnail.
    struct FThumbnailStep
    {
        TWeakObjectPtr<UTerrainDesignerNodeBase> Node;
        uint32 Hash = 0;
        bool bIsMask = false;
    };

    struct FBuildSlot
    {
        TSharedPtr<FBuildProgress> Progress;
        TArray<FThumbnailStep> Thumbnails;
        uint32 ActiveId = 0;
        double StartTime = 0.0;

        bool IsRunning() const { return Progress.IsValid(); }
        void Cancel()
        {
            if (Progress.IsValid())
            {
                Progress->bCancel = true;
                Progress.Reset();
            }
        }
    };

    // Tabs
    TSharedRef<SDockTab> SpawnGraphTab(const FSpawnTabArgs& Args);
    TSharedRef<SDockTab> SpawnDetailsTab(const FSpawnTabArgs& Args);
    TSharedRef<SDockTab> SpawnPreviewTab(const FSpawnTabArgs& Args);
    TSharedRef<SDockTab> Spawn2DTab(const FSpawnTabArgs& Args);
    TSharedRef<SWidget> MakeStatusBar();

    // Graph widget / commands
    TSharedRef<SGraphEditor> CreateGraphEditorWidget();
    void BindGraphCommands();
    void FillToolbar(FToolBarBuilder& ToolbarBuilder);
    TSharedRef<SWidget> MakeOutputMenu();
    TSharedRef<SWidget> MakeDisplayModeMenu();
    TSharedRef<SWidget> MakeExportMenu();
    void RequestExport(ETerrainExportAction Action);

    // Events
    void OnSelectionChanged(const FGraphPanelSelectionSet& Selection);
    void OnGraphChanged(const struct FEdGraphEditAction& Action);
    void OnLevelObjectChanged(UObject* Object);

    // Preview target
    UTerrainDesignerNodeBase* GetPreviewTarget() const;
    void ToggleLockView();
    bool CanToggleLockView() const;
    bool IsViewLocked() const;
    void SetLockedNode(UTerrainDesignerNodeBase* Node);

    // Evaluation
    void RequestPreviewRefresh();
    bool TickPreviewRefresh(float DeltaTime);
    void StartBuild(bool bFullBuild);
    void OnBuildFinished(bool bFullBuild, uint32 BuildId, bool bSuccess, FTerrainExecuteResult&& Result,
        const FString& Error, const FTerrainDesignerEvalContext& Context, bool bIsMask,
        TSharedPtr<FTerrainBuildExtras> Extras);
    void DisplayLastResult();
    void UpdateThumbnails(const TArray<FThumbnailStep>& Steps, const FTerrainDesignerEvalContext& Context);
    void CreateComment();
    void ShowError(const FString& Error);
    FText GetStatusText() const;

    // Sculpt (hand edits in the 3D view, stored on the asset)
    bool IsSculptMode() const;
    void ToggleSculptMode();
    void ClearSculpt();
    bool BeginSculptStroke(const FVector2f& UV);
    void SculptDab(const FVector2f& UV, float DeltaTime, bool bInvert);
    void EndSculptStroke();
    FTerrainSculptHooks MakeSculptHooks();

    // Graph commands
    void DeleteSelectedNodes();
    bool CanDeleteNodes() const;
    void CopySelectedNodes();
    bool CanCopyNodes() const;
    void CutSelectedNodes();
    bool CanCutNodes() const;
    void PasteNodes();
    bool CanPasteNodes() const;
    void DuplicateNodes();
    bool CanDuplicateNodes() const;
    void SelectAllNodes();

    UEdGraph* GetGraph() const;

    TObjectPtr<UTerrainDesignerGraphAsset> Asset = nullptr;

    TSharedPtr<SGraphEditor> GraphEditor;
    TSharedPtr<IDetailsView> DetailsView;
    TSharedPtr<STerrainDesignerPreviewViewport> PreviewViewport;
    TSharedPtr<STerrainDesigner2DView> View2D;
    TSharedPtr<FUICommandList> GraphEditorCommands;

    TSharedPtr<FTerrainDesignerResultCache> ResultCache;

    TWeakObjectPtr<UTerrainDesignerNodeBase> SelectedNode;
    TWeakObjectPtr<UTerrainDesignerNodeBase> LockedNode;
    TWeakObjectPtr<UTerrainDesignerNodeBase> LastTargetNode;
    int32 PreviewOutputIndex = 0;
    ETerrainPreviewMode PreviewMode = ETerrainPreviewMode::Auto;

    FBuildSlot PreviewSlot;
    FBuildSlot FullBuildSlot;
    uint32 BuildCounter = 0;

    // Last displayed result (re-colored without re-evaluating on mode change).
    FTerrainHeightfield LastTarget;
    FTerrainHeightfield LastDrape;
    FTerrainHeightfield LastWater; // combined Rivers/Lakes/Sea water mask of the viewed chain
    bool bShowWater = true;        // "Water" overlay toggle in the display mode menu

    // Set by "Create / Update Landscape": write the next full build into the level.
    bool bWriteLandscapeAfterBuild = false;
    ETerrainExportAction PendingExport = ETerrainExportAction::None;
    FString ExportFolder;
    FTerrainDesignerEvalContext LastContext;
    bool bLastIsMask = false;

    FText PreviewStatus;
    bool bPreviewHasError = false;

    FDelegateHandle GraphChangedHandle;
    FDelegateHandle LevelObjectChangedHandle;
    FDelegateHandle ActorMovedHandle;
    FTSTicker::FDelegateHandle PreviewTickerHandle;

    // Sculpt state
    bool bSculptMode = false;
    TStrongObjectPtr<UTerrainDesignerSculptSettings> SculptSettings;
    FTerrainHeightfield LastSculptBase; // last preview output before the sculpt layer
    TUniquePtr<FScopedTransaction> SculptTransaction;
    float FlattenHeightMeters = 0.0f;
    double LastSculptDisplayTime = 0.0;
    FBox2f PendingSculptBox = FBox2f(ForceInit);
    int32 SculptRevisionCounter = 0;
};
