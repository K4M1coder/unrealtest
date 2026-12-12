// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerLandformNodes.generated.h"

// World-scale landform generators. All sizes and positions are in meters,
// positions relative to the terrain center (+X right / east, +Y down / south
// in the 2D view), so they keep their size when the terrain grows.
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerLandformNodeBase : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.35f, 0.6f, 0.3f); }
};

// ---------------------------------------------------------------------------
// Landmass: the base of a whole map (continent, island, or framed region).
// ---------------------------------------------------------------------------

UENUM()
enum class ETerrainLandmassEdge : uint8
{
    // Noise continues to the map border.
    None,
    // Land fades into lowland at the border (keeps valleys from cutting into the edge).
    Lowered    UMETA(DisplayName = "Lowered Edges"),
    // Land surrounded by sea (height 0) on every side.
    Island
};

UCLASS(meta = (DisplayName = "Landmass",
    ToolTip = "Base shape of the whole map: continent, island or framed region with lowlands and uplands."))
class TERRAINDESIGNER_API UTerrainDesignerLandmassNode : public UTerrainDesignerLandformNodeBase
{
    GENERATED_BODY()

public:
    static const FName LandPinName;

    // Size of the large land features (bays, peninsulas, uplands).
    UPROPERTY(EditAnywhere, Category = "Landmass", meta = (DisplayName = "Feature Size (m)", ClampMin = "10.0", UIMin = "200.0", UIMax = "20000.0"))
    float FeatureSizeMeters = 3000.0f;

    // How much of the map is land (vs. lowland / sea).
    UPROPERTY(EditAnywhere, Category = "Landmass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Coverage = 0.6f;

    UPROPERTY(EditAnywhere, Category = "Landmass")
    ETerrainLandmassEdge Edge = ETerrainLandmassEdge::Lowered;

    // Width of the border falloff for Lowered / Island.
    UPROPERTY(EditAnywhere, Category = "Landmass", meta = (DisplayName = "Edge Falloff (m)", ClampMin = "0.0", UIMax = "5000.0"))
    float EdgeFalloffMeters = 800.0f;

    // Height of the highest uplands (fraction of terrain height).
    UPROPERTY(EditAnywhere, Category = "Landmass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 0.35f;

    // Coastline / upland irregularity.
    UPROPERTY(EditAnywhere, Category = "Landmass", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Roughness = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Landmass", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(LandPinName) };
    }
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const override { return 0; }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// ---------------------------------------------------------------------------
// Mountain Range: a chain of peaks along a ridge line.
// ---------------------------------------------------------------------------

UCLASS(meta = (DisplayName = "Mountain Range",
    ToolTip = "Chain of peaks and side ridges along a line from Start to End."))
class TERRAINDESIGNER_API UTerrainDesignerMountainRangeNode : public UTerrainDesignerLandformNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (DisplayName = "Start (m)"))
    FVector2D StartMeters = FVector2D(-1500.0, 600.0);

    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (DisplayName = "End (m)"))
    FVector2D EndMeters = FVector2D(1500.0, -600.0);

    // Total width of the range (foothill to foothill).
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (DisplayName = "Width (m)", ClampMin = "10.0", UIMax = "10000.0"))
    float WidthMeters = 1400.0f;

    // Height of the highest peaks (fraction of terrain height).
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 0.8f;

    // Average distance between major peaks along the ridge.
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (DisplayName = "Peak Spacing (m)", ClampMin = "10.0", UIMax = "5000.0"))
    float PeakSpacingMeters = 700.0f;

    // How much peak heights vary along the ridge.
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float PeakVariation = 0.5f;

    // Sideways wander of the ridge line.
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (DisplayName = "Meander (m)", ClampMin = "0.0", UIMax = "3000.0"))
    float MeanderMeters = 400.0f;

    // 0 = sharp alpine crests, 1 = old rounded range.
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Smoothness = 0.5f;

    // Shortest noise wavelength in meters: finer detail is left to erosion.
    // Octaves fade out between 2x and 1x this size (and never below 2 pixels).
    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (DisplayName = "Detail Scale (m)", ClampMin = "1.0", UIMax = "200.0"))
    float DetailScaleMeters = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Mountain Range", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    // Follow a spline from the level instead of Start / End (first Spline Component of the actor).
    UPROPERTY(EditAnywhere, Category = "Path")
    TSoftObjectPtr<AActor> PathSpline;

    virtual bool DependsOnLevelObject(const UObject* Object) const override;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// ---------------------------------------------------------------------------
// Hills: rolling hill field.
// ---------------------------------------------------------------------------

UCLASS(meta = (DisplayName = "Hills", ToolTip = "Field of rolling, rounded hills."))
class TERRAINDESIGNER_API UTerrainDesignerHillsNode : public UTerrainDesignerLandformNodeBase
{
    GENERATED_BODY()

public:
    // Typical hill diameter.
    UPROPERTY(EditAnywhere, Category = "Hills", meta = (DisplayName = "Size (m)", ClampMin = "10.0", UIMin = "50.0", UIMax = "5000.0"))
    float SizeMeters = 500.0f;

