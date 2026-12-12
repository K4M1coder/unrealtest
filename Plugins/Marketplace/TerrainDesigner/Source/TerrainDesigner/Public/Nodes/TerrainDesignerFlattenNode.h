// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerAdjustNodes.h"
#include "TerrainDesignerFlattenNode.generated.h"

UENUM()
enum class ETerrainFlattenTarget : uint8
{
    // Each separate area flattens to its own mean height (follows the terrain).
    AreaAverage UMETA(DisplayName = "Area Average"),
    // Every area flattens to Target Height.
    Fixed       UMETA(DisplayName = "Fixed Height")
};

// Flattens the areas of a mask (Shape, Level Spline, painted mask...) into
// level ground with soft edges: village sites, camps, boss arenas.
UCLASS(meta = (DisplayName = "Flatten Area",
    ToolTip = "Smoothly levels the areas of a mask (villages, camps, arenas)."))
class TERRAINDESIGNER_API UTerrainDesignerFlattenNode : public UTerrainDesignerAdjustNodeBase
{
    GENERATED_BODY()

public:
    static const FName AreaPinName;

    UPROPERTY(EditAnywhere, Category = "Flatten")
    ETerrainFlattenTarget Target = ETerrainFlattenTarget::AreaAverage;

    // Height above 0 in meters (Fixed Height mode).
    UPROPERTY(EditAnywhere, Category = "Flatten", meta = (DisplayName = "Target Height (m)", UIMin = "0.0", UIMax = "5000.0",
        EditCondition = "Target == ETerrainFlattenTarget::Fixed"))
    float TargetHeightMeters = 100.0f;

    // Width of the soft transition at the area border.
    UPROPERTY(EditAnywhere, Category = "Flatten", meta = (DisplayName = "Falloff (m)", ClampMin = "0.0", UIMax = "500.0"))
    float FalloffMeters = 40.0f;

    // 1 = perfectly flat, lower values only soften the area.
    UPROPERTY(EditAnywhere, Category = "Flatten", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Strength = 1.0f;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), { AreaPinName, false, true } };
    }

    // Out + the final flatten weight (use it as a no-spawn mask for PCG).
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(AreaPinName) };
    }
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const override { return 0; }

    virtual FText GetMenuCategory() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
