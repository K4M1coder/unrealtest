// Copyright 2026 Anjo. All Rights Reserved.

#include "Hydrology/TerrainHydrology.h"

#include "TerrainDesignerOp.h"
#include "Math/RandomStream.h"

namespace
{
    const int32 NeighborDX[8] = { 1, -1, 0, 0, 1, -1, 1, -1 };
    const int32 NeighborDY[8] = { 0, 0, 1, -1, 1, -1, -1, 1 };
}

bool TerrainHydrology::ComputeDrainage(
    const FTerrainHeightfield& Heights,
    const FTerrainDesignerEvalContext& Context,
    FDrainage& Out
)
{
    const int32 Size = Heights.Size;
    const int32 Num = Heights.Num();

    Out.Filled = Heights.Data;
    Out.Receiver.Init(INDEX_NONE, Num);
    Out.Order.Reset(Num);

    // Priority queue as height buckets with FIFO lists (O(N) instead of a heap).
    // Cells inside one bucket may be popped slightly out of order, which can fill
    // a depression up to one bucket width (range / 262144) too high; drainage
    // stays valid because every receiver is visited before its donors.
    float MinH = TNumericLimits<float>::Max();
    float MaxH = TNumericLimits<float>::Lowest();
    for (const float H : Heights.Data)
    {
        MinH = FMath::Min(MinH, H);
        MaxH = FMath::Max(MaxH, H);
    }
    constexpr int32 NumBuckets = 1 << 18;
    const float BucketScale = MaxH > MinH ? (NumBuckets - 1) / (MaxH - MinH) : 0.0f;
    auto BucketOf = [&](float H) { return FMath::Clamp(int32((H - MinH) * BucketScale), 0, NumBuckets - 1); };

    TArray<int32> Head, Tail, Next;
    Head.Init(INDEX_NONE, NumBuckets);
    Tail.Init(INDEX_NONE, NumBuckets);
    Next.SetNumUninitialized(Num);
    auto Push = [&](int32 Cell)
    {
        const int32 B = BucketOf(Out.Filled[Cell]);
        Next[Cell] = INDEX_NONE;
        if (Tail[B] == INDEX_NONE)
        {
            Head[B] = Cell;
        }
        else
        {
            Next[Tail[B]] = Cell;
        }
        Tail[B] = Cell;
    };

    TBitArray<> Visited(false, Num);

    // Seed with the border: water leaves the map there.
    for (int32 I = 0; I < Size; ++I)
    {
        const int32 Border[4] = { I, (Size - 1) * Size + I, I * Size, I * Size + Size - 1 };
        for (const int32 Cell : Border)
        {
            if (!Visited[Cell])
            {
                Visited[Cell] = true;
                Push(Cell);
            }
        }
    }

    int32 Bucket = 0;
    int32 Popped = 0;
    while (true)
    {
        while (Bucket < NumBuckets && Head[Bucket] == INDEX_NONE)
        {
            ++Bucket;
        }
        if (Bucket >= NumBuckets)
        {
            break;
        }
        const int32 Cell = Head[Bucket];
        Head[Bucket] = Next[Cell];
        if (Head[Bucket] == INDEX_NONE)
        {
            Tail[Bucket] = INDEX_NONE;
        }
        Out.Order.Add(Cell);

        if ((++Popped & 0xFFFF) == 0 && Context.IsCancelled())
        {
            return false;
        }

        const float CurrentHeight = Out.Filled[Cell];
        const int32 X = Cell % Size;
        const int32 Y = Cell / Size;
        for (int32 K = 0; K < 8; ++K)
        {
            const int32 NX = X + NeighborDX[K];
            const int32 NY = Y + NeighborDY[K];
            if (NX < 0 || NY < 0 || NX >= Size || NY >= Size)
            {
                continue;
            }
            const int32 N = NY * Size + NX;
            if (Visited[N])
            {
                continue;
            }
            Visited[N] = true;
            Out.Filled[N] = FMath::Max(Out.Filled[N], CurrentHeight);
            Out.Receiver[N] = Cell;
            Push(N);
        }
    }
    return true;
}

