// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "Hydrology/TerrainHydrology.h"
#include "TerrainDesignerWaterNodes.generated.h"

// Base for water nodes: In + optional Mask, terrain output first, masks after.
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerWaterNodeBase : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), TerrainPins::Mask() };
    }
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.15f, 0.45f, 0.9f); }

    // Water masks are draped over the node's own terrain output.
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const override { return 0; }

    // Rivers / Lakes / Sea all expose their water mask as output 1.
    virtual int32 GetWaterOutputIndex() const override { return 1; }
};

// FlowMap (Data). Upstream drainage area as a 0..1 mask.
// Mask input = precipitation (where rain falls).
UCLASS(meta = (DisplayName = "FlowMap"))
class TERRAINDESIGNER_API UTerrainDesignerFlowMapNode : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    // Higher values reveal smaller tributaries.
    UPROPERTY(EditAnywhere, Category = "FlowMap", meta = (ClampMin = "0.1", ClampMax = "4.0"))
    float Intensity = 1.0f;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), TerrainPins::Optional(TEXT("Precipitation")) };
    }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return { TerrainPins::MaskOut(OutputPinName) }; }
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.5f, 0.5f, 0.5f); }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Rivers. Carves channels along the drainage network.
// Mask input = headwaters (where rivers may originate).
UCLASS(meta = (DisplayName = "Rivers"))
class TERRAINDESIGNER_API UTerrainDesignerRiversNode : public UTerrainDesignerWaterNodeBase
{
    GENERATED_BODY()

public:
    static const FName RiversPinName;
    static const FName DepthPinName;

    // Amount of water: higher = more and longer rivers.
    UPROPERTY(EditAnywhere, Category = "Rivers", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Water = 0.5f;

    // Width of the smallest river; larger rivers widen up to 4x.
    UPROPERTY(EditAnywhere, Category = "Rivers", meta = (DisplayName = "Width (m)", ClampMin = "1.0", ClampMax = "2000.0"))
    float WidthMeters = 40.0f;

    UPROPERTY(EditAnywhere, Category = "Rivers", meta = (DisplayName = "Depth (m)", ClampMin = "0.0", ClampMax = "500.0"))
    float DepthMeters = 8.0f;

    // Valley around each river: 0 = narrow, steep banks; 1 = wide, gentle valley.
    // Valley width grows with the river.
    UPROPERTY(EditAnywhere, Category = "Rivers", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float RiverValley = 0.5f;

    // Sideways loops on flat ground (steep reaches stay straight).
    UPROPERTY(EditAnywhere, Category = "Rivers", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Meander = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Rivers", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), TerrainPins::Optional(TEXT("Headwaters")) };
    }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(RiversPinName), TerrainPins::MaskOut(DepthPinName) };
    }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

    // Parameters of the river network (shared with the UE Water export).
    TerrainHydrology::FRiverParams MakeRiverParams() const;
};

// Lakes. Finds closed depressions and fills them with water.
UCLASS(meta = (DisplayName = "Lakes"))
class TERRAINDESIGNER_API UTerrainDesignerLakesNode : public UTerrainDesignerWaterNodeBase
{
    GENERATED_BODY()

public:
    static const FName WaterPinName;
    static const FName DepthPinName;
    static const FName ShorePinName;

    // Depressions shallower than this are ignored.
    UPROPERTY(EditAnywhere, Category = "Lakes", meta = (DisplayName = "Min Depth (m)", ClampMin = "0.0", ClampMax = "500.0"))
    float MinDepthMeters = 1.0f;

    // Lakes smaller than this surface are removed.
    UPROPERTY(EditAnywhere, Category = "Lakes", meta = (DisplayName = "Min Area (m2)", ClampMin = "0.0", ClampMax = "10000000.0"))
    float MinAreaM2 = 20000.0f;

    UPROPERTY(EditAnywhere, Category = "Lakes", meta = (DisplayName = "Shore Width (m)", ClampMin = "1.0", ClampMax = "2000.0"))
    float ShoreWidthMeters = 50.0f;

    // Output the flat water surface instead of the lake bed.
    UPROPERTY(EditAnywhere, Category = "Lakes")
    bool bFillWithWater = false;

    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(WaterPinName),
                 TerrainPins::MaskOut(DepthPinName), TerrainPins::MaskOut(ShorePinName) };
    }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Sea. Floods everything below a level and shapes the coast.
UCLASS(meta = (DisplayName = "Sea"))
class TERRAINDESIGNER_API UTerrainDesignerSeaNode : public UTerrainDesignerWaterNodeBase
{
    GENERATED_BODY()

public:
    static const FName WaterPinName;
    static const FName ShorePinName;
    static const FName DepthPinName;

    // Sea level as a fraction of the terrain height.
    UPROPERTY(EditAnywhere, Category = "Sea", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Level = 0.2f;

    UPROPERTY(EditAnywhere, Category = "Sea", meta = (DisplayName = "Shore Width (m)", ClampMin = "1.0", ClampMax = "5000.0"))
    float ShoreWidthMeters = 100.0f;

    // Flattens land near the waterline into beaches.
    UPROPERTY(EditAnywhere, Category = "Sea", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float CoastalErosion = 0.3f;

    // Only connected to the map edge (ocean) instead of every low area.
    UPROPERTY(EditAnywhere, Category = "Sea")
    bool bOnlyConnectedToEdge = true;

    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(WaterPinName),
                 TerrainPins::MaskOut(ShorePinName), TerrainPins::MaskOut(DepthPinName) };
    }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
