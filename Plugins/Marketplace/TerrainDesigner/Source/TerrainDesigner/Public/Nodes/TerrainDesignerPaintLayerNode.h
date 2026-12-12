// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerPaintLayerNode.generated.h"

class ULandscapeLayerInfoObject;

// Writes a mask into a Landscape paint (weight) layer on "Create / Update Landscape".
//
// Layers are stacked by Order like painting: the lowest Order is the base
// layer and covers everything; each following layer paints over the ones
// below with its mask. The resulting weights always add up to 100%, which is
// what weight-blended Landscape materials expect.
UCLASS(meta = (DisplayName = "Paint Layer",
    ToolTip = "Sends a mask to a Landscape paint layer (grass, rock, sand...). Name must match the layer in the Landscape Material."))
class TERRAINDESIGNER_API UTerrainDesignerPaintLayerNode : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    // Layer name as used in the Landscape Material (Layer Blend node).
    UPROPERTY(EditAnywhere, Category = "Paint Layer")
    FName LayerName = TEXT("Grass");

    // Stacking order: lowest = base layer (fills everywhere), higher paints on top.
    UPROPERTY(EditAnywhere, Category = "Paint Layer", meta = (ClampMin = "0", ClampMax = "64"))
    int32 Order = 0;

    // On: stacks with the other weight-blended layers (Grass / Rock / Snow, weights sum to 100 %).
    // Off: written as-is and not weight-blended: density layers read by PCG
    // (TreeDensity, RockOutcrop, ...) that must not steal weight from the material layers.
    UPROPERTY(EditAnywhere, Category = "Paint Layer")
    bool bWeightBlended = true;

    // Layer Info asset. Created automatically next to the graph asset when empty.
    UPROPERTY(EditAnywhere, Category = "Paint Layer")
    TObjectPtr<ULandscapeLayerInfoObject> LayerInfo = nullptr;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override { return { TerrainPins::Mask() }; }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return {}; }
    virtual int32 GetNumOpOutputs() const override { return 1; }
    virtual bool IsMaskOutput(int32 OutputIndex) const override { return true; }

    virtual FText GetTerrainNodeTitle() const override;
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.75f, 0.55f, 0.2f); }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