bool TerrainHydrology::FillShallowDepressions(FTerrainHeightfield& InOutHeights, float MaxDepth,
    const FTerrainDesignerEvalContext& Context)
{
    const int32 Size = InOutHeights.Size;
    const int32 Num = InOutHeights.Num();
    if (Size < 3 || MaxDepth <= 0.0f)
    {
        return true;
    }

    // Same bucketed Priority-Flood as ComputeDrainage, without receivers.
    // Every cell's filled value is >= that of the cell it was reached from, so
    // the clamped result has no strict pits except in basins deeper than MaxDepth.
    TArray<float> Filled = InOutHeights.Data;
    float MinH = TNumericLimits<float>::Max();
    float MaxH = TNumericLimits<float>::Lowest();
    for (const float H : Filled)
    {
        MinH = FMath::Min(MinH, H);
        MaxH = FMath::Max(MaxH, H);
    }
    constexpr int32 NumBuckets = 1 << 18;
    const float BucketScale = MaxH > MinH ? (NumBuckets - 1) / (MaxH - MinH) : 0.0f;
    auto BucketOf = [&](float H) { return FMath::Clamp(int32((H - MinH) * BucketScale), 0, NumBuckets - 1); };

    TArray<int32> Head, Tail, Next;
    Head.Init(INDEX_NONE, NumBuckets);
    Tail.Init(INDEX_NONE, NumBuckets);
    Next.SetNumUninitialized(Num);
    auto Push = [&](int32 Cell)
    {
        const int32 B = BucketOf(Filled[Cell]);
        Next[Cell] = INDEX_NONE;
        if (Tail[B] == INDEX_NONE)
        {
            Head[B] = Cell;
        }
        else
        {
            Next[Tail[B]] = Cell;
        }
        Tail[B] = Cell;
    };

    TBitArray<> Visited(false, Num);
    for (int32 I = 0; I < Size; ++I)
    {
        const int32 Border[4] = { I, (Size - 1) * Size + I, I * Size, I * Size + Size - 1 };
        for (const int32 Cell : Border)
        {
            if (!Visited[Cell])
            {
                Visited[Cell] = true;
                Push(Cell);
            }
        }
    }

    int32 Bucket = 0;
    int32 Popped = 0;
    while (true)
    {
        while (Bucket < NumBuckets && Head[Bucket] == INDEX_NONE)
        {
            ++Bucket;
        }
        if (Bucket >= NumBuckets)
        {
            break;
        }
        const int32 Cell = Head[Bucket];
        Head[Bucket] = Next[Cell];
        if (Head[Bucket] == INDEX_NONE)
        {
            Tail[Bucket] = INDEX_NONE;
        }
        if ((++Popped & 0xFFFF) == 0 && Context.IsCancelled())
        {
            return false;
        }

        const float CurrentHeight = Filled[Cell];
        const int32 X = Cell % Size;
        const int32 Y = Cell / Size;
        for (int32 K = 0; K < 8; ++K)
        {
            const int32 NX = X + NeighborDX[K];
            const int32 NY = Y + NeighborDY[K];
            if (NX < 0 || NY < 0 || NX >= Size || NY >= Size)
            {
                continue;
            }
            const int32 N = NY * Size + NX;
            if (Visited[N])
            {
                continue;
            }
            Visited[N] = true;
            Filled[N] = FMath::Max(Filled[N], CurrentHeight);
            Push(N);
        }
    }

    for (int32 I = 0; I < Num; ++I)
    {
        // Exact assignment (not H + (Filled - H)): rounding would leave 1-ulp pits on filled flats.
        float& H = InOutHeights.Data[I];
        H = Filled[I] - H <= MaxDepth ? Filled[I] : H + MaxDepth;
    }
    return true;
}


