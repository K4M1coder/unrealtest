// Copyright 2026 Anjo. All Rights Reserved.

#include "STerrainDesigner2DView.h"

#include "Engine/Texture2D.h"
#include "TerrainDesignerColorize.h"
#include "TextureResource.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Styling/AppStyle.h"

void STerrainDesigner2DView::Construct(const FArguments& InArgs)
{
    Brush.DrawAs = ESlateBrushDrawType::NoDrawType;

    ChildSlot
    [
        SNew(SBorder)
        .BorderImage(FAppStyle::GetBrush("Brushes.Recessed"))
        .Padding(8.0f)
        [
            SNew(SScaleBox)
            .Stretch(EStretch::ScaleToFit)
            [
                SAssignNew(Image, SImage)
                .Image(&Brush)
            ]
        ]
    ];
}

void STerrainDesigner2DView::UpdateTerrain(
    const FTerrainHeightfield& Geometry,
    const FTerrainHeightfield* Mask,
    const FTerrainHeightfield* Water,
    const FTerrainDesignerEvalContext& Context,
    ETerrainPreviewMode Mode
)
{
    if (!Geometry.IsValid())
    {
        return;
    }

    // Masks are shown flat (unshaded); heights get the hillshade.
    TArray<FLinearColor> LinearColors;
    TerrainDesignerColorize::Build(Geometry, Mask, Context, Mode, /*bApplyShade*/ Mask == nullptr, LinearColors);
    if (Water && !Mask && Water->Size == Geometry.Size)
    {
        TerrainDesignerColorize::ApplyWaterTint(LinearColors, *Water);
    }

    const int32 Size = Geometry.Size;
    if (!Texture.IsValid() || Texture->GetSizeX() != Size)
    {
        UTexture2D* NewTexture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
        NewTexture->SRGB = true;
        NewTexture->Filter = TF_Bilinear;
        NewTexture->MipGenSettings = TMGS_NoMipmaps;
        Texture.Reset(NewTexture);
    }

    FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
    FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
    for (int32 I = 0; I < LinearColors.Num(); ++I)
    {
        Pixels[I] = LinearColors[I].ToFColor(true);
    }
    Mip.BulkData.Unlock();
    Texture->UpdateResource();

    Brush.DrawAs = ESlateBrushDrawType::Image;
    Brush.SetResourceObject(Texture.Get());
    Brush.ImageSize = FVector2D(Size, Size);
    if (Image.IsValid())
    {
        Image->SetImage(&Brush);
        Image->Invalidate(EInvalidateWidgetReason::Paint | EInvalidateWidgetReason::Layout);
    }
}
