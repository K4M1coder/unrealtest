// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SEditorViewport.h"
#include "PreviewScene.h"
#include "UObject/StrongObjectPtr.h"

#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

class FEditorViewportClient;
class UMaterial;
class UProceduralMeshComponent;

// Sculpt brush callbacks the asset editor hands to the 3D view.
struct FTerrainSculptHooks
{
    TFunction<bool()> IsActive;
    TFunction<void(float& OutRadiusMeters, float& OutFalloff)> GetBrush;
    TFunction<void(bool bIncrease)> AdjustRadius;
    TFunction<bool(const FVector2f& UV)> BeginStroke; // false: not ready (e.g. preview still building)
    TFunction<void(const FVector2f& UV, float DeltaTime, bool bInvert)> StrokeDab;
    TFunction<void()> EndStroke;
};

// 3D terrain preview. Colors and hillshade are baked into vertex colors and
// rendered with an unlit material, so the image is stable (no TAA/Lumen noise,
// no world-grid moire).
class STerrainDesignerPreviewViewport : public SEditorViewport
{
public:
    SLATE_BEGIN_ARGS(STerrainDesignerPreviewViewport) {}
    SLATE_END_ARGS()

    STerrainDesignerPreviewViewport()
        : PreviewScene(FPreviewScene::ConstructionValues().SetCreateDefaultLighting(false))
    {
    }

    void Construct(const FArguments& InArgs);

    // Geometry: displayed heights. Mask: optional, colors the surface instead of height.
    bool UpdateTerrain(
        const FTerrainHeightfield& Geometry,
        const FTerrainHeightfield* Mask,
        const FTerrainHeightfield* Water,
        const FTerrainDesignerEvalContext& Context,
        ETerrainPreviewMode Mode
    );

    // Left mouse paints with these while IsActive() returns true; [ and ] resize the brush.
    void SetSculptHooks(FTerrainSculptHooks InHooks) { SculptHooks = MoveTemp(InHooks); }

    // Ray against the displayed terrain (world space of the preview scene). UV of the hit point.
    bool TraceTerrain(const FVector& Origin, const FVector& Direction, FVector2f& OutUV) const;

    // Point on the displayed terrain surface at UV.
    FVector UVToWorld(const FVector2f& UV) const;

protected:
    virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override;

private:
    friend class FTerrainDesignerPreviewViewportClient;

    UMaterial* GetVertexColorMaterial();

    FTerrainSculptHooks SculptHooks;

    // Displayed (mesh-sized) heights, for picking and the brush outline.
    FTerrainHeightfield PickGeometry;
    FTerrainDesignerEvalContext PickContext;

    FPreviewScene PreviewScene;
    TSharedPtr<FEditorViewportClient> ViewportClient;

    // Kept alive by PreviewScene (FPreviewScene references its components).
    UProceduralMeshComponent* MeshComponent = nullptr;

    TStrongObjectPtr<UMaterial> VertexColorMaterial;

    float FramedTerrainScale = -1.0f;
};