    UPROPERTY(EditAnywhere, Category = "Hills", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 0.12f;

    // 0 = isolated hills on flat ground, 1 = hills everywhere.
    UPROPERTY(EditAnywhere, Category = "Hills", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Density = 0.6f;

    // Small bumps on top of the hills.
    UPROPERTY(EditAnywhere, Category = "Hills", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Detail = 0.3f;

    // Shortest noise wavelength in meters: finer detail is left to erosion.
    // Octaves fade out between 2x and 1x this size (and never below 2 pixels).
    UPROPERTY(EditAnywhere, Category = "Hills", meta = (DisplayName = "Detail Scale (m)", ClampMin = "1.0", UIMax = "200.0"))
    float DetailScaleMeters = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Hills", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// ---------------------------------------------------------------------------
// Plateau: flat-topped uplands / mesas with cliffs.
// ---------------------------------------------------------------------------

UCLASS(meta = (DisplayName = "Plateau", ToolTip = "Flat-topped uplands and mesas with cliff edges, optionally in tiers."))
class TERRAINDESIGNER_API UTerrainDesignerPlateauNode : public UTerrainDesignerLandformNodeBase
{
    GENERATED_BODY()

public:
    // Size of the plateau shapes.
    UPROPERTY(EditAnywhere, Category = "Plateau", meta = (DisplayName = "Size (m)", ClampMin = "10.0", UIMin = "100.0", UIMax = "10000.0"))
    float SizeMeters = 1500.0f;

    UPROPERTY(EditAnywhere, Category = "Plateau", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 0.3f;

    // How much of the map the plateaus cover.
    UPROPERTY(EditAnywhere, Category = "Plateau", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Coverage = 0.35f;

    // Width of the cliff band between top and base.
    UPROPERTY(EditAnywhere, Category = "Plateau", meta = (DisplayName = "Cliff Width (m)", ClampMin = "1.0", UIMax = "1000.0"))
    float CliffWidthMeters = 60.0f;

    // Number of stacked tiers (1 = single mesa).
    UPROPERTY(EditAnywhere, Category = "Plateau", meta = (ClampMin = "1", ClampMax = "6"))
    int32 Tiers = 1;

    UPROPERTY(EditAnywhere, Category = "Plateau", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// ---------------------------------------------------------------------------
// Valley: carves a winding valley or canyon into the input terrain.
// ---------------------------------------------------------------------------

UENUM()
enum class ETerrainValleyShape : uint8
{
    // River valley with sloping sides.
    VShaped  UMETA(DisplayName = "V (River Valley)"),
    // Wide flat floor with steep sides.
    UShaped  UMETA(DisplayName = "U (Glacial Valley)"),
    // Narrow floor and near-vertical walls.
    Canyon
};

UCLASS(meta = (DisplayName = "Valley", ToolTip = "Carves a winding valley, glacial trough or canyon from Start to End."))
class TERRAINDESIGNER_API UTerrainDesignerValleyNode : public UTerrainDesignerLandformNodeBase
{
    GENERATED_BODY()

public:
    static const FName FloorPinName;

    UPROPERTY(EditAnywhere, Category = "Valley")
    ETerrainValleyShape Shape = ETerrainValleyShape::VShaped;

    UPROPERTY(EditAnywhere, Category = "Valley", meta = (DisplayName = "Start (m)"))
    FVector2D StartMeters = FVector2D(-1800.0, -1200.0);

    UPROPERTY(EditAnywhere, Category = "Valley", meta = (DisplayName = "End (m)"))
    FVector2D EndMeters = FVector2D(1800.0, 1200.0);

    // Width from rim to rim.
    UPROPERTY(EditAnywhere, Category = "Valley", meta = (DisplayName = "Width (m)", ClampMin = "5.0", UIMax = "5000.0"))
    float WidthMeters = 600.0f;

    // Depth below the surrounding terrain.
    UPROPERTY(EditAnywhere, Category = "Valley", meta = (DisplayName = "Depth (m)", ClampMin = "0.0", UIMax = "1000.0"))
    float DepthMeters = 60.0f;

    UPROPERTY(EditAnywhere, Category = "Valley", meta = (DisplayName = "Meander (m)", ClampMin = "0.0", UIMax = "3000.0"))
    float MeanderMeters = 300.0f;

    // Floor height falls from Start to End by this much, so water flows downstream.
    UPROPERTY(EditAnywhere, Category = "Valley", meta = (DisplayName = "Floor Drop (m)", ClampMin = "0.0", UIMax = "500.0"))
    float FloorDropMeters = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Valley", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), TerrainPins::Mask() };
    }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(FloorPinName) };
    }
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const override { return 0; }
    // Follow a spline from the level instead of Start / End (first Spline Component of the actor).
    UPROPERTY(EditAnywhere, Category = "Path")
    TSoftObjectPtr<AActor> PathSpline;

    virtual bool DependsOnLevelObject(const UObject* Object) const override;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
