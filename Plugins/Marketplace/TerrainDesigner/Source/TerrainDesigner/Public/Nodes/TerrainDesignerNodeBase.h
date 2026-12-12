// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "TerrainDesignerOp.h"
#include "TerrainDesignerNodeBase.generated.h"

struct FTerrainPinDesc
{
    FName Name;
    bool bOptional = false;
    bool bIsMask = false;
};

// Base class for every Terrain Designer node.
//
// To add a node: subclass, declare pins via GetInputPins()/GetOutputPins(),
// and implement CreateOp() returning a thread-safe op that captures copies of
// the node's parameters. The schema discovers concrete subclasses automatically.
UCLASS(Abstract)
class TERRAINDESIGNER_API UTerrainDesignerNodeBase : public UEdGraphNode
{
    GENERATED_BODY()

public:
    static const FName OutputPinName;
    static const FName InputPinName;
    static const FName MaskPinName;

    // ---- Pin layout ----------------------------------------------------

    virtual TArray<FTerrainPinDesc> GetInputPins() const { return {}; }
    virtual TArray<FTerrainPinDesc> GetOutputPins() const { return { { OutputPinName } }; }

    // Number of heightfields the op produces. Usually equals the output pin
    // count; the Output node produces one result without having an output pin.
    virtual int32 GetNumOpOutputs() const { return FMath::Max(1, GetOutputPins().Num()); }

    // True when an op output is a 0..1 mask (shown with mask colors).
    virtual bool IsMaskOutput(int32 OutputIndex) const;

    // For mask outputs: which own output to drape the mask over in 3D.
    // INDEX_NONE drapes over the node's first input.
    virtual int32 GetDrapeOutputIndex(int32 MaskOutputIndex) const { return INDEX_NONE; }

    // Output holding a water mask (rivers, lakes, sea) for the preview water overlay.
    virtual int32 GetWaterOutputIndex() const { return INDEX_NONE; }

    virtual FName GetOpOutputName(int32 OutputIndex) const;

    // ---- Evaluation ----------------------------------------------------

    // Game thread only. Returns null when the node cannot be evaluated.
    virtual TSharedPtr<FTerrainOp> CreateOp() const { return nullptr; }

    // True when this node reads the given level object (actor or component), so
    // editing it in the level refreshes the preview.
    virtual bool DependsOnLevelObject(const UObject* Object) const { return false; }

    // Hash of every editable property; used for result caching.
    uint32 ComputeParamHash() const;

    UEdGraphPin* FindInputPin(FName PinName) const;

    // True when the saved pins differ from the current pin layout (old graphs).
    bool NeedsPinReconstruction() const;

    // ---- Presentation --------------------------------------------------

    virtual FText GetMenuCategory() const;
    virtual FText GetTerrainNodeTitle() const;
    virtual FLinearColor GetCategoryColor() const { return FLinearColor(0.2f, 0.5f, 0.8f); }

    // Small preview of the node's last result, drawn in the graph (editor only).
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> ThumbnailTexture = nullptr;

    // Set by the asset editor when the viewport is locked to this node.
    UPROPERTY(Transient)
    bool bViewLocked = false;

    // ---- Units migration -----------------------------------------------

    // 0 = saved before sizes were in meters (relative to the terrain), 1 = meters.
    // New nodes get the current version in PostInitProperties; nodes loaded
    // without a saved value stay 0 and are migrated when the editor opens.
    static constexpr int32 CurrentUnitsVersion = 1;
    UPROPERTY()
    int32 UnitsVersion = 0;

    // Converts relative sizes to meters (old graphs) and bumps UnitsVersion.
    // Returns true when something changed.
    bool MigrateUnits(float TerrainScaleMeters);

protected:
    // Override to convert this node's legacy relative parameters to meters.
    virtual void MigrateRelativeUnitsToMeters(float TerrainScaleMeters) {}

public:
    virtual void PostInitProperties() override;

    // UEdGraphNode
    virtual void AllocateDefaultPins() override;
    virtual void ReconstructNode() override;
    virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override final;
    virtual FLinearColor GetNodeTitleColor() const override final;
    virtual bool CanUserDeleteNode() const override { return true; }

    // UObject
#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};

// Pin layout helpers.
namespace TerrainPins
{
    inline FTerrainPinDesc In(FName Name) { return { Name, false, false }; }
    inline FTerrainPinDesc Optional(FName Name) { return { Name, true, false }; }
    inline FTerrainPinDesc Mask() { return { UTerrainDesignerNodeBase::MaskPinName, true, true }; }
    inline FTerrainPinDesc Out(FName Name) { return { Name, false, false }; }
    inline FTerrainPinDesc MaskOut(FName Name) { return { Name, false, true }; }
}
