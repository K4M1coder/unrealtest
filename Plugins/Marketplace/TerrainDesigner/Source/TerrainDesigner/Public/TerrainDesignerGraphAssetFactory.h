// Copyright 2026 Anjo. All Rights Reserved.


#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "TerrainDesignerGraphAssetFactory.generated.h"

UCLASS()
class TERRAINDESIGNER_API UTerrainDesignerGraphAssetFactory
    : public UFactory
{
    GENERATED_BODY()

public:

    UTerrainDesignerGraphAssetFactory();

    virtual UObject* FactoryCreateNew(
        UClass* InClass,
        UObject* InParent,
        FName InName,
        EObjectFlags Flags,
        UObject* Context,
        FFeedbackContext* Warn
    ) override;

    virtual FText GetDisplayName() const override;

protected:
    // Fills a freshly created asset (Terrain Definition + graph template).
    virtual void InitializeNewAsset(class UTerrainDesignerGraphAsset& Asset, class UEdGraph& Graph) const;
};

// Same asset, started from the "Game Map (Valheim-like)" template:
// 5 km x 800 m, walkable slopes, multi-pass erosion, water and paint layers.
UCLASS()
class TERRAINDESIGNER_API UTerrainDesignerGameMapGraphFactory
    : public UTerrainDesignerGraphAssetFactory
{
    GENERATED_BODY()

public:
    virtual FText GetDisplayName() const override;

protected:
    virtual void InitializeNewAsset(class UTerrainDesignerGraphAsset& Asset, class UEdGraph& Graph) const override;
};
