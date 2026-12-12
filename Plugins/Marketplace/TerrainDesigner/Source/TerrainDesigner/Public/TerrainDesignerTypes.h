// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include <atomic>
#include "TerrainDesignerTypes.generated.h"

namespace TerrainDesignerPinCategories
{
    // Every pin carries a heightfield. Masks are heightfields too,
    // so they share the category; the sub-category only changes the pin color.
    inline const FName Height(TEXT("TerrainHeight"));
    inline const FName MaskSubCategory(TEXT("Mask"));
}

// Heightmap sizes: Landscape-friendly (505/1009/2017/4033/8129/8161) and power-of-two-plus-one (513/1025/2049).
// 8129 / 8161 are the largest single landscapes Unreal supports (under 8192 vertices per side).
// New values go at the end: assets store the enum value.
UENUM()
enum class ETerrainDesignerResolution : uint8
{
    R257  UMETA(DisplayName = "257"),
    R505  UMETA(DisplayName = "505 (Landscape)"),
    R513  UMETA(DisplayName = "513"),
    R1009 UMETA(DisplayName = "1009 (Landscape)"),
    R1025 UMETA(DisplayName = "1025"),
    R2017 UMETA(DisplayName = "2017 (Landscape)"),
    R2049 UMETA(DisplayName = "2049"),
    R4033 UMETA(DisplayName = "4033 (Landscape)"),
    R8129 UMETA(DisplayName = "8129 (Landscape, 32x32 components)"),
    R8161 UMETA(DisplayName = "8161 (Landscape, max)")
};

inline int32 TerrainDesignerResolutionToInt(ETerrainDesignerResolution Resolution)
{
    switch (Resolution)
    {
    case ETerrainDesignerResolution::R505:  return 505;
    case ETerrainDesignerResolution::R513:  return 513;
    case ETerrainDesignerResolution::R1009: return 1009;
    case ETerrainDesignerResolution::R1025: return 1025;
    case ETerrainDesignerResolution::R2017: return 2017;
    case ETerrainDesignerResolution::R2049: return 2049;
    case ETerrainDesignerResolution::R4033: return 4033;
    case ETerrainDesignerResolution::R8129: return 8129;
    case ETerrainDesignerResolution::R8161: return 8161;
    case ETerrainDesignerResolution::R257:
    default:                                return 257;
    }
}

// How the preview colors a heightfield.
UENUM()
enum class ETerrainPreviewMode : uint8
{
    Auto       UMETA(DisplayName = "Auto"),
    Color      UMETA(DisplayName = "Color + Shade"),
    Grayscale  UMETA(DisplayName = "Grayscale"),
    Slope      UMETA(DisplayName = "Slope"),
    // Green < 35 deg, yellow 35..45 deg, red > 45 deg (not walkable for a default character).
    Walkable   UMETA(DisplayName = "Walkable")
};

// Settings shared by every node during one graph evaluation.
//
// Data model: heightfields hold normalized values (nominally 0..1).
// Real-world size only comes from the Terrain Definition below:
//   width  = TerrainScaleMeters
//   height = value * TerrainHeightMeters
//
// Rule: nodes sample in UV (0..1) or meters, never raw pixels, so a low-res
// preview and a high-res build look the same.
struct FTerrainDesignerEvalContext
{
    int32 Resolution = 513;
    float TerrainScaleMeters = 4000.0f;
    float TerrainHeightMeters = 600.0f;
    bool bIsPreview = false;

    // Run heavy simulations (Erosion, Thermal) on the GPU when available.
    bool bUseGPU = false;

    // Set by the editor to abort a running build. May be null.
    const std::atomic<bool>* CancelFlag = nullptr;

    bool IsCancelled() const
    {
        return CancelFlag && CancelFlag->load(std::memory_order_relaxed);
    }

    float InvResolution() const { return 1.0f / float(FMath::Max(1, Resolution - 1)); }

    float PixelSizeMeters() const { return TerrainScaleMeters * InvResolution(); }

    float MetersToPixels(float Meters) const { return Meters / PixelSizeMeters(); }

    // Pixel index -> UV in 0..1.
    float ToUV(int32 Pixel) const { return float(Pixel) * InvResolution(); }

    // Slope in degrees from normalized height gradients given per pixel.
    float SlopeDegrees(float GradXPerPixel, float GradYPerPixel) const
    {
        const float Scale = TerrainHeightMeters / PixelSizeMeters();
        const float Rise = FMath::Sqrt(GradXPerPixel * GradXPerPixel + GradYPerPixel * GradYPerPixel) * Scale;
        return FMath::RadiansToDegrees(FMath::Atan(Rise));
    }

    // Normalized height difference that equals the given slope over one pixel.
    float SlopeToHeightDeltaPerPixel(float Degrees) const
    {
        return FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Degrees, 0.0f, 89.9f)))
            * PixelSizeMeters() / FMath::Max(1.0f, TerrainHeightMeters);
    }

    // Resolution ratio relative to the 513 reference; used to scale iteration counts.
    float ResolutionScale() const { return float(Resolution - 1) / 512.0f; }
};
