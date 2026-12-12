// Copyright 2026 Anjo. All Rights Reserved.

#include "AssetDefinition_TerrainDesignerGraph.h"

#include "Editor/TerrainDesignerAssetEditorToolkit.h"
#include "TerrainDesignerGraphAsset.h"

#define LOCTEXT_NAMESPACE "AssetDefinition_TerrainDesignerGraph"

FText UAssetDefinition_TerrainDesignerGraph::GetAssetDisplayName() const
{
    return LOCTEXT("DisplayName", "Terrain Graph");
}

FLinearColor UAssetDefinition_TerrainDesignerGraph::GetAssetColor() const
{
    return FLinearColor(0.3f, 0.65f, 0.35f);
}

TSoftClassPtr<UObject> UAssetDefinition_TerrainDesignerGraph::GetAssetClass() const
{
    return UTerrainDesignerGraphAsset::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_TerrainDesignerGraph::GetAssetCategories() const
{
    static const FAssetCategoryPath Categories[] = {
        FAssetCategoryPath(LOCTEXT("TerrainCategory", "Terrain"))
    };
    return Categories;
}

EAssetCommandResult UAssetDefinition_TerrainDesignerGraph::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
    for (UTerrainDesignerGraphAsset* Asset : OpenArgs.LoadObjects<UTerrainDesignerGraphAsset>())
    {
        if (!Asset || !Asset->Graph)
        {
            continue;
        }

        TSharedRef<FTerrainDesignerAssetEditorToolkit> Editor =
            MakeShared<FTerrainDesignerAssetEditorToolkit>();
        Editor->InitTerrainEditor(OpenArgs.GetToolkitMode(), OpenArgs.ToolkitHost, Asset);
    }
    return EAssetCommandResult::Handled;
}

#undef LOCTEXT_NAMESPACE
