// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "TerrainDesignerAdjustNodes.generated.h"

// Base for nodes that modify one input, with an optional Mask.
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerModifierNodeBase : public UTerrainDesignerNodeBase
{
    GENERATED_BODY()

public:
    virtual TArray<FTerrainPinDesc> GetInputPins() const override
    {
        return { TerrainPins::In(InputPinName), TerrainPins::Mask() };
    }

protected:
    // Builds an op that copies the input into Outputs[0], calls
    // Process(Context, Out) and then applies the mask.
    template <typename ProcessType>
    static TSharedRef<FTerrainOp> MakeModifierOp(ProcessType&& Process)
    {
        return MakeTerrainOp([Process = MoveTemp(Process)](const FTerrainDesignerEvalContext& Context,
            TConstArrayView<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs, FString& OutError)
        {
            const FTerrainHeightfield& Input = *Inputs[0];
            Outputs[0] = Input;
            if (!Process(Context, Outputs[0], OutError))
            {
                return false;
            }
            TerrainOpUtils::ApplyMask(Input, Inputs[1], Outputs[0]);
            return true;
        });
    }
};

UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerAdjustNodeBase : public UTerrainDesignerModifierNodeBase
{
    GENERATED_BODY()

public:
    virtual FText GetMenuCategory() const override;
    virtual FLinearColor GetCategoryColor() const override { return FLinearColor(0.75f, 0.6f, 0.2f); }
};

// Clamp
UCLASS(meta = (DisplayName = "Clamp"))
class TERRAINDESIGNER_API UTerrainDesignerClampNode : public UTerrainDesignerAdjustNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Clamp", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Min = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Clamp", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float Max = 1.0f;

    // Stretch the clamped range back to 0..1.
    UPROPERTY(EditAnywhere, Category = "Clamp")
    bool bRemap = false;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// AutoLevel
UCLASS(meta = (DisplayName = "AutoLevel"))
class TERRAINDESIGNER_API UTerrainDesignerAutoLevelNode : public UTerrainDesignerAdjustNodeBase
{
    GENERATED_BODY()

public:
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Invert
UCLASS(meta = (DisplayName = "Invert"))
class TERRAINDESIGNER_API UTerrainDesignerInvertNode : public UTerrainDesignerAdjustNodeBase
{
    GENERATED_BODY()

public:
    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};

// Levels
UCLASS(meta = (DisplayName = "Levels"))
class TERRAINDESIGNER_API UTerrainDesignerLevelsNode : public UTerrainDesignerAdjustNodeBase
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Levels", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float InMin = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Levels", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float InMax = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Levels", meta = (ClampMin = "0.1", ClampMax = "10.0"))
    float Gamma = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Levels", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float OutMin = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Levels", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float OutMax = 1.0f;

    virtual TSharedPtr<FTerrainOp> CreateOp() const override;
};