void TerrainHydrology::AccumulateFlow(
    const FDrainage& Drainage,
    int32 Size,
    float CellAreaM2,
    const FTerrainHeightfield* Weights,
    TArray<float>& OutAreaM2
)
{
    const int32 Num = Size * Size;
    OutAreaM2.SetNumUninitialized(Num);
    for (int32 I = 0; I < Num; ++I)
    {
        const float W = Weights ? FMath::Clamp(Weights->Data[I], 0.0f, 1.0f) : 1.0f;
        OutAreaM2[I] = CellAreaM2 * W;
    }

    // Upstream cells first: push each cell's area to its receiver.
    for (int32 I = Drainage.Order.Num() - 1; I >= 0; --I)
    {
        const int32 Cell = Drainage.Order[I];
        const int32 Down = Drainage.Receiver[Cell];
        if (Down != INDEX_NONE)
        {
            OutAreaM2[Down] += OutAreaM2[Cell];
        }
    }
}

void TerrainHydrology::LogNormalize(TArray<float>& InOut)
{
    float MaxValue = 0.0f;
    for (float& V : InOut)
    {
        V = FMath::Loge(1.0f + FMath::Max(0.0f, V));
        MaxValue = FMath::Max(MaxValue, V);
    }
    const float Inv = MaxValue > 0.0f ? 1.0f / MaxValue : 0.0f;
    for (float& V : InOut)
    {
        V *= Inv;
    }
}

void TerrainHydrology::ShoreMask(const TArray<float>& Water, int32 Size, float WidthPixels, TArray<float>& OutShore)
{
    FTerrainHeightfield Blurred;
    Blurred.Size = Size;
    Blurred.Data = Water;
    TerrainOpUtils::GaussianBlur(Blurred, FMath::Max(0.5f, WidthPixels * 0.5f));

    OutShore.SetNumUninitialized(Water.Num());
    for (int32 I = 0; I < Water.Num(); ++I)
    {
        // Blurred edge is ~0.5 at the waterline; band decays outward.
        OutShore[I] = FMath::Clamp(Blurred.Data[I] * 2.0f, 0.0f, 1.0f) * (1.0f - FMath::Clamp(Water[I], 0.0f, 1.0f));
    }
}

void TerrainHydrology::ExtractRivers(
    const FDrainage& Drainage,
    const TArray<float>& AreaM2,
    int32 Size,
    float ThresholdM2,
    TArray<FRiverSegment>& OutSegments
)
{
    OutSegments.Reset();
    const int32 Num = Size * Size;

    // River donors per cell: 0 = source, >= 2 = confluence.
    TArray<uint8> Donors;
    Donors.SetNumZeroed(Num);
    for (int32 Cell = 0; Cell < Num; ++Cell)
    {
        const int32 Down = Drainage.Receiver[Cell];
        if (Down != INDEX_NONE && AreaM2[Cell] >= ThresholdM2 && Donors[Down] < 255)
        {
            ++Donors[Down];
        }
    }

    for (int32 Start = 0; Start < Num; ++Start)
    {
        if (AreaM2[Start] < ThresholdM2 || Donors[Start] == 1)
        {
            continue; // not a river, or the middle of a reach
        }

        FRiverSegment& Segment = OutSegments.AddDefaulted_GetRef();
        float LastBed = TNumericLimits<float>::Max();
        int32 Cell = Start;
        while (true)
        {
            LastBed = FMath::Min(LastBed, Drainage.Filled[Cell]);
            Segment.Points.Add(FVector2f(float(Cell % Size), float(Cell / Size)));
            Segment.Area.Add(AreaM2[Cell]);
            Segment.Bed.Add(LastBed);

            const int32 Down = Drainage.Receiver[Cell];
            if (Down == INDEX_NONE)
            {
                break; // reached the map edge
            }
            Cell = Down;
            if (Donors[Cell] >= 2)
            {
                // Confluence: end here; the confluence starts its own reach.
                LastBed = FMath::Min(LastBed, Drainage.Filled[Cell]);
                Segment.Points.Add(FVector2f(float(Cell % Size), float(Cell / Size)));
                Segment.Area.Add(AreaM2[Cell]);
                Segment.Bed.Add(LastBed);
                break;
            }
        }
        if (Segment.Points.Num() < 2)
        {
            OutSegments.Pop(EAllowShrinking::No);
        }
    }
}

