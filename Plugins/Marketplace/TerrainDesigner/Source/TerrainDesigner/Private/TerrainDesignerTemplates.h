// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UEdGraph;

namespace TerrainDesignerTemplates
{
    // Fills a new graph with a complete starter terrain:
    // landmass + mountain range + hills -> stream erosion -> rivers -> lakes -> output,
    // plus grass / rock / sand / river bed / snow paint layers, grouped in comments.
    void BuildStarterGraph(UEdGraph& Graph);

    // "Game Map (Valheim-like)": walkable terrain for a 5 km / 800 m map:
    // landmass + range + hills -> stream erosion -> thermal (38 deg) -> erosion
    // (30 m features) -> rivers -> lakes -> output, plus slope / height masks
    // and grass / rock / sand / snow / river bed paint layers.
    void BuildGameMapGraph(UEdGraph& Graph);

    // Terrain Definition used by the game map template.
    inline constexpr float GameMapScaleMeters = 5000.0f;
    inline constexpr float GameMapHeightMeters = 800.0f;
}
