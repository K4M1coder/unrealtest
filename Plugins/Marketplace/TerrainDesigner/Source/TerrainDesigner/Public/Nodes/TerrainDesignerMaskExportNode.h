// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerMaskExportNode.generated.h"

// Names a mask for export (Export > Files / Mask Textures) without painting it
// on the landscape: tree / rock / grass density for PCG or foliage, wetness for materials...
UCLASS(meta = (DisplayName = "Mask Export",
    ToolTip = "Exports a mask as a PNG / texture asset (e.g. tree density for PCG). Not painted on the landscape."))
class TERRAINDESIGNER_API UTerrainDesignerMaskExportNode : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Export")
    // Fixed asset name: T_<Graph>_<ExportName> in <Graph>_Masks (PCG graphs can rely on it).
    FString ExportName = TEXT("TreeDensity");

    // 16-bit grayscale (G16) instead of 8-bit: smoother density gradients.
    UPROPERTY(EditAnywhere, Category = "Export", meta = (DisplayName = "16-bit"))
    bool b16Bit = false;

    // Generate mips (non power-of-two sizes are stretched to the next power of two).
    UPROPERTY(EditAnywhere, Category = "Export")
    bool bGenerateMips = false;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override { return { TerrainPins::Mask() }; }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return {}; }
    virtual int32 GetNumOpOutputs() const override { return 1; }
    virtual bool IsMaskOutput(int32 OutputIndex) const override { return true; }

    virtual FText GetTerrainNodeTitle() const override;
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.75f, 0.55f, 0.2f); }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
