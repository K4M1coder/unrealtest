// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesigner.h"

#include "TerrainDesignerGraphAsset.h"
#include "Editor/STerrainDesignerGraphNode.h"
#include "EdGraphUtilities.h"

#include "AssetRegistry/AssetData.h"
#include "ContentBrowserModule.h"
#include "Editor.h"
#include "Framework/Commands/UIAction.h"
#include "IContentBrowserSingleton.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Textures/SlateIcon.h"
#include "ToolMenus.h"

#include "PCG/TerrainDesignerPCG.h"
#include "TerrainDesignerSettings.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "FTerrainDesignerModule"

// Writes the sample PCG graph into the plugin content, e.g.
//   UnrealEditor-Cmd <project> -ExecCmds="TerrainDesigner.CreatePCGSample; Quit"
static FAutoConsoleCommand GTerrainDesignerCreatePCGSample(
    TEXT("TerrainDesigner.CreatePCGSample"),
    TEXT("(Re)creates /TerrainDesigner/PCG/PCG_TerrainScatter (trees / rocks / ore from Terrain Designer density layers)."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        FString Message;
        const bool bOk = TerrainDesignerPCG::CreateScatterGraphAsset(Message);
        UE_LOG(LogTemp, Display, TEXT("TerrainDesigner.CreatePCGSample: %s %s"), bOk ? TEXT("OK") : TEXT("FAILED"), *Message);
    }));

void FTerrainDesignerModule::StartupModule()
{
    GraphNodeFactory = MakeShared<FTerrainDesignerGraphNodeFactory>();
    FEdGraphUtilities::RegisterVisualNodeFactory(GraphNodeFactory);

    UToolMenus::RegisterStartupCallback(
        FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FTerrainDesignerModule::RegisterMenus)
    );

    // Bigger Landscape brushes for large maps (Project Settings > Plugins > Terrain Designer).
    TerrainDesignerBrushSize::EnsureLandscapeBrushLimit(GetDefault<UTerrainDesignerSettings>()->LandscapeBrushSizeMaxMeters);
}

void FTerrainDesignerModule::ShutdownModule()
{
    if (GraphNodeFactory.IsValid())
    {
        FEdGraphUtilities::UnregisterVisualNodeFactory(GraphNodeFactory);
        GraphNodeFactory.Reset();
    }
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);
}

void FTerrainDesignerModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);
    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
    FToolMenuSection& Section = Menu->FindOrAddSection("TerrainDesignerSection");
    Section.AddMenuEntry(
        "OpenTerrainDesigner",
        LOCTEXT("OpenTerrainDesigner", "Terrain Designer..."),
        LOCTEXT("OpenTerrainDesignerTooltip", "Pick a Terrain Graph asset and open it in the Terrain Designer"),
        FSlateIcon(),
        FUIAction(FExecuteAction::CreateRaw(this, &FTerrainDesignerModule::OpenTerrainGraphPicker))
    );
}

void FTerrainDesignerModule::OpenTerrainGraphPicker()
{
    FContentBrowserModule& ContentBrowserModule =
        FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");

    FOpenAssetDialogConfig Config;
    Config.DialogTitleOverride = LOCTEXT("SelectTerrainGraph", "Open Terrain Graph");
    Config.AssetClassNames.Add(UTerrainDesignerGraphAsset::StaticClass()->GetClassPathName());
    Config.bAllowMultipleSelection = false;

    const TArray<FAssetData> SelectedAssets =
        ContentBrowserModule.Get().CreateModalOpenAssetDialog(Config);
    if (SelectedAssets.IsEmpty())
    {
        return; // User canceled.
    }

    if (UObject* Asset = SelectedAssets[0].GetAsset())
    {
        GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Asset);
    }
}

#undef LOCTEXT_NAMESPACE
IMPLEMENT_MODULE(FTerrainDesignerModule, TerrainDesigner)
