// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerResultCache.h"

#include "Misc/ScopeLock.h"

FTerrainDesignerResultCache::FResult FTerrainDesignerResultCache::Find(uint32 Hash)
{
    FScopeLock ScopeLock(&Lock);
    if (FEntry* Entry = Entries.Find(Hash))
    {
        Entry->LastUse = ++UseCounter;
        return Entry->Result;
    }
    return nullptr;
}

void FTerrainDesignerResultCache::Add(uint32 Hash, const FResult& Result)
{
    if (!Result.IsValid())
    {
        return;
    }

    int64 Bytes = 0;
    for (const FTerrainHeightfield& Field : *Result)
    {
        Bytes += Field.GetMemoryBytes();
    }

    FScopeLock ScopeLock(&Lock);
    if (FEntry* Existing = Entries.Find(Hash))
    {
        TotalBytes -= Existing->Bytes;
    }
    FEntry& Entry = Entries.FindOrAdd(Hash);
    Entry.Result = Result;
    Entry.Bytes = Bytes;
    Entry.LastUse = ++UseCounter;
    TotalBytes += Bytes;

    EvictToBudget();
}

void FTerrainDesignerResultCache::Clear()
{
    FScopeLock ScopeLock(&Lock);
    Entries.Reset();
    TotalBytes = 0;
}

void FTerrainDesignerResultCache::EvictToBudget()
{
    while (TotalBytes > BudgetBytes && Entries.Num() > 1)
    {
        uint32 OldestKey = 0;
        uint64 OldestUse = MAX_uint64;
        for (const TPair<uint32, FEntry>& Pair : Entries)
        {
            if (Pair.Value.LastUse < OldestUse)
            {
                OldestUse = Pair.Value.LastUse;
                OldestKey = Pair.Key;
            }
        }
        TotalBytes -= Entries[OldestKey].Bytes;
        Entries.Remove(OldestKey);
    }
}
