// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

class SImage;
class UTexture2D;

// Top-down 2D view of the previewed heightfield.
class STerrainDesigner2DView : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(STerrainDesigner2DView) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void UpdateTerrain(
        const FTerrainHeightfield& Geometry,
        const FTerrainHeightfield* Mask,
        const FTerrainHeightfield* Water,
        const FTerrainDesignerEvalContext& Context,
        ETerrainPreviewMode Mode
    );

private:
    TSharedPtr<SImage> Image;
    FSlateBrush Brush;
    TStrongObjectPtr<UTexture2D> Texture;
};
