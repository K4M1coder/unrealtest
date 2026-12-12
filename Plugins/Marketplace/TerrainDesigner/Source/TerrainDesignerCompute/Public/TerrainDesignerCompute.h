// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"
#include <atomic>

// GPU implementations of the heaviest Terrain Designer simulations.
//
// All functions are blocking and must be called from a worker thread (they
// enqueue render commands and wait). They return false when the GPU path is
// unavailable or the build was cancelled; the caller then falls back to the CPU.
namespace TerrainDesignerCompute
{
    // True when an SM5+ RHI is running (not -nullrhi / commandlets).
    TERRAINDESIGNERCOMPUTE_API bool IsAvailable();

    struct FThermalParams
    {
        int32 Size = 0;
        int32 Iterations = 1;
        float Talus = 0.0f; // height difference per pixel above which material slides
        float Rate = 0.25f;
    };

    // Same algorithm as the CPU Thermal node (results match up to float rounding).
    TERRAINDESIGNERCOMPUTE_API bool RunThermal(TArray<float>& InOutHeights, const FThermalParams& Params,
        const std::atomic<bool>* CancelFlag);

    struct FErosionParams
    {
        int32 Size = 0;
        int32 NumDroplets = 0;
        int32 MaxLifetime = 30;
        float Inertia = 0.05f;
        float CapacityFactor = 4.0f;
        float MinCapacity = 0.01f;
        float ErodeSpeed = 0.3f;
        float DepositSpeed = 0.3f;
        float Evaporation = 0.02f;
        float Gravity = 4.0f;
        float MaxSpeed = 4.0f;
        float InvCellSize = 1.0f; // 1 / cell size in meters
        uint32 Seed = 0;
        TArray<FIntPoint> BrushOffsets;
        TArray<float> BrushWeights;
    };

    // Droplet erosion with many droplets in parallel on the (world-space) simulation
    // grid. Heights in meters.
    // Statistically equivalent to the CPU version, not bit-identical.
    TERRAINDESIGNERCOMPUTE_API bool RunErosion(TArray<float>& InOutHeights, TArray<float>& OutFlow,
        TArray<float>& OutWear, TArray<float>& OutDeposits, const FErosionParams& Params,
        const std::atomic<bool>* CancelFlag);
}

class FTerrainDesignerComputeModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override {}
};
