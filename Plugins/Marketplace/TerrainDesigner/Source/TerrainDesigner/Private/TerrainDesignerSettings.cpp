// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerSettings.h"

#include "LandscapeSettings.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR
void UTerrainDesignerSettings::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
    Super::PostEditChangeProperty(Event);
    TerrainDesignerBrushSize::EnsureLandscapeBrushLimit(LandscapeBrushSizeMaxMeters);
}
#endif

namespace
{
    // ULandscapeSettings keeps both limits protected (in cm); they are UPROPERTYs, so set them by reflection.
    FFloatProperty* FindLimit(const TCHAR* Name)
    {
        return FindFProperty<FFloatProperty>(ULandscapeSettings::StaticClass(), Name);
    }
}

bool TerrainDesignerBrushSize::EnsureLandscapeBrushLimit(float MinRadiusMeters)
{
    ULandscapeSettings* Settings = GetMutableDefault<ULandscapeSettings>();
    FFloatProperty* UIMax = FindLimit(TEXT("BrushSizeUIMax"));
    FFloatProperty* ClampMax = FindLimit(TEXT("BrushSizeClampMax"));
    if (!Settings || !UIMax || !ClampMax)
    {
        return false;
    }
    const float MinCm = FMath::Max(0.0f, MinRadiusMeters) * 100.0f;
    bool bChanged = false;
    if (UIMax->GetPropertyValue_InContainer(Settings) < MinCm)
    {
        UIMax->SetPropertyValue_InContainer(Settings, MinCm);
        bChanged = true;
    }
    if (ClampMax->GetPropertyValue_InContainer(Settings) < MinCm)
    {
        ClampMax->SetPropertyValue_InContainer(Settings, MinCm);
        bChanged = true;
    }
    if (bChanged)
    {
        Settings->TryUpdateDefaultConfigFile();
    }
    return bChanged;
}

float TerrainDesignerBrushSize::GetLandscapeBrushSliderMaxMeters()
{
    return GetDefault<ULandscapeSettings>()->GetBrushSizeUIMax() / 100.0f;
}
