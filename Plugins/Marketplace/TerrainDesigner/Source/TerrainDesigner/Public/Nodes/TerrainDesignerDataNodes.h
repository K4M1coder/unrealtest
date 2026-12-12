// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerDataNodes.generated.h"

// Base for selectors that turn a heightfield into a 0..1 mask.
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerDataNodeBase : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual TArray<FTerrainPinDesc> GetInputPins() const override { return { TerrainPins::In(InputPinName) }; }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return { TerrainPins::MaskOut(OutputPinName) }; }
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.5f, 0.5f, 0.5f); }
};

// Height (selector)
UCLASS(meta = (DisplayName = "Height Selector"))
class TERRAINDESIGNER_API UTerrainDesignerHeightSelectorNode : public UTerrainDesignerDataNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Height", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Min = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Height", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Max = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Height", meta = (ClampMin = "0.0", ClampMax = "0.5"))
    float Falloff = 0.05f;

    // Range is relative to the input's own min/max (default) instead of absolute 0..1.
    UPROPERTY(EditAnywhere, Category = "Height")
    bool bRelative = true;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Slope (selector)
UCLASS(meta = (DisplayName = "Slope Selector"))
class TERRAINDESIGNER_API UTerrainDesignerSlopeSelectorNode : public UTerrainDesignerDataNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Slope", meta = (DisplayName = "Min Angle", ClampMin = "0.0", ClampMax = "90.0"))
    float MinAngle = 30.0f;

    UPROPERTY(EditAnywhere, Category = "Slope", meta = (DisplayName = "Max Angle", ClampMin = "0.0", ClampMax = "90.0"))
    float MaxAngle = 90.0f;

    UPROPERTY(EditAnywhere, Category = "Slope", meta = (DisplayName = "Falloff (deg)", ClampMin = "0.0", ClampMax = "45.0"))
    float Falloff = 5.0f;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

UENUM()
enum class ETerrainCurvatureType : uint8
{
    Convex,
    Concave,
    Both
};

// Curvature
UCLASS(meta = (DisplayName = "Curvature"))
class TERRAINDESIGNER_API UTerrainDesignerCurvatureNode : public UTerrainDesignerDataNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Curvature")
    ETerrainCurvatureType Type = ETerrainCurvatureType::Convex;

    // Size of the features measured.
    UPROPERTY(EditAnywhere, Category = "Curvature", meta = (DisplayName = "Radius (m)", ClampMin = "1.0", ClampMax = "5000.0"))
    float RadiusMeters = 50.0f;

    UPROPERTY(EditAnywhere, Category = "Curvature", meta = (ClampMin = "0.01", ClampMax = "100.0"))
    float Sensitivity = 1.0f;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