void TerrainHydrology::SmoothPolyline(TArray<FVector2f>& Points, int32 Passes)
{
    const int32 Count = Points.Num();
    if (Count < 3)
    {
        return;
    }
    TArray<FVector2f> Temp;
    Temp.SetNumUninitialized(Count);
    for (int32 Pass = 0; Pass < Passes; ++Pass)
    {
        Temp[0] = Points[0];
        Temp[Count - 1] = Points[Count - 1];
        for (int32 I = 1; I < Count - 1; ++I)
        {
            Temp[I] = Points[I] * 0.5f + (Points[I - 1] + Points[I + 1]) * 0.25f;
        }
        Swap(Points, Temp);
    }
}

bool TerrainHydrology::BuildRiverPaths(const FTerrainHeightfield& Input, const FTerrainHeightfield* Headwaters,
    const FTerrainDesignerEvalContext& Context, const FRiverParams& Params, TArray<FRiverPath>& OutPaths)
{
    const int32 Size = Input.Size;
    const float HeightM = Context.TerrainHeightMeters;
    const float LocalWater = FMath::Clamp(Params.Water, 0.0f, 1.0f);
    const float LocalWidth = FMath::Max(1.0f, Params.WidthMeters);
    const float DepthN = FMath::Max(0.0f, Params.DepthMeters) / HeightM;
    const float LocalMeander = FMath::Clamp(Params.Meander, 0.0f, 1.0f);

    // The network is traced on a grid of at most RiverGridSize: every build at
    // or above it gets the same rivers (no metre-scale relief or flood-order
    // noise steering the channels), and 8k builds trace 16x fewer cells.
    const int32 GridSize = FMath::Min(Size, RiverGridSize);
    FTerrainDesignerEvalContext Grid = Context;
    Grid.Resolution = GridSize;
    FTerrainHeightfield SmallInput, SmallHeadwaters;
    const FTerrainHeightfield* GridInput = &Input;
    const FTerrainHeightfield* GridHeadwaters = Headwaters;
    if (GridSize != Size)
    {
        TerrainOpUtils::ResampleField(Input, GridSize, SmallInput);
        GridInput = &SmallInput;
        if (Headwaters && Headwaters->IsValid())
        {
            TerrainOpUtils::ResampleField(*Headwaters, GridSize, SmallHeadwaters);
            GridHeadwaters = &SmallHeadwaters;
        }
    }
    const float CellM = Grid.PixelSizeMeters();
    const float TargetPixelM = Context.PixelSizeMeters();
    const float GridToTarget = float(Size - 1) / float(GridSize - 1);

    FDrainage Drainage;
    if (!ComputeDrainage(*GridInput, Grid, Drainage))
    {
        return false;
    }
    TArray<float> Area;
    AccumulateFlow(Drainage, GridSize, CellM * CellM, GridHeadwaters, Area);

    // Catchment needed to start a river: 5% of the terrain (Water 0) down to 0.02% (Water 1).
    const float TotalArea = Context.TerrainScaleMeters * Context.TerrainScaleMeters;
    const float Threshold = TotalArea * FMath::Pow(10.0f, FMath::Lerp(-1.3f, -3.7f, LocalWater));

    TArray<FRiverSegment> Segments;
    ExtractRivers(Drainage, Area, GridSize, Threshold, Segments);

    // River size grows with catchment (up to 4x width, ~1.4x depth).
    auto Discharge = [Threshold](float A) { return FMath::Min(A / Threshold, 16.0f); };
    auto HalfWidthMeters = [&](float A) { return 0.5f * LocalWidth * FMath::Sqrt(Discharge(A)); };

    // D8 stair steps are removed over a fixed distance in metres (not a fixed
    // number of points), so the smoothing looks the same at every grid size.
    // Laplacian passes add ~0.5 point^2 variance each; points are ~1.2 cells apart.
    const float SmoothSigmaM = FMath::Max(0.5f * LocalWidth, 2.5f * CellM);
    const float SigmaPoints = SmoothSigmaM / (1.2f * CellM);
    const int32 SmoothPasses = FMath::Clamp(FMath::CeilToInt32(2.0f * SigmaPoints * SigmaPoints), 2, 256);

    OutPaths.Reset(Segments.Num());
    for (FRiverSegment& Segment : Segments)
    {
        if (Context.IsCancelled())
        {
            return false;
        }
        TArray<FVector2f>& Points = Segment.Points; // grid cells
        const int32 Count = Points.Num();

        // Meander phase from where the reach starts (in UV), not from the order
        // reaches are found in: the same reach meanders the same way at any size.
        const FVector2f StartUV = Points[0] / float(GridSize - 1);
        const uint32 StartKey = HashCombine(uint32(FMath::RoundToInt32(StartUV.X * 1024.0f)), uint32(FMath::RoundToInt32(StartUV.Y * 1024.0f)));
        FRandomStream Random(int32(HashCombine(Params.Seed, StartKey)));

        // 1. Remove D8 stair steps.
        SmoothPolyline(Points, SmoothPasses);

        // 2. Meanders on gentle reaches; zero at both ends keeps confluences connected.
        //    Wavelength, amplitude and the slope / direction window are in metres.
        if (LocalMeander > 0.0f && Count >= 4)
        {
            TArray<float> Arc; // grid cells
            Arc.SetNumUninitialized(Count);
            Arc[0] = 0.0f;
            for (int32 I = 1; I < Count; ++I)
            {
                Arc[I] = Arc[I - 1] + FVector2f::Distance(Points[I], Points[I - 1]);
            }
            const float Length = Arc[Count - 1];
            TArray<FVector2f> Displaced = Points;
            float Phase = Random.FRandRange(0.0f, UE_TWO_PI);
            for (int32 I = 1; I < Count - 1; ++I)
            {
                const float WidthCells = 2.0f * HalfWidthMeters(Segment.Area[I]) / CellM;
                const float Wavelength = FMath::Max(6.0f, 11.0f * WidthCells); // natural meander wavelength
                Phase += UE_TWO_PI * (Arc[I] - Arc[I - 1]) / Wavelength;

                // Window of a quarter wavelength each way (at least 3 cells).
                const float Window = FMath::Max(3.0f, 0.25f * Wavelength);
                int32 I0 = I, I1 = I;
                while (I0 > 0 && Arc[I] - Arc[I0] < Window)
                {
                    --I0;
                }
                while (I1 < Count - 1 && Arc[I1] - Arc[I] < Window)
                {
                    ++I1;
                }
                const float Run = FMath::Max(1e-3f, Arc[I1] - Arc[I0]) * CellM;
                const float Grade = (Segment.Bed[I0] - Segment.Bed[I1]) * HeightM / Run;
                const float Lowland = 1.0f - FMath::SmoothStep(0.01f, 0.06f, Grade);

                const float Taper = FMath::SmoothStep(0.0f, Wavelength, Arc[I]) * FMath::SmoothStep(0.0f, Wavelength, Length - Arc[I]);
                FVector2f Tangent = Points[I1] - Points[I0];
                Tangent.Normalize();
                const FVector2f Normal(-Tangent.Y, Tangent.X);
                Displaced[I] = Points[I] + Normal * (FMath::Sin(Phase) * 1.2f * WidthCells * LocalMeander * Lowland * Taper);
            }
            Points = MoveTemp(Displaced);
            SmoothPolyline(Points, FMath::Max(2, SmoothPasses / 3));
        }

        FRiverPath& Path = OutPaths.AddDefaulted_GetRef();
        Path.Points = MoveTemp(Points);
        for (FVector2f& P : Path.Points)
        {
            P *= GridToTarget; // grid cells -> target pixels
        }
        Path.Bed = MoveTemp(Segment.Bed);
        Path.HalfWidthPx.SetNumUninitialized(Count);
        Path.DepthN.SetNumUninitialized(Count);
        for (int32 I = 0; I < Count; ++I)
        {
            Path.HalfWidthPx[I] = FMath::Max(0.7f, HalfWidthMeters(Segment.Area[I]) / TargetPixelM);
            Path.DepthN[I] = DepthN * FMath::Pow(Discharge(Segment.Area[I]), 0.125f);
        }
    }
    return true;
}
