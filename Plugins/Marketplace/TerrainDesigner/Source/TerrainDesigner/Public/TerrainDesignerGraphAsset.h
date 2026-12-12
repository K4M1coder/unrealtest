// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerSculpt.h"
#include "TerrainDesignerGraphAsset.generated.h"

class UEdGraph;
class ALandscape;
class UMaterialInterface;

UCLASS(BlueprintType)
class TERRAINDESIGNER_API UTerrainDesignerGraphAsset : public UDataAsset
{
    GENERATED_BODY()

public:
    // Graph stored inside the asset.
    UPROPERTY()
    TObjectPtr<UEdGraph> Graph = nullptr;

    // ---- Terrain Definition ----

    // Terrain width/length in meters.
    UPROPERTY(EditAnywhere, Category = "Terrain Definition",
        meta = (DisplayName = "Scale (m)", ClampMin = "10.0", UIMin = "100.0", UIMax = "20000.0"))
    float TerrainScaleMeters = 4000.0f;

    // Height in meters of a normalized value of 1.
    UPROPERTY(EditAnywhere, Category = "Terrain Definition",
        meta = (DisplayName = "Height (m)", ClampMin = "1.0", UIMin = "10.0", UIMax = "5000.0"))
    float TerrainHeightMeters = 600.0f;

    // World Z (meters) of height 0 when written to a Landscape. Can be negative.
    UPROPERTY(EditAnywhere, Category = "Terrain Definition",
        meta = (DisplayName = "Base Elevation (m)", UIMin = "-5000.0", UIMax = "5000.0"))
    float BaseElevationMeters = 0.0f;

    // ---- Playability (read-only, computed from the Output after each preview / build) ----

    // Resolution the statistics below were measured at.
    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Measured At"))
    int32 PlayabilityResolution = 0;

    // Area with slope < 35 deg (easy to walk and build on). Target: at least 70 %.
    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Slope < 35 deg (%)"))
    float PlayabilityEasyPercent = 0.0f;

    // Area with slope 35..45 deg (walkable, but steep).
    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Slope 35-45 deg (%)"))
    float PlayabilityMediumPercent = 0.0f;

    // Area steeper than 45 deg: above the default Walkable Floor Angle (44.8 deg). Target: below 10 %.
    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Slope > 45 deg (%)"))
    float PlayabilitySteepPercent = 0.0f;

    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Mean Slope (deg)"))
    float PlayabilityMeanSlope = 0.0f;

    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Max Slope (deg)"))
    float PlayabilityMaxSlope = 0.0f;

    // Shown when the targets above are not met.
    UPROPERTY(VisibleAnywhere, Transient, Category = "Terrain Definition|Playability", meta = (DisplayName = "Status", MultiLine = "true"))
    FString PlayabilityStatus;

    // ---- Build ----

    // Resolution used by Build.
    UPROPERTY(EditAnywhere, Category = "Build", meta = (DisplayName = "Build Resolution"))
    ETerrainDesignerResolution Resolution = ETerrainDesignerResolution::R1009;

    // Resolution used by the live preview.
    UPROPERTY(EditAnywhere, Category = "Build")
    ETerrainDesignerResolution PreviewResolution = ETerrainDesignerResolution::R513;

    // Hand edits painted with Sculpt in the 3D view (added on top of the graph output).
    UPROPERTY()
    FTerrainDesignerSculptLayer Sculpt;

    // Material assigned to the landscape when it is created or updated.
    UPROPERTY(EditAnywhere, Category = "Landscape")
    TSoftObjectPtr<UMaterialInterface> LandscapeMaterial;

    // Landscape written by "Create / Update Landscape". Clear it to create a new one.
    UPROPERTY(EditAnywhere, Category = "Landscape")
    TSoftObjectPtr<ALandscape> TargetLandscape;

    // After Create / Update Landscape, regenerate every PCG component in the level
    // so scattered trees / rocks / ore follow the new terrain and density layers.
    UPROPERTY(EditAnywhere, Category = "Landscape", meta = (DisplayName = "Regenerate PCG After Update"))
    bool bRegeneratePCGAfterLandscapeUpdate = true;

    // World Partition maps: landscape components per streaming proxy (per side).
    UPROPERTY(EditAnywhere, Category = "Landscape", meta = (DisplayName = "World Partition Grid Size", ClampMin = "1", ClampMax = "64"))
    int32 WorldPartitionGridSize = 2;

    // Erosion and Thermal run on the GPU (much faster at high resolutions).
    // Turn off to force the CPU (e.g. for bit-exact repeatable Erosion results).
    UPROPERTY(EditAnywhere, Category = "Build", meta = (DisplayName = "Use GPU"))
    bool bUseGPU = true;

    // Small result previews inside the graph nodes.
    UPROPERTY(EditAnywhere, Category = "Graph Editor")
    bool bShowNodeThumbnails = true;

    FTerrainDesignerEvalContext MakeEvalContext(bool bPreview) const
    {
        FTerrainDesignerEvalContext Context;
        Context.Resolution = TerrainDesignerResolutionToInt(bPreview ? PreviewResolution : Resolution);
        Context.TerrainScaleMeters = FMath::Max(10.0f, TerrainScaleMeters);
        Context.TerrainHeightMeters = FMath::Max(1.0f, TerrainHeightMeters);
        Context.bIsPreview = bPreview;
        Context.bUseGPU = bUseGPU;
        return Context;
    }

#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
