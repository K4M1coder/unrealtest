// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerPrimitiveNodes.generated.h"

// Base for generator nodes (no inputs).
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerPrimitiveNodeBase : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.25f, 0.45f, 0.85f); }
};

// ---------------------------------------------------------------------------
// Mountain (Primitives)
// ---------------------------------------------------------------------------

UENUM()
enum class ETerrainMountainStyle : uint8
{
    Basic,
    Eroded,
    Old,
    Alpine,
    Strata
};

UENUM()
enum class ETerrainMountainBulk : uint8
{
    Low,
    Medium,
    High
};

UCLASS(meta = (DisplayName = "Mountain"))
class TERRAINDESIGNER_API UTerrainDesignerMountainNode : public UTerrainDesignerPrimitiveNodeBase
{
    GENERATED_BODY()

public:
    // Footprint diameter in meters. Independent of the terrain size, so a
    // bigger terrain gives more world, not a bigger mountain.
    UPROPERTY(EditAnywhere, Category = "Mountain", meta = (DisplayName = "Size (m)", ClampMin = "10.0", UIMin = "100.0", UIMax = "20000.0"))
    float SizeMeters = 4000.0f;

    // Peak height as a fraction of the Terrain Definition height.
    UPROPERTY(EditAnywhere, Category = "Mountain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 0.75f;

    UPROPERTY(EditAnywhere, Category = "Mountain")
    ETerrainMountainStyle Style = ETerrainMountainStyle::Basic;

    UPROPERTY(EditAnywhere, Category = "Mountain")
    ETerrainMountainBulk Bulk = ETerrainMountainBulk::Medium;

    UPROPERTY(EditAnywhere, Category = "Mountain")
    bool bReduceDetails = false;

    // Rounds ridges and damps fine detail for broad, smooth forms.
    // 0 = sharp and craggy, 1 = very rounded.
    UPROPERTY(EditAnywhere, Category = "Mountain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Smoothness = 0.6f;

    // Shortest noise wavelength in meters: finer detail is left to erosion.
    // Octaves fade out between 2x and 1x this size (and never below 2 pixels).
    UPROPERTY(EditAnywhere, Category = "Mountain", meta = (DisplayName = "Detail Scale (m)", ClampMin = "1.0", UIMax = "200.0"))
    float DetailScaleMeters = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Mountain", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    // Center offset from the terrain center, in meters (+X right, +Y down in the 2D view).
    UPROPERTY(EditAnywhere, Category = "Mountain", meta = (DisplayName = "Position (m)"))
    FVector2D PositionMeters = FVector2D::ZeroVector;

    // Legacy relative parameters (UnitsVersion 0), only read by the migration.
    UPROPERTY()
    float Scale = 1.0f;
    UPROPERTY()
    float X = 0.0f;
    UPROPERTY()
    float Y = 0.0f;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

protected:
    virtual void MigrateRelativeUnitsToMeters(float TerrainScaleMeters) override;
};

// ---------------------------------------------------------------------------
// Perlin (Primitives)
// ---------------------------------------------------------------------------

UENUM()
enum class ETerrainNoiseType : uint8
{
    Fbm     UMETA(DisplayName = "Standard"),
    Ridged,
    Billow
};

UCLASS(meta = (DisplayName = "Perlin"))
class TERRAINDESIGNER_API UTerrainDesignerPerlinNode : public UTerrainDesignerPrimitiveNodeBase
{
    GENERATED_BODY()

public:
    // Size of the largest features in meters.
    UPROPERTY(EditAnywhere, Category = "Perlin", meta = (DisplayName = "Scale (m)", ClampMin = "1.0", UIMin = "10.0", UIMax = "20000.0"))
    float ScaleMeters = 2000.0f;

    // Legacy relative scale (UnitsVersion 0).
    UPROPERTY()
    float Scale = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Perlin")
    ETerrainNoiseType Type = ETerrainNoiseType::Fbm;

    UPROPERTY(EditAnywhere, Category = "Perlin", meta = (ClampMin = "1", ClampMax = "16"))
    int32 Octaves = 8;

    UPROPERTY(EditAnywhere, Category = "Perlin", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Gain = 0.5f;

    // Domain warp strength.
    UPROPERTY(EditAnywhere, Category = "Perlin", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Warp = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Perlin", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Perlin", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

protected:
    virtual void MigrateRelativeUnitsToMeters(float TerrainScaleMeters) override;
};

// ---------------------------------------------------------------------------
// Voronoi (Primitives)
// ---------------------------------------------------------------------------

UENUM()
enum class ETerrainVoronoiMode : uint8
{
    F1      UMETA(DisplayName = "Distance (F1)"),
    F2      UMETA(DisplayName = "Distance (F2)"),
    Edges   UMETA(DisplayName = "Edges (F2 - F1)"),
    Cells
};

UCLASS(meta = (DisplayName = "Voronoi"))
class TERRAINDESIGNER_API UTerrainDesignerVoronoiNode : public UTerrainDesignerPrimitiveNodeBase
{
    GENERATED_BODY()

public:
    // Cell size in meters.
    UPROPERTY(EditAnywhere, Category = "Voronoi", meta = (DisplayName = "Scale (m)", ClampMin = "1.0", UIMin = "10.0", UIMax = "20000.0"))
    float ScaleMeters = 800.0f;

    // Legacy relative scale (UnitsVersion 0).
    UPROPERTY()
    float Scale = 0.2f;

    UPROPERTY(EditAnywhere, Category = "Voronoi", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Jitter = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Voronoi")
    ETerrainVoronoiMode Mode = ETerrainVoronoiMode::F1;

    UPROPERTY(EditAnywhere, Category = "Voronoi")
    bool bInvert = false;

    UPROPERTY(EditAnywhere, Category = "Voronoi", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Height = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Voronoi", meta = (ClampMin = "0", ClampMax = "999999"))
    int32 Seed = 0;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

protected:
    virtual void MigrateRelativeUnitsToMeters(float TerrainScaleMeters) override;
};

// ---------------------------------------------------------------------------
// Gradient / Shape / Constant
// ---------------------------------------------------------------------------

UCLASS(meta = (DisplayName = "Gradient"))
class TERRAINDESIGNER_API UTerrainDesignerGradientNode : public UTerrainDesignerPrimitiveNodeBase
{
    GENERATED_BODY()

public:
    // Direction in degrees (0 = rising towards +X).
    UPROPERTY(EditAnywhere, Category = "Gradient", meta = (ClampMin = "0.0", ClampMax = "360.0"))
    float Angle = 0.0f;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

UENUM()
enum class ETerrainShapeType : uint8
{
    Circle,
    Square,
    Diamond
};

UCLASS(meta = (DisplayName = "Shape"))
class TERRAINDESIGNER_API UTerrainDesignerShapeNode : public UTerrainDesignerPrimitiveNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Shape")
    ETerrainShapeType Type = ETerrainShapeType::Circle;

    // Diameter relative to the terrain.
    UPROPERTY(EditAnywhere, Category = "Shape", meta = (ClampMin = "0.01", ClampMax = "2.0"))
    float Size = 0.6f;

    UPROPERTY(EditAnywhere, Category = "Shape", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Falloff = 0.3f;

    UPROPERTY(EditAnywhere, Category = "Shape", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
    float X = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Shape", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
    float Y = 0.0f;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

UCLASS(meta = (DisplayName = "Constant"))
class TERRAINDESIGNER_API UTerrainDesignerConstantNode : public UTerrainDesignerPrimitiveNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Constant", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Value = 0.5f;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
