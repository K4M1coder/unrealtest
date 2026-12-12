// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"

// Game-readiness of a terrain: how much of it a character can walk on.
// UE CharacterMovement's default Walkable Floor Angle is 44.77 deg.
namespace TerrainDesignerPlayability
{
    // Slope bands (degrees).
    inline constexpr float EasySlope = 35.0f;
    inline constexpr float WalkableSlope = 45.0f;

    // Targets: at least 70 % easy ground, at most 10 % unwalkable.
    inline constexpr float TargetEasyPercent = 70.0f;
    inline constexpr float TargetSteepMaxPercent = 10.0f;

    struct FStats
    {
        int32 Resolution = 0;
        float EasyPercent = 0.0f;   // slope < 35 deg
        float MediumPercent = 0.0f; // 35..45 deg
        float SteepPercent = 0.0f;  // > 45 deg (not walkable)
        float MeanSlope = 0.0f;     // degrees
        float MaxSlope = 0.0f;      // degrees

        bool MeetsTargets() const
        {
            return EasyPercent >= TargetEasyPercent && SteepPercent <= TargetSteepMaxPercent;
        }

        // Empty when the targets are met.
        TERRAINDESIGNER_API FString GetWarning() const;
    };

    TERRAINDESIGNER_API FStats Compute(const FTerrainHeightfield& Heights, const FTerrainDesignerEvalContext& Context);

    // Walkable preview colors: green < 35, yellow 35..45, red > 45 deg (soft 1 deg blends).
    TERRAINDESIGNER_API FLinearColor WalkableColor(float SlopeDegrees);
}
