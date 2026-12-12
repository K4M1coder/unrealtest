// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "TerrainDesignerSettings.generated.h"

// Project Settings > Plugins > Terrain Designer.
UCLASS(config = Editor, defaultconfig, meta = (DisplayName = "Terrain Designer"))
class TERRAINDESIGNER_API UTerrainDesignerSettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    // Largest Landscape sculpt / paint brush (radius) the Landscape tool allows,
    // for the slider and for typed values. Unreal's default is 82 m (slider) /
    // 655 m (typed), which is small for multi-kilometre maps. Never lowered.
    UPROPERTY(config, EditAnywhere, Category = "Landscape Brush", meta = (DisplayName = "Brush Size Max (m)", ClampMin = "82", UIMax = "20000"))
    float LandscapeBrushSizeMaxMeters = 2000.0f;

    // After Create / Update Landscape, raise the limit to at least half the
    // landscape's width, so one stroke can cover a large part of the map.
    UPROPERTY(config, EditAnywhere, Category = "Landscape Brush", meta = (DisplayName = "Fit Brush Size to Landscape"))
    bool bAutoBrushSizeFromLandscape = true;

    virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
};

namespace TerrainDesignerBrushSize
{
    // Raises the Landscape tool's brush size limits (slider and typed) to at
    // least MinRadiusMeters and saves them to DefaultEngine.ini. Never lowers.
    // Returns true when a limit changed (reopen Landscape mode to see it).
    TERRAINDESIGNER_API bool EnsureLandscapeBrushLimit(float MinRadiusMeters);

    // Current slider maximum in metres.
    TERRAINDESIGNER_API float GetLandscapeBrushSliderMaxMeters();
}
