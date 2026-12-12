// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerAdjustNodes.h"
#include "TerrainDesignerFilterNodes.generated.h"

UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerFilterNodeBase : public UTerrainDesignerModifierNodeBase
{
    GENERATED_BODY()

public:
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.2f, 0.65f, 0.65f); }
};

// Blur
UCLASS(meta = (DisplayName = "Blur"))
class TERRAINDESIGNER_API UTerrainDesignerBlurNode : public UTerrainDesignerFilterNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Blur", meta = (DisplayName = "Radius (m)", ClampMin = "0.0", ClampMax = "5000.0"))
    float RadiusMeters = 50.0f;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Terrace
UCLASS(meta = (DisplayName = "Terrace"))
class TERRAINDESIGNER_API UTerrainDesignerTerraceNode : public UTerrainDesignerFilterNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Terrace", meta = (ClampMin = "2", ClampMax = "128"))
    int32 Steps = 8;

    // 1 = evenly spaced steps, lower = randomized spacing.
    UPROPERTY(EditAnywhere, Category = "Terrace", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Uniformity = 1.0f;

    // Edge sharpness of each step.
    UPROPERTY(EditAnywhere, Category = "Terrace", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Shape = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Terrace", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Intensity = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Terrace", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Warp
UCLASS(meta = (DisplayName = "Warp"))
class TERRAINDESIGNER_API UTerrainDesignerWarpNode : public UTerrainDesignerFilterNodeBase
{
    GENERATED_BODY()

public:
    // Maximum displacement in meters.
    UPROPERTY(EditAnywhere, Category = "Warp", meta = (DisplayName = "Strength (m)", ClampMin = "0.0", UIMax = "2000.0"))
    float StrengthMeters = 80.0f;

    // Feature size of the warp noise in meters.
    UPROPERTY(EditAnywhere, Category = "Warp", meta = (DisplayName = "Scale (m)", ClampMin = "1.0", UIMin = "10.0", UIMax = "20000.0"))
    float ScaleMeters = 1200.0f;

    // Legacy relative parameters (UnitsVersion 0).
    UPROPERTY()
    float Strength = 0.2f;
    UPROPERTY()
    float Scale = 0.3f;

    UPROPERTY(EditAnywhere, Category = "Warp", meta = (ClampMin = "1", ClampMax = "10"))
    int32 Octaves = 4;

    UPROPERTY(EditAnywhere, Category = "Warp", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

protected:
    virtual void MigrateRelativeUnitsToMeters(float TerrainScaleMeters) override;
};
