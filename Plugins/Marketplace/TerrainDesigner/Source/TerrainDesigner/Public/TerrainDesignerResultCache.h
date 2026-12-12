// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "TerrainDesignerHeightData.h"

// Thread-safe, memory-bounded LRU cache of node results keyed by step hash.
// Lets the editor skip unchanged upstream nodes (e.g. an expensive Erosion)
// when only a downstream parameter changes.
class TERRAINDESIGNER_API FTerrainDesignerResultCache
{
public:
    using FResult = TSharedPtr<const TArray<FTerrainHeightfield>>;

    explicit FTerrainDesignerResultCache(int64 InBudgetBytes = int64(1024) * 1024 * 1024)
        : BudgetBytes(InBudgetBytes)
    {
    }

    FResult Find(uint32 Hash);
    void Add(uint32 Hash, const FResult& Result);
    void Clear();

private:
    struct FEntry
    {
        FResult Result;
        int64 Bytes = 0;
        uint64 LastUse = 0;
    };

    void EvictToBudget();

    FCriticalSection Lock;
    TMap<uint32, FEntry> Entries;
    int64 BudgetBytes = 0;
    int64 TotalBytes = 0;
    uint64 UseCounter = 0;
};
