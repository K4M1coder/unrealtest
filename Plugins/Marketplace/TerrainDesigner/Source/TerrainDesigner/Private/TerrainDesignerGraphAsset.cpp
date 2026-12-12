// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerGraphAsset.h"

#include "EdGraph/EdGraph.h"

#if WITH_EDITOR
void UTerrainDesignerGraphAsset::PostEditChangeProperty(
    FPropertyChangedEvent& PropertyChangedEvent
)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);

    // Settings affect evaluation; let the open editor refresh its preview.
    if (Graph)
    {
        Graph->NotifyGraphChanged();
    }
}
#endif
