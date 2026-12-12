// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerSimulationNodes.h"
#include "TerrainDesignerStreamErosionNode.generated.h"

UENUM()
enum class ETerrainSimQuality : uint8
{
    Draft   UMETA(DisplayName = "Draft (257)"),
    Normal  UMETA(DisplayName = "Normal (513)"),
    High    UMETA(DisplayName = "High (1025)")
};

// Large-scale fluvial erosion (stream power law with uplift and hillslope
// diffusion). Carves connected, dendritic valley networks and leaves sharp
// ridges between them: this is what turns a "mountain" into a landscape of
// ranges, valleys and drainage basins. Rivers / Lakes placed after it follow
// the valleys it creates.
//
// Runs at a fixed simulation resolution (Quality) independent of the output
// resolution, so the preview and the final build produce the same landforms;
// the change is upsampled onto the full-resolution input.
UCLASS(meta = (DisplayName = "Stream Erosion",
    ToolTip = "Large-scale valley and drainage network formation (stream power erosion)."))
class TERRAINDESIGNER_API UTerrainDesignerStreamErosionNode : public UTerrainDesignerSimulationNodeBase
{
    GENERATED_BODY()

public:
    static const FName FlowPinName;
    static const FName ErosionPinName;

    // Simulated time. More = deeper, longer valley systems.
    UPROPERTY(EditAnywhere, Category = "Stream Erosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Duration = 0.5f;

    // How fast rivers cut down (erodibility).
    UPROPERTY(EditAnywhere, Category = "Stream Erosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Strength = 0.5f;

    // Tectonic uplift following the input shape; keeps ranges high while valleys cut in.
    UPROPERTY(EditAnywhere, Category = "Stream Erosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Uplift = 0.3f;

    // Hillslope creep: widens valleys and rounds ridges.
    UPROPERTY(EditAnywhere, Category = "Stream Erosion", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Softness = 0.4f;

    // Simulation grid. Changing it slightly changes the result; preview and build always match.
    UPROPERTY(EditAnywhere, Category = "Stream Erosion")
    ETerrainSimQuality Quality = ETerrainSimQuality::Normal;

    virtual TArray<FTerrainPinDesc> GetOutputPins() const override
    {
        return { TerrainPins::Out(OutputPinName), TerrainPins::MaskOut(FlowPinName), TerrainPins::MaskOut(ErosionPinName) };
    }
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const override { return 0; }
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
