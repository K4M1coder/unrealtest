// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

// Editor module. Asset editing lives in FTerrainDesignerAssetEditorToolkit;
// Content Browser integration in UAssetDefinition_TerrainDesignerGraph.
class FTerrainDesignerModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

private:
    void RegisterMenus();
    void OpenTerrainGraphPicker();

    TSharedPtr<struct FGraphPanelNodeFactory> GraphNodeFactory;
};
