// Copyright 2026 Anjo. All Rights Reserved.


#include "TerrainDesignerGraphAssetFactory.h"

#include "TerrainDesignerGraphAsset.h"
#include "TerrainDesignerTemplates.h"
#include "TerrainDesignerGraphSchema.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "UObject/UObjectGlobals.h"

// ==========================================
// ASSET FACTORY
// ==========================================

UTerrainDesignerGraphAssetFactory::
UTerrainDesignerGraphAssetFactory()
{
    SupportedClass =
        UTerrainDesignerGraphAsset::StaticClass();

    bCreateNew = true;

    bEditAfterNew = true;
}

// ==========================================
// CREATE TERRAIN GRAPH ASSET
// ==========================================

UObject*
UTerrainDesignerGraphAssetFactory::FactoryCreateNew(
    UClass* InClass,
    UObject* InParent,
    FName InName,
    EObjectFlags Flags,
    UObject* Context,
    FFeedbackContext* Warn
)
{
    // Create the asset
    UTerrainDesignerGraphAsset* NewAsset =
        NewObject<UTerrainDesignerGraphAsset>(
            InParent,
            InClass,
            InName,
            Flags
        );

    if (!NewAsset)
    {
        return nullptr;
    }

    // Create a graph owned by this asset
    UEdGraph* NewGraph = NewObject<UEdGraph>(
        NewAsset,
        TEXT("TerrainGraph"),
        RF_Transactional
    );

    NewGraph->Schema =
        UTerrainDesignerGraphSchema::StaticClass();

    NewGraph->bEditable = true;

    // Store the graph reference
    NewAsset->Graph = NewGraph;

    // New graphs start from a complete template terrain (nodes can be deleted freely).
    NewGraph->GetSchema()->CreateDefaultNodesForGraph(*NewGraph);
    InitializeNewAsset(*NewAsset, *NewGraph);

    return NewAsset;
}

#define LOCTEXT_NAMESPACE "TerrainDesignerGraphAssetFactory"

FText UTerrainDesignerGraphAssetFactory::GetDisplayName() const
{
    return LOCTEXT("StarterName", "Terrain Graph");
}

void UTerrainDesignerGraphAssetFactory::InitializeNewAsset(UTerrainDesignerGraphAsset& Asset, UEdGraph& Graph) const
{
    TerrainDesignerTemplates::BuildStarterGraph(Graph);
}

FText UTerrainDesignerGameMapGraphFactory::GetDisplayName() const
{
    return LOCTEXT("GameMapName", "Terrain Graph (Game Map, Valheim-like)");
}

void UTerrainDesignerGameMapGraphFactory::InitializeNewAsset(UTerrainDesignerGraphAsset& Asset, UEdGraph& Graph) const
{
    Asset.TerrainScaleMeters = TerrainDesignerTemplates::GameMapScaleMeters;
    Asset.TerrainHeightMeters = TerrainDesignerTemplates::GameMapHeightMeters;
    Asset.Resolution = ETerrainDesignerResolution::R2017; // ~2.5 m per pixel
    TerrainDesignerTemplates::BuildGameMapGraph(Graph);
}

#undef LOCTEXT_NAMESPACE
