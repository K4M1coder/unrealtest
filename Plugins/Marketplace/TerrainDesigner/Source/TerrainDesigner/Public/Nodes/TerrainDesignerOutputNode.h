// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "Nodes/TerrainDesignerCombineNode.h"
#include "TerrainDesignerOutputNode.generated.h"

// Final heightfield of the graph. Exactly one per graph.
UCLASS(meta = (DisplayName = "Landscape Output"))
class TERRAINDESIGNER_API UTerrainDesignerOutputNode : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    // Kept as "Height" for compatibility with graphs saved before the refactor.
    static const FName HeightPinName;

    UPROPERTY(EditAnywhere, Category = "Output")
    ETerrainPostProcess PostProcess = ETerrainPostProcess::Clamp;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override { return { TerrainPins::In(HeightPinName) }; }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return {}; }
    virtual int32 GetNumOpOutputs() const override { return 1; }

    virtual FText GetTerrainNodeTitle() const override;
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.25f, 0.65f, 0.35f); }
    virtual bool CanUserDeleteNode() const override { return false; }
    virtual bool CanDuplicateNode() const override { return false; }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
