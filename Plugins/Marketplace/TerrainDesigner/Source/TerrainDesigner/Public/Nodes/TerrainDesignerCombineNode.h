// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerCombineNode.generated.h"

// Combine blend modes.
UENUM()
enum class ETerrainCombineMode : uint8
{
    Blend,
    Add,
    Screen,
    Subtract,
    Difference,
    Multiply,
    Divide,
    Max,
    Min,
    HardLight   UMETA(DisplayName = "Hard Light"),
    SoftLight   UMETA(DisplayName = "Soft Light")
};

UENUM()
enum class ETerrainPostProcess : uint8
{
    None,
    Clamp,
    Normalize
};

// Combine. Final = lerp(Input, lerp(Input, Mode(Input, Input2), Ratio), Mask)
UCLASS(meta = (DisplayName = "Combine"))
class TERRAINDESIGNER_API UTerrainDesignerCombineNode : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    static const FName Input2PinName;

    UPROPERTY(EditAnywhere, Category = "Combine")
    ETerrainCombineMode Mode = ETerrainCombineMode::Blend;

    UPROPERTY(EditAnywhere, Category = "Combine", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Ratio = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Combine")
    ETerrainPostProcess Clamp = ETerrainPostProcess::Clamp;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), TerrainPins::In(Input2PinName), TerrainPins::Mask() };
    }

    virtual FText GetMenuCategory() const override;
    virtual FText GetTerrainNodeTitle() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.55f, 0.35f, 0.75f); }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
