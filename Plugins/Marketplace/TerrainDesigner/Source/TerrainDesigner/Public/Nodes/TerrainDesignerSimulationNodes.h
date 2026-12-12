// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerAdjustNodes.h"
#include "TerrainDesignerSimulationNodes.generated.h"

UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerSimulationNodeBase : public UTerrainDesignerModifierNodeBase
{
    GENERATED_BODY()

public:
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.8f, 0.35f, 0.25f); }
};

// Erosion2 (droplet-based hydraulic erosion approximation).
UCLASS(meta = (DisplayName = "Erosion"))
class TERRAINDESIGNER_API UTerrainDesignerErosionNode : public UTerrainDesignerSimulationNodeBase
{
    GENERATED_BODY()

public:
    static const FName FlowPinName;
    static const FName WearPinName;
    static const FName DepositsPinName;

    // How long the simulation runs (droplet count).
    UPROPERTY(EditAnywhere, Category = "Erosion", meta = (ClampMin = "0.01", ClampMax = "1.0"))
    float Duration = 0.2f;

    // How aggressively water cuts into the terrain.
    UPROPERTY(EditAnywhere, Category = "Erosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Downcutting = 0.3f;

    // Width of the largest gullies / ridges the droplets carve, in meters.
    // The simulation runs on a world-space grid (cell = Feature Scale / 4)
    // that does not depend on the output resolution, so preview and build match.
    UPROPERTY(EditAnywhere, Category = "Erosion", meta = (DisplayName = "Feature Scale (m)", ClampMin = "5.0", ClampMax = "200.0"))
    float FeatureScale = 30.0f;

    // Legacy brush size (graphs saved before Feature Scale). Migrated in PostLoad; 0 = none.
    UPROPERTY()
    float ErosionScale = 0.0f;

    // Fraction of sediment carried away instead of deposited.
    UPROPERTY(EditAnywhere, Category = "Sediments", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SuspendedLoad = 0.5f;

    // How much sediment water can carry.
    UPROPERTY(EditAnywhere, Category = "Sediments", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float BedLoad = 0.5f;

    // How quickly heavy sediment settles.
    UPROPERTY(EditAnywhere, Category = "Sediments", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float CoarseSediments = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Erosion", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(FlowPinName),
                 TerrainPins::MaskOut(WearPinName), TerrainPins::MaskOut(DepositsPinName) };
    }

    // Masks are draped over the eroded result.
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const override { return 0; }

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
    virtual void PostLoad() override;
};

// Thermal (talus-angle weathering).
UCLASS(meta = (DisplayName = "Thermal"))
class TERRAINDESIGNER_API UTerrainDesignerThermalNode : public UTerrainDesignerSimulationNodeBase
{
    GENERATED_BODY()

public:
    // Material on slopes steeper than this angle slides down.
    UPROPERTY(EditAnywhere, Category = "Thermal", meta = (DisplayName = "Talus Angle", ClampMin = "1.0", ClampMax = "89.0"))
    float TalusAngle = 35.0f;

    UPROPERTY(EditAnywhere, Category = "Thermal", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Strength = 0.5f;

    // Iterations at 513 resolution; scaled with resolution.
    UPROPERTY(EditAnywhere, Category = "Thermal", meta = (ClampMin = "1", ClampMax = "500"))
    int32 Iterations = 40;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
