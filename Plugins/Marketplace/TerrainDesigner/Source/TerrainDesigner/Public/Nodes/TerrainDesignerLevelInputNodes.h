// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerLevelInputNodes.generated.h"

class ALandscape;

// Nodes that read data from the level or from disk.
//
// Level positions are relative to the terrain center: the graph's Target
// Landscape when it exists, otherwise the world origin (where "Create
// Landscape" places new landscapes). The preview updates when a referenced
// spline or actor is edited.
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerLevelInputNodeBase : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.2f, 0.65f, 0.65f); }
};

UENUM()
enum class ETerrainSplineOperation : uint8
{
    MaskOnly UMETA(DisplayName = "Mask Only", ToolTip = "Only outputs the mask; the terrain passes through."),
    Raise    UMETA(DisplayName = "Raise", ToolTip = "Raise by Height along the spline (ridges, dams, walls)."),
    Lower    UMETA(DisplayName = "Lower", ToolTip = "Lower by Height along the spline (trenches, river beds)."),
    Flatten  UMETA(DisplayName = "Flatten To Spline", ToolTip = "Set the terrain to the spline's own height (roads, rails, building pads).")
};

// Turns level splines into terrain: roads, river beds, ridges, lakes, plateaus.
UCLASS(meta = (DisplayName = "Spline Input",
    ToolTip = "Uses spline actors from the level: flatten roads to the spline, raise or lower along it, or output a mask. Closed splines fill their area."))
class TERRAINDESIGNER_API UTerrainDesignerSplineInputNode : public UTerrainDesignerLevelInputNodeBase
{
    GENERATED_BODY()

public:
    static const FName SplineMaskPinName;

    // Actor with one or more Spline Components.
    UPROPERTY(EditAnywhere, Category = "Spline")
    TSoftObjectPtr<AActor> SplineActor;

    // Also use every actor with this tag (e.g. "Road"), so many splines feed one node.
    UPROPERTY(EditAnywhere, Category = "Spline")
    FName ActorTag;

    UPROPERTY(EditAnywhere, Category = "Spline")
    ETerrainSplineOperation Operation = ETerrainSplineOperation::Flatten;

    // Full-strength width (road / bed width).
    UPROPERTY(EditAnywhere, Category = "Spline", meta = (DisplayName = "Width (m)", ClampMin = "0.0", UIMax = "500.0"))
    float WidthMeters = 12.0f;

    // Blend distance on each side (embankments, shoulders).
    UPROPERTY(EditAnywhere, Category = "Spline", meta = (DisplayName = "Falloff (m)", ClampMin = "0.0", UIMax = "1000.0"))
    float FalloffMeters = 25.0f;

    // Raise / Lower amount.
    UPROPERTY(EditAnywhere, Category = "Spline", meta = (DisplayName = "Height (m)", ClampMin = "0.0", UIMax = "500.0",
        EditCondition = "Operation == ETerrainSplineOperation::Raise || Operation == ETerrainSplineOperation::Lower"))
    float HeightMeters = 20.0f;

    // Flatten: offset from the spline height (negative sinks a road bed into the ground).
    UPROPERTY(EditAnywhere, Category = "Spline", meta = (DisplayName = "Height Offset (m)",
        EditCondition = "Operation == ETerrainSplineOperation::Flatten"))
    float HeightOffsetMeters = 0.0f;

    // Closed loop splines also cover the area they enclose (lakes, plateaus, town pads).
    UPROPERTY(EditAnywhere, Category = "Spline")
    bool bFillClosedSplines = true;

    virtual TArray<FTerrainPinDesc> GetInputPins() const override { return { TerrainPins::Optional(InputPinName) }; }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(SplineMaskPinName) }; }
    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
    virtual bool DependsOnLevelObject(const UObject* Object) const override;
};

// Reads an existing Landscape from the level (to refine hand-sculpted or imported terrain).
UCLASS(meta = (DisplayName = "Landscape Input",
    ToolTip = "Reads the heights of a Landscape in the level. Heights are measured from Base Elevation; Terrain Height = 1.0."))
class TERRAINDESIGNER_API UTerrainDesignerLandscapeInputNode : public UTerrainDesignerLevelInputNodeBase
{
    GENERATED_BODY()

public:
    static const FName CoveragePinName;

    UPROPERTY(EditAnywhere, Category = "Landscape")
    TSoftObjectPtr<ALandscape> Landscape;

    virtual TArray<FTerrainPinDesc> GetOutputPins() const override { return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(CoveragePinName) }; }
    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Loads a heightmap image from disk (exports from other terrain tools or real DEM data).
UCLASS(meta = (DisplayName = "Heightmap File",
    ToolTip = "Loads a heightmap: 16-bit PNG, R16/RAW (square, little endian), or any image Unreal can read. Stretched over the whole terrain."))
class TERRAINDESIGNER_API UTerrainDesignerHeightmapFileNode : public UTerrainDesignerLevelInputNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Heightmap", meta = (FilePathFilter = "Heightmap (*.png;*.r16;*.raw;*.exr;*.tga)|*.png;*.r16;*.raw;*.exr;*.tga"))
    FFilePath File;

    // Image white (1.0) maps to this fraction of Terrain Height.
    UPROPERTY(EditAnywhere, Category = "Heightmap", meta = (UIMin = "0.0", UIMax = "2.0"))
    float HeightScale = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Heightmap", meta = (UIMin = "-1.0", UIMax = "1.0"))
    float HeightOffset = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Heightmap")
    bool bFlipY = false;

    virtual FText GetTerrainNodeTitle() const override;
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;

private:
    // Decoded image, reused until the file path or timestamp changes.
    struct FImageCache
    {
        FString Path;
        FDateTime Timestamp;
        int32 Width = 0;
        int32 Height = 0;
        TSharedPtr<const TArray<float>> Pixels;
    };
    mutable FImageCache ImageCache;
};
