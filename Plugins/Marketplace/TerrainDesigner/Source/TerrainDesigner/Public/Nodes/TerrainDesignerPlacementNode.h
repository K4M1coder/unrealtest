// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerDataNodes.h"
#include "TerrainDesignerPlacementNode.generated.h"

// Ready-made scatter masks for PCG / foliage from the final terrain and the
// erosion / water data. Feed the outputs into Paint Layer nodes with
// "Weight Blended" off (read by PCG as landscape layer weights) or into Mask
// Export nodes (texture assets).
//   TreeDensity  = gentle slope x height band x not in the main flow lines x not water x variation
//   RockOutcrop  = steep slope x wear
//   OreSpots     = medium slope x deposits (or wear) x height band x sparse Voronoi islands
//   GrassDensity = gentle slope x (1 - 0.5 x trees) x not water
//   NoSpawn      = water + Exclude input (river bed, Flatten Area, ...)
UCLASS(meta = (DisplayName = "Placement Masks",
    ToolTip = "Tree / rock / ore / grass density and no-spawn masks for PCG scattering."))
class TERRAINDESIGNER_API UTerrainDesignerPlacementNode : public UTerrainDesignerDataNodeBase
{
    GENERATED_BODY()

public:
    static const FName FlowPinName;
    static const FName WearPinName;
    static const FName DepositsPinName;
    static const FName WaterPinName;
    static const FName ExcludePinName; // input: extra no-spawn areas
    static const FName NoSpawnPinName; // output
    static const FName TreePinName;
    static const FName RockPinName;
    static const FName OrePinName;
    static const FName GrassPinName;

    // ---- Trees ----
    UPROPERTY(EditAnywhere, Category = "Trees", meta = (DisplayName = "Max Slope (deg)", ClampMin = "0.0", ClampMax = "90.0"))
    float TreeMaxSlope = 30.0f;

    // Height band relative to the terrain's lowest..highest point (0..1).
    UPROPERTY(EditAnywhere, Category = "Trees", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TreeMinHeight = 0.05f;

    UPROPERTY(EditAnywhere, Category = "Trees", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TreeMaxHeight = 0.7f;

    // Share of the area with the most water flow kept free of trees (stream beds).
    UPROPERTY(EditAnywhere, Category = "Trees", meta = (DisplayName = "Flow Exclusion (%)", ClampMin = "0.0", ClampMax = "50.0"))
    float TreeFlowExclusionPercent = 5.0f;

    // Forest / clearing pattern: 0 = uniform, 1 = strong patches.
    UPROPERTY(EditAnywhere, Category = "Trees", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float TreeVariation = 0.6f;

    UPROPERTY(EditAnywhere, Category = "Trees", meta = (DisplayName = "Variation Scale (m)", ClampMin = "10.0", UIMax = "5000.0"))
    float TreeVariationScaleMeters = 400.0f;

    // ---- Rocks ----
    UPROPERTY(EditAnywhere, Category = "Rocks", meta = (DisplayName = "Min Slope (deg)", ClampMin = "0.0", ClampMax = "90.0"))
    float RockMinSlope = 35.0f;

    // ---- Ore ----
    UPROPERTY(EditAnywhere, Category = "Ore", meta = (DisplayName = "Min Slope (deg)", ClampMin = "0.0", ClampMax = "90.0"))
    float OreMinSlope = 25.0f;

    UPROPERTY(EditAnywhere, Category = "Ore", meta = (DisplayName = "Max Slope (deg)", ClampMin = "0.0", ClampMax = "90.0"))
    float OreMaxSlope = 50.0f;

    UPROPERTY(EditAnywhere, Category = "Ore", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float OreMinHeight = 0.1f;

    UPROPERTY(EditAnywhere, Category = "Ore", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float OreMaxHeight = 0.85f;

    // Typical distance between ore deposits.
    UPROPERTY(EditAnywhere, Category = "Ore", meta = (DisplayName = "Spacing (m)", ClampMin = "20.0", UIMax = "2000.0"))
    float OreSpacingMeters = 250.0f;

    // Radius of one deposit.
    UPROPERTY(EditAnywhere, Category = "Ore", meta = (DisplayName = "Spot Radius (m)", ClampMin = "1.0", UIMax = "200.0"))
    float OreSpotRadiusMeters = 25.0f;

    // Share of the Voronoi cells that hold a deposit.
    UPROPERTY(EditAnywhere, Category = "Ore", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float OreCellChance = 0.35f;

    // ---- Grass ----
    UPROPERTY(EditAnywhere, Category = "Grass", meta = (DisplayName = "Max Slope (deg)", ClampMin = "0.0", ClampMax = "90.0"))
    float GrassMaxSlope = 25.0f;

    // Soft band (degrees) around every slope limit.
    UPROPERTY(EditAnywhere, Category = "Placement", meta = (DisplayName = "Slope Falloff (deg)", ClampMin = "0.0", ClampMax = "20.0"))
    float SlopeFalloff = 3.0f;

    UPROPERTY(EditAnywhere, Category = "Placement", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), { FlowPinName, true, true }, { WearPinName, true, true },
                 { DepositsPinName, true, true }, { WaterPinName, true, true }, { ExcludePinName, true, true } };
    }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::MaskOut(TreePinName), TerrainPins::MaskOut(RockPinName), TerrainPins::MaskOut(OrePinName),
                 TerrainPins::MaskOut(GrassPinName), TerrainPins::MaskOut(NoSpawnPinName) };
    }

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
