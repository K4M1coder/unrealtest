// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

#include "TerrainDesignerSculpt.generated.h"

// Hand edits painted in the 3D view (like Landscape mode Sculpt), stored on the
// graph asset outside the graph. Heights in metres on a fixed UV grid, added on
// top of the graph output in previews, builds and the written landscape, so
// they survive graph changes and work at every resolution.
USTRUCT()
struct TERRAINDESIGNER_API FTerrainDesignerSculptLayer
{
    GENERATED_BODY()

    // Vertices per side of the delta grid (0 = nothing sculpted yet).
    UPROPERTY()
    int32 Size = 0;

    // Height change in metres, Size x Size, row-major (row 0 = V 0).
    UPROPERTY()
    TArray<float> DeltaMeters;

    // Bumped after every stroke / clear.
    UPROPERTY()
    int32 Revision = 0;

    bool IsEmpty() const { return Size < 2 || DeltaMeters.Num() != Size * Size; }

    // Bilinear delta in metres at UV (0 outside / when empty).
    float SampleMeters(float U, float V) const;
};

UENUM()
enum class ETerrainSculptTool : uint8
{
    Sculpt  UMETA(ToolTip = "Raise the terrain (Shift: lower)."),
    Smooth  UMETA(ToolTip = "Even out bumps and sharp edges."),
    Flatten UMETA(ToolTip = "Pull the terrain to the height where the stroke started."),
    Erase   UMETA(ToolTip = "Remove sculpt edits, back to the generated terrain.")
};

// Brush settings, shown in the Details panel while Sculpt is on.
UCLASS(Transient)
class TERRAINDESIGNER_API UTerrainDesignerSculptSettings : public UObject
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Sculpt")
    ETerrainSculptTool Tool = ETerrainSculptTool::Sculpt;

    // Brush radius in metres. [ and ] in the 3D view change it.
    UPROPERTY(EditAnywhere, Category = "Sculpt", meta = (DisplayName = "Brush Size (m)", ClampMin = "1", UIMin = "1", UIMax = "5000", SliderExponent = "3"))
    float BrushRadiusMeters = 150.0f;

    UPROPERTY(EditAnywhere, Category = "Sculpt", meta = (ClampMin = "0.01", ClampMax = "1"))
    float Strength = 0.3f;

    // 0 = hard edge, 1 = soft all the way from the centre.
    UPROPERTY(EditAnywhere, Category = "Sculpt", meta = (ClampMin = "0", ClampMax = "1"))
    float Falloff = 0.5f;

    // Terrain scale the brush size was last fitted to (internal).
    float FittedTerrainScale = -1.0f;
};

namespace TerrainDesignerSculpt
{
    // Delta grid size for a terrain: cells of at most ~5 m, 1025 or 2049 per side.
    TERRAINDESIGNER_API int32 ChooseLayerSize(float TerrainScaleMeters);

    // Allocates an empty (zero) layer when it has none yet.
    TERRAINDESIGNER_API void EnsureLayer(FTerrainDesignerSculptLayer& Layer, float TerrainScaleMeters);

    // InOut (normalized heights) += delta, clamped to 0..1. No-op for an empty layer.
    TERRAINDESIGNER_API void Apply(const FTerrainDesignerSculptLayer& Layer, const FTerrainDesignerEvalContext& Context,
        FTerrainHeightfield& InOut);

    // Recomputes InOut = Base + delta for the pixels inside the UV box only (live strokes).
    TERRAINDESIGNER_API void ApplyRegion(const FTerrainDesignerSculptLayer& Layer, const FTerrainDesignerEvalContext& Context,
        const FTerrainHeightfield& Base, FTerrainHeightfield& InOut, const FBox2f& UVBox);

    struct FDab
    {
        ETerrainSculptTool Tool = ETerrainSculptTool::Sculpt;
        FVector2f UV = FVector2f::ZeroVector;
        float RadiusMeters = 100.0f;
        float Strength = 0.3f;
        float Falloff = 0.5f;
        float DeltaTime = 1.0f / 60.0f;
        bool bInvert = false;
        float FlattenHeightMeters = 0.0f; // Flatten target
    };

    // Height in metres (generated base + sculpt) at UV.
    TERRAINDESIGNER_API float HeightMetersAt(const FTerrainDesignerSculptLayer& Layer, const FTerrainHeightfield& Base,
        const FTerrainDesignerEvalContext& Context, const FVector2f& UV);

    // One brush application (rate-based: DeltaTime scales the effect). Base is
    // the generated terrain (normalized, any resolution). Returns the UV box
    // that changed (empty box when nothing did).
    TERRAINDESIGNER_API FBox2f ApplyDab(FTerrainDesignerSculptLayer& Layer, const FDab& Dab,
        const FTerrainHeightfield& Base, const FTerrainDesignerEvalContext& Context);
}
