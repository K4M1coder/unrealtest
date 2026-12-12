// Copyright 2026 Anjo. All Rights Reserved.

// Automation tests for level-space rasterization and UE Water shape extraction.

#include "Misc/AutomationTest.h"

#include "Export/TerrainDesignerExport.h"
#include "Level/TerrainDesignerLevelSpace.h"
#include "Nodes/TerrainDesignerPrimitiveNodes.h"
#include "Nodes/TerrainDesignerSimulationNodes.h"
#include "Nodes/TerrainDesignerWaterNodes.h"
#include "TerrainDesignerCompute.h"
#include "TerrainDesignerOp.h"
#include "Tasks/Task.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
    FTerrainDesignerEvalContext MakeContext(int32 Res)
    {
        FTerrainDesignerEvalContext Context;
        Context.Resolution = Res;
        Context.TerrainScaleMeters = 2000.0f;
        Context.TerrainHeightMeters = 500.0f;
        return Context;
    }

    // Water outside (bWaterOutside) or inside a centered circle.
    FTerrainHeightfield CircleMask(int32 Res, float RadiusPx, bool bWaterOutside)
    {
        FTerrainHeightfield Mask;
        Mask.Initialize(Res);
        const float Half = 0.5f * (Res - 1);
        for (int32 Y = 0; Y < Res; ++Y)
        {
            for (int32 X = 0; X < Res; ++X)
            {
                const bool bInside = FVector2f(X - Half, Y - Half).Size() < RadiusPx;
                Mask.Data[Y * Res + X] = bInside != bWaterOutside ? 1.0f : 0.0f;
            }
        }
        return Mask;
    }

    // Largest deviation of the outline vertices from the expected radius (meters).
    float RadiusError(const TArray<FVector2f>& Outline, float RadiusMeters)
    {
        float MaxError = 0.0f;
        for (const FVector2f& P : Outline)
        {
            MaxError = FMath::Max(MaxError, FMath::Abs(P.Size() - RadiusMeters));
        }
        return MaxError;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerShapeTest, "TerrainDesigner.Shapes",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerShapeTest::RunTest(const FString& Parameters)
{
    const int32 Res = 257;
    const FTerrainDesignerEvalContext Context = MakeContext(Res);
    const float PixelM = Context.PixelSizeMeters();
    const float Half = 0.5f * (Res - 1);

    // Two splines: every pixel reports the nearest one and the distance to it.
    {
        TArray<TerrainDesignerLevel::FPolyline> Lines;
        for (const float Y : { -500.0f, 500.0f })
        {
            TerrainDesignerLevel::FPolyline& Line = Lines.AddDefaulted_GetRef();
            Line.Points = { FVector3f(-800.0f, Y, 0.0f), FVector3f(800.0f, Y, 0.0f) };
        }
        TArray<float> Distance, Along;
        TArray<int32> Index;
        TerrainDesignerLevel::RasterizeDistance(Lines, Context, 300.0f, Distance, &Along, nullptr, &Index);

        auto PixelAt = [&](float XM, float YM) { return FMath::RoundToInt32(YM / PixelM + Half) * Res + FMath::RoundToInt32(XM / PixelM + Half); };
        const int32 A = PixelAt(0.0f, -450.0f);
        const int32 B = PixelAt(400.0f, 520.0f);
        const int32 Far = PixelAt(0.0f, 0.0f);
        TestEqual(TEXT("Pixel near first spline uses it"), Index[A], 0);
        TestEqual(TEXT("Pixel near second spline uses it"), Index[B], 1);
        TestTrue(TEXT("Distance to first spline ~50 m"), FMath::IsNearlyEqual(Distance[A], 50.0f, PixelM));
        TestTrue(TEXT("Distance to second spline ~20 m"), FMath::IsNearlyEqual(Distance[B], 20.0f, PixelM));
        TestTrue(TEXT("Along on second spline ~0.75"), FMath::IsNearlyEqual(Along[B], 0.75f, 0.02f));
        TestTrue(TEXT("Beyond max distance is empty"), Distance[Far] > 1e30f);
    }

    // Sea around a round island: the ocean spline follows the coast.
    {
        const float RadiusPx = 80.0f;
        const FTerrainHeightfield Water = CircleMask(Res, RadiusPx, true);
        TArray<TerrainDesignerExport::FLakeShape> Oceans;
        TestTrue(TEXT("Sea shape built"), TerrainDesignerExport::BuildSeaShape(Water, Context, 42.0f, Oceans));
        TestEqual(TEXT("One ocean"), Oceans.Num(), 1);
        if (Oceans.Num() == 1)
        {
            const float Error = RadiusError(Oceans[0].Outline, RadiusPx * PixelM);
            AddInfo(FString::Printf(TEXT("Ocean: %d points, max radius error %.1f m (pixel %.1f m)"), Oceans[0].Outline.Num(), Error, PixelM));
            TestTrue(TEXT("Ocean outline within 3 px of the coast"), Error < 3.0f * PixelM);
            TestTrue(TEXT("Ocean outline has a useful number of points"), Oceans[0].Outline.Num() >= 8 && Oceans[0].Outline.Num() <= 256);
            TestEqual(TEXT("Ocean level"), Oceans[0].LevelMeters, 42.0f);
        }

        // No water: nothing to export.
        TArray<TerrainDesignerExport::FLakeShape> None;
        TestTrue(TEXT("Dry map handled"), TerrainDesignerExport::BuildSeaShape(CircleMask(Res, 1000.0f, false), Context, 0.0f, None));
        TestEqual(TEXT("Dry map has no ocean"), None.Num(), 0);
    }

    // Lake in a bowl: outline follows the water mask, level is the spill height.
    {
        const float RadiusPx = 40.0f;
        FTerrainHeightfield Terrain;
        Terrain.Initialize(Res);
        for (int32 Y = 0; Y < Res; ++Y)
        {
            for (int32 X = 0; X < Res; ++X)
            {
                const float R = FVector2f(X - Half, Y - Half).Size();
                Terrain.Data[Y * Res + X] = R < 60.0f ? 0.2f + 0.3f * (R / 60.0f) : 0.5f - 0.002f * (R - 60.0f);
            }
        }
        const FTerrainHeightfield Water = CircleMask(Res, RadiusPx, false);
        TArray<TerrainDesignerExport::FLakeShape> Lakes;
        TestTrue(TEXT("Lake shapes built"), TerrainDesignerExport::BuildLakeShapes(Terrain, Water, Context, 10.0f, Lakes));
        TestEqual(TEXT("One lake"), Lakes.Num(), 1);
        if (Lakes.Num() == 1)
        {
            const float Error = RadiusError(Lakes[0].Outline, RadiusPx * PixelM);
            AddInfo(FString::Printf(TEXT("Lake: %d points, max radius error %.1f m, level %.1f m"), Lakes[0].Outline.Num(), Error, Lakes[0].LevelMeters));
            TestTrue(TEXT("Lake outline within 3 px of the shore"), Error < 3.0f * PixelM);
            // Rim of the bowl is at 0.5 * 500 m + 10 m base.
            TestTrue(TEXT("Lake level is the spill height"), FMath::IsNearlyEqual(Lakes[0].LevelMeters, 260.0f, 2.0f));
        }
    }
    return true;
}


// ---------------------------------------------------------------------------
// Terrain quality: erosion must stay smooth and resolution independent.
// Run: UnrealEditor-Cmd <project> -ExecCmds="Automation RunTests TerrainDesigner.ErosionSmoothness; Quit"
// ---------------------------------------------------------------------------

namespace TerrainQuality
{
    FTerrainDesignerEvalContext GameContext(int32 Res)
    {
        FTerrainDesignerEvalContext Context;
        Context.Resolution = Res;
        Context.TerrainScaleMeters = 5000.0f;
        Context.TerrainHeightMeters = 2600.0f;
        return Context;
    }

    bool Run(const UTerrainDesignerNodeBase* Node, const FTerrainDesignerEvalContext& Context,
        TArray<const FTerrainHeightfield*> Inputs, TArray<FTerrainHeightfield>& Outputs)
    {
        TSharedPtr<FTerrainOp> Op = Node->CreateOp();
        if (!Op.IsValid())
        {
            return false;
        }
        Inputs.SetNum(Node->GetInputPins().Num());
        Outputs.Reset();
        Outputs.SetNum(Node->GetNumOpOutputs());
        FString Error;
        return Op->Execute(Context, Inputs, Outputs, Error);
    }

    struct FStats
    {
        double PitRatio = 0.0;     // strict local minima (lower than all 8 neighbours) / interior pixels
        int32 Pits = 0;
        int32 Pits1cm = 0;  // pits deeper than 1 cm
        int32 Pits10cm = 0; // pits deeper than 10 cm
        double LaplacianP99 = 0.0; // meters
        double LaplacianMax = 0.0; // meters
    };

    FStats Measure(const FTerrainHeightfield& F, float HeightM)
    {
        FStats S;
        const int32 N = F.Size;
        TArray<float> Lap;
        Lap.Reserve((N - 2) * (N - 2));
        for (int32 Y = 1; Y < N - 1; ++Y)
        {
            for (int32 X = 1; X < N - 1; ++X)
            {
                const float H = F.Get(X, Y);
                float Lowest = TNumericLimits<float>::Max();
                bool bPit = true;
                for (int32 DY = -1; DY <= 1 && bPit; ++DY)
                {
                    for (int32 DX = -1; DX <= 1; ++DX)
                    {
                        if (DX || DY) { Lowest = FMath::Min(Lowest, F.Get(X + DX, Y + DY)); }
                        if ((DX || DY) && F.Get(X + DX, Y + DY) <= H)
                        {
                            bPit = false;
                            break;
                        }
                    }
                }
                S.Pits += bPit ? 1 : 0;
                if (bPit)
                {
                    const float Depth = (Lowest - H) * HeightM;
                    S.Pits1cm += Depth > 0.01f ? 1 : 0;
                    S.Pits10cm += Depth > 0.1f ? 1 : 0;
                }
                const float L = F.Get(X - 1, Y) + F.Get(X + 1, Y) + F.Get(X, Y - 1) + F.Get(X, Y + 1) - 4.0f * H;
                Lap.Add(FMath::Abs(L) * HeightM);
            }
        }
        Lap.Sort();
        S.PitRatio = double(S.Pits) / double(Lap.Num());
        S.LaplacianP99 = Lap[FMath::FloorToInt32(0.99 * (Lap.Num() - 1))];
        S.LaplacianMax = Lap.Last();
        return S;
    }

    // RMS of (High downsampled to Low's size) - Low, normalized units.
    double RmsDiff(const FTerrainHeightfield& Low, const FTerrainHeightfield& High)
    {
        FTerrainHeightfield Down;
        TerrainOpUtils::ResampleField(High, Low.Size, Down);
        double Sum = 0.0;
        for (int32 I = 0; I < Low.Num(); ++I)
        {
            Sum += FMath::Square(double(Down.Data[I]) - double(Low.Data[I]));
        }
        return FMath::Sqrt(Sum / Low.Num());
    }

    // p99 and max of |A - B|, normalized units.
    void ChangeStats(const FTerrainHeightfield& A, const FTerrainHeightfield& B, double& OutP99, double& OutMax)
    {
        TArray<float> D;
        D.SetNumUninitialized(A.Num());
        for (int32 I = 0; I < A.Num(); ++I)
        {
            D[I] = FMath::Abs(A.Data[I] - B.Data[I]);
        }
        D.Sort();
        OutP99 = D[FMath::FloorToInt32(0.99 * (D.Num() - 1))];
        OutMax = D.Last();
    }

    double MeanAbsDiff(const FTerrainHeightfield& A, const FTerrainHeightfield& B)
    {
        double Sum = 0.0;
        for (int32 I = 0; I < A.Num(); ++I)
        {
            Sum += FMath::Abs(double(A.Data[I]) - double(B.Data[I]));
        }
        return Sum / A.Num();
    }

    // 8-connected components of Mask > 0.5.
    int32 CountRegions(const FTerrainHeightfield& Mask)
    {
        const int32 N = Mask.Size;
        TArray<uint8> Seen;
        Seen.SetNumZeroed(Mask.Num());
        TArray<int32> Stack;
        int32 Count = 0;
        for (int32 Start = 0; Start < Mask.Num(); ++Start)
        {
            if (Seen[Start] || Mask.Data[Start] <= 0.5f)
            {
                continue;
            }
            ++Count;
            Seen[Start] = 1;
            Stack.Add(Start);
            while (!Stack.IsEmpty())
            {
                const int32 I = Stack.Pop(EAllowShrinking::No);
                const int32 X = I % N, Y = I / N;
                for (int32 DY = -1; DY <= 1; ++DY)
                {
                    for (int32 DX = -1; DX <= 1; ++DX)
                    {
                        const int32 NX = X + DX, NY = Y + DY;
                        if (NX < 0 || NY < 0 || NX >= N || NY >= N)
                        {
                            continue;
                        }
                        const int32 J = NY * N + NX;
                        if (!Seen[J] && Mask.Data[J] > 0.5f)
                        {
                            Seen[J] = 1;
                            Stack.Add(J);
                        }
                    }
                }
            }
        }
        return Count;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerErosionSmoothnessTest, "TerrainDesigner.ErosionSmoothness",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerErosionSmoothnessTest::RunTest(const FString& Parameters)
{
    using namespace TerrainQuality;

    UTerrainDesignerMountainNode* Mountain = NewObject<UTerrainDesignerMountainNode>();
    Mountain->Smoothness = 1.0f;
    UTerrainDesignerErosionNode* Erosion = NewObject<UTerrainDesignerErosionNode>();
    Erosion->Duration = 0.2f;
    UTerrainDesignerLakesNode* Lakes = NewObject<UTerrainDesignerLakesNode>();

    const float HeightM = GameContext(513).TerrainHeightMeters;
    TMap<int32, FTerrainHeightfield> Inputs, Eroded;
    for (const int32 Res : { 513, 1025, 2049 })
    {
        const FTerrainDesignerEvalContext Context = GameContext(Res);
        TArray<FTerrainHeightfield> MountainOut, ErosionOut;
        if (!TestTrue(FString::Printf(TEXT("Mountain %d ran"), Res), Run(Mountain, Context, {}, MountainOut))
            || !TestTrue(FString::Printf(TEXT("Erosion %d ran"), Res), Run(Erosion, Context, { &MountainOut[0], nullptr }, ErosionOut)))
        {
            return false;
        }

        const FStats Before = Measure(MountainOut[0], HeightM);
        const FStats After = Measure(ErosionOut[0], HeightM);
        const double MeanChangeM = MeanAbsDiff(MountainOut[0], ErosionOut[0]) * HeightM;
        double ChangeP99, ChangeMax;
        ChangeStats(MountainOut[0], ErosionOut[0], ChangeP99, ChangeMax);
        AddInfo(FString::Printf(TEXT("%4d: pixel %.2f m | before: pits %d (%.4f%%, >1cm %d, >10cm %d), lap p99 %.2f m, max %.2f m | after: pits %d (%.4f%%, >1cm %d, >10cm %d), lap p99 %.2f m, max %.2f m | mean change %.2f m, p99 %.2f m, max %.2f m"),
            Res, Context.PixelSizeMeters(), Before.Pits, Before.PitRatio * 100.0, Before.Pits1cm, Before.Pits10cm, Before.LaplacianP99, Before.LaplacianMax,
            After.Pits, After.PitRatio * 100.0, After.Pits1cm, After.Pits10cm, After.LaplacianP99, After.LaplacianMax, MeanChangeM, ChangeP99 * HeightM, ChangeMax * HeightM));

        TestTrue(FString::Printf(TEXT("%d: single-pixel pits < 0.05%%"), Res), After.PitRatio < 0.0005);
        TestTrue(FString::Printf(TEXT("%d: Laplacian p99 < 3 m"), Res), After.LaplacianP99 < 3.0);
        TestTrue(FString::Printf(TEXT("%d: erosion changed the terrain (mean > 0.5 m)"), Res), MeanChangeM > 0.5);

        // Same criteria on the GPU path (used by the editor when available).
        if (TerrainDesignerCompute::IsAvailable())
        {
            FTerrainDesignerEvalContext GpuContext = Context;
            GpuContext.bUseGPU = true;
            TArray<FTerrainHeightfield> GpuOut;
            bool bGpuOk = false;
            UE::Tasks::Launch(UE_SOURCE_LOCATION, [&]() { bGpuOk = Run(Erosion, GpuContext, { &MountainOut[0], nullptr }, GpuOut); }).Wait();
            if (TestTrue(FString::Printf(TEXT("GPU erosion %d ran"), Res), bGpuOk))
            {
                const FStats Gpu = Measure(GpuOut[0], HeightM);
                const double GpuChangeM = MeanAbsDiff(MountainOut[0], GpuOut[0]) * HeightM;
                AddInfo(FString::Printf(TEXT("%4d GPU: pits %d (%.4f%%), lap p99 %.2f m, max %.2f m | mean change %.2f m"),
                    Res, Gpu.Pits, Gpu.PitRatio * 100.0, Gpu.LaplacianP99, Gpu.LaplacianMax, GpuChangeM));
                TestTrue(FString::Printf(TEXT("%d GPU: single-pixel pits < 0.05%%"), Res), Gpu.PitRatio < 0.0005);
                TestTrue(FString::Printf(TEXT("%d GPU: Laplacian p99 < 3 m"), Res), Gpu.LaplacianP99 < 3.0);
                TestTrue(FString::Printf(TEXT("%d GPU: change close to CPU"), Res), GpuChangeM > MeanChangeM * 0.5 && GpuChangeM < MeanChangeM * 2.0);
            }
        }

        if (Res == 513)
        {
            TArray<FTerrainHeightfield> LakesOut;
            if (TestTrue(TEXT("Lakes ran"), Run(Lakes, Context, { &ErosionOut[0], nullptr }, LakesOut)))
            {
                const int32 NumLakes = CountRegions(LakesOut[1]);
                AddInfo(FString::Printf(TEXT("513: %d lakes after erosion"), NumLakes));
                TestTrue(TEXT("513: fewer than 50 lakes"), NumLakes < 50);
            }
        }
        Inputs.Add(Res, MoveTemp(MountainOut[0]));
        Eroded.Add(Res, MoveTemp(ErosionOut[0]));
    }

    const double InputRms = RmsDiff(Inputs[513], Inputs[2049]);
    const double ErodedRms = RmsDiff(Eroded[513], Eroded[2049]);
    AddInfo(FString::Printf(TEXT("513 vs 2049 RMS: input %.4f%% (%.2f m), eroded %.4f%% (%.2f m)"),
        InputRms * 100.0, InputRms * HeightM, ErodedRms * 100.0, ErodedRms * HeightM));
    TestTrue(TEXT("513 vs 2049 eroded RMS < 1% of terrain height"), ErodedRms < 0.01);
    return true;
}

#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "TerrainDesignerGraphAsset.h"
#include "EdGraph/EdGraph.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerErosionMigrationTest, "TerrainDesigner.ErosionMigration",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerErosionMigrationTest::RunTest(const FString& Parameters)
{
    // Legacy value in a fresh node: PostLoad maps it and clears it.
    UTerrainDesignerErosionNode* Node = NewObject<UTerrainDesignerErosionNode>();
    Node->ErosionScale = 10000.0f;
    Node->PostLoad();
    TestEqual(TEXT("Legacy 10000 -> 60 m"), Node->FeatureScale, 60.0f);
    TestEqual(TEXT("Legacy value cleared"), Node->ErosionScale, 0.0f);

    // Project graphs saved before Feature Scale (optional: only if present).
    for (const TCHAR* Path : { TEXT("/Game/TerrainGraphs/MyFirstTerrain.MyFirstTerrain"), TEXT("/Game/TerrainGraphs/TestTerrain02.TestTerrain02") })
    {
        const UTerrainDesignerGraphAsset* Asset = LoadObject<UTerrainDesignerGraphAsset>(nullptr, Path);
        if (!Asset || !Asset->Graph)
        {
            continue;
        }
        for (const UEdGraphNode* GraphNode : Asset->Graph->Nodes)
        {
            if (const UTerrainDesignerErosionNode* Erosion = Cast<UTerrainDesignerErosionNode>(GraphNode))
            {
                AddInfo(FString::Printf(TEXT("%s: Erosion node Feature Scale %.1f m (legacy %.0f)"), Path, Erosion->FeatureScale, Erosion->ErosionScale));
                TestTrue(TEXT("Loaded Feature Scale in range"), Erosion->FeatureScale >= 5.0f && Erosion->FeatureScale <= 200.0f);
                TestEqual(TEXT("Loaded legacy value cleared"), Erosion->ErosionScale, 0.0f);
            }
        }
    }
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Nodes/TerrainDesignerLandformNodes.h"

// Band-limited noise: a 513 preview must match a 2049 build (downsampled).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerNoiseBandLimitTest, "TerrainDesigner.NoiseBandLimit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerNoiseBandLimitTest::RunTest(const FString& Parameters)
{
    using namespace TerrainQuality;

    auto Compare = [&](const UTerrainDesignerNodeBase* Node, const FString& Name, double& OutRms) -> bool
    {
        TArray<FTerrainHeightfield> Low, High;
        if (!TestTrue(Name + TEXT(" 513 ran"), Run(Node, GameContext(513), {}, Low))
            || !TestTrue(Name + TEXT(" 2049 ran"), Run(Node, GameContext(2049), {}, High)))
        {
            return false;
        }
        OutRms = RmsDiff(Low[0], High[0]);
        const FStats Stats = Measure(High[0], GameContext(2049).TerrainHeightMeters);
        AddInfo(FString::Printf(TEXT("%-28s 513 vs 2049 RMS %.4f%% | 2049 lap p99 %.2f m"), *Name, OutRms * 100.0, Stats.LaplacianP99));
        return true;
    };

    // Acceptance: Perlin Scale 2000 m, 16 octaves.
    for (const ETerrainNoiseType Type : { ETerrainNoiseType::Fbm, ETerrainNoiseType::Ridged, ETerrainNoiseType::Billow })
    {
        UTerrainDesignerPerlinNode* Perlin = NewObject<UTerrainDesignerPerlinNode>();
        Perlin->ScaleMeters = 2000.0f;
        Perlin->Octaves = 16;
        Perlin->Type = Type;
        double Rms = 0.0;
        const FString Name = FString::Printf(TEXT("Perlin 2000 m x16 (%s)"), *UEnum::GetDisplayValueAsText(Type).ToString());
        if (Compare(Perlin, Name, Rms))
        {
            TestTrue(Name + TEXT(": RMS < 0.5%"), Rms < 0.005);
        }
    }

    // Primitives (informational + same bound).
    UTerrainDesignerMountainNode* Mountain = NewObject<UTerrainDesignerMountainNode>();
    UTerrainDesignerMountainRangeNode* Range = NewObject<UTerrainDesignerMountainRangeNode>();
    UTerrainDesignerHillsNode* Hills = NewObject<UTerrainDesignerHillsNode>();
    for (const TPair<const UTerrainDesignerNodeBase*, FString>& Item : TArray<TPair<const UTerrainDesignerNodeBase*, FString>>{
        { Mountain, TEXT("Mountain (default)") }, { Range, TEXT("Mountain Range (default)") }, { Hills, TEXT("Hills (default)") } })
    {
        double Rms = 0.0;
        if (Compare(Item.Key, Item.Value, Rms))
        {
            TestTrue(Item.Value + TEXT(": RMS < 0.5%"), Rms < 0.005);
        }
    }
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
// Lakes: depressions below Min Area / Min Depth are filled, real basins stay lakes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerLakesPrefillTest, "TerrainDesigner.LakesPrefill",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerLakesPrefillTest::RunTest(const FString& Parameters)
{
    using namespace TerrainQuality;
    const int32 Res = 513;
    const FTerrainDesignerEvalContext Context = GameContext(Res); // 9.77 m pixels, 2600 m height
    const float HeightM = Context.TerrainHeightMeters;

    // Tilted plane (drains to the border) with a big bowl (r = 300 m, 20 m deep)
    // and a small pit (r = 30 m, 5 m deep, ~2800 m2 < Min Area 20000 m2).
    FTerrainHeightfield Terrain;
    Terrain.Initialize(Res);
    const FVector2f Big(150.0f, 256.0f), Small(380.0f, 256.0f);
    for (int32 Y = 0; Y < Res; ++Y)
    {
        for (int32 X = 0; X < Res; ++X)
        {
            const float PX = Context.PixelSizeMeters();
            float H = 300.0f + 0.02f * X * PX;
            const float DB = FVector2f::Distance(FVector2f(X, Y), Big) * PX;
            const float DS = FVector2f::Distance(FVector2f(X, Y), Small) * PX;
            H -= DB < 300.0f ? 20.0f * (1.0f - FMath::Square(DB / 300.0f)) : 0.0f;
            H -= DS < 30.0f ? 5.0f * (1.0f - FMath::Square(DS / 30.0f)) : 0.0f;
            Terrain.Data[Y * Res + X] = H / HeightM;
        }
    }

    UTerrainDesignerLakesNode* Lakes = NewObject<UTerrainDesignerLakesNode>();
    TArray<FTerrainHeightfield> Out;
    if (!TestTrue(TEXT("Lakes ran"), Run(Lakes, Context, { &Terrain, nullptr }, Out)))
    {
        return false;
    }
    const int32 SmallI = int32(Small.Y) * Res + int32(Small.X);
    const int32 BigI = int32(Big.Y) * Res + int32(Big.X);
    const float SmallRaise = (Out[0].Data[SmallI] - Terrain.Data[SmallI]) * HeightM;
    AddInfo(FString::Printf(TEXT("lakes %d, small pit raised %.2f m, big bowl water %.0f"),
        CountRegions(Out[1]), SmallRaise, Out[1].Data[BigI]));
    TestEqual(TEXT("Only the big bowl is a lake"), CountRegions(Out[1]), 1);
    TestTrue(TEXT("Big bowl is water"), Out[1].Data[BigI] > 0.5f);
    TestTrue(TEXT("Small pit is not water"), Out[1].Data[SmallI] < 0.5f);
    TestTrue(TEXT("Small pit is filled (~5 m)"), SmallRaise > 4.0f && SmallRaise < 5.5f);
    TestTrue(TEXT("Big bowl bed kept (no fill without Fill With Water)"), FMath::IsNearlyEqual(Out[0].Data[BigI], Terrain.Data[BigI]));
    return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Nodes/TerrainDesignerFlattenNode.h"
#include "TerrainDesignerGraphEvaluator.h"
#include "TerrainDesignerGraphSchema.h"
#include "TerrainDesignerPlayability.h"
#include "TerrainDesignerTemplates.h"

// Game map template: walkable terrain; Flatten Area; Walkable colors.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerPlayabilityTest, "TerrainDesigner.Playability",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerPlayabilityTest::RunTest(const FString& Parameters)
{
    using namespace TerrainQuality;
    namespace TP = TerrainDesignerPlayability;

    auto MakeGraph = [](bool bGameMap)
    {
        UEdGraph* Graph = NewObject<UEdGraph>(GetTransientPackage());
        Graph->Schema = UTerrainDesignerGraphSchema::StaticClass();
        Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);
        if (bGameMap)
        {
            TerrainDesignerTemplates::BuildGameMapGraph(*Graph);
        }
        else
        {
            TerrainDesignerTemplates::BuildStarterGraph(*Graph);
        }
        return Graph;
    };

    // Game map template at its Terrain Definition (5000 m / 800 m).
    UEdGraph* GameMap = MakeGraph(true);
    for (const int32 Res : { 1025, 2017 })
    {
        FTerrainDesignerEvalContext Context;
        Context.Resolution = Res;
        Context.TerrainScaleMeters = TerrainDesignerTemplates::GameMapScaleMeters;
        Context.TerrainHeightMeters = TerrainDesignerTemplates::GameMapHeightMeters;
        FTerrainHeightfield Result;
        FString Error;
        const double Start = FPlatformTime::Seconds();
        if (!TestTrue(FString::Printf(TEXT("Game map %d evaluated (%s)"), Res, *Error),
            FTerrainDesignerGraphEvaluator::Evaluate(GameMap, Context, Result, Error)))
        {
            return false;
        }
        const TP::FStats S = TP::Compute(Result, Context);
        const FStats Q = Measure(Result, Context.TerrainHeightMeters);
        float MinV, MaxV;
        Result.GetMinMax(MinV, MaxV);
        AddInfo(FString::Printf(TEXT("Game map %d (%.1f s): <35 %.1f%%, 35-45 %.1f%%, >45 %.1f%%, mean %.1f, max %.1f deg | relief %.0f..%.0f m | pits %d, lap p99 %.2f m"),
            Res, FPlatformTime::Seconds() - Start, S.EasyPercent, S.MediumPercent, S.SteepPercent, S.MeanSlope, S.MaxSlope,
            MinV * Context.TerrainHeightMeters, MaxV * Context.TerrainHeightMeters, Q.Pits, Q.LaplacianP99));
        TestTrue(FString::Printf(TEXT("Game map %d: >= 70%% below 35 deg"), Res), S.EasyPercent >= TP::TargetEasyPercent);
        TestTrue(FString::Printf(TEXT("Game map %d: < 10%% above 45 deg"), Res), S.SteepPercent < TP::TargetSteepMaxPercent);
        TestTrue(FString::Printf(TEXT("Game map %d: no warning"), Res), S.GetWarning().IsEmpty());
        TestTrue(FString::Printf(TEXT("Game map %d: has real relief (> 150 m)"), Res), (MaxV - MinV) * Context.TerrainHeightMeters > 150.0f);
    }

    // Reference: the classic starter at the plan's old settings (5000 m / 2600 m) should warn.
    {
        FTerrainDesignerEvalContext Context = GameContext(1025);
        FTerrainHeightfield Result;
        FString Error;
        if (TestTrue(TEXT("Starter evaluated"), FTerrainDesignerGraphEvaluator::Evaluate(MakeGraph(false), Context, Result, Error)))
        {
            const TP::FStats S = TP::Compute(Result, Context);
            AddInfo(FString::Printf(TEXT("Starter @2600 m, 1025: <35 %.1f%%, >45 %.1f%% | %s"),
                S.EasyPercent, S.SteepPercent, *S.GetWarning()));
        }
    }

    // Flatten Area: a disc on a mountain becomes level; far terrain is untouched.
    {
        const int32 Res = 513;
        const FTerrainDesignerEvalContext Context = GameContext(Res);
        UTerrainDesignerMountainNode* Mountain = NewObject<UTerrainDesignerMountainNode>();
        TArray<FTerrainHeightfield> MountainOut;
        Run(Mountain, Context, {}, MountainOut);

        FTerrainHeightfield Disc;
        Disc.Initialize(Res);
        const FVector2f Center(200.0f, 256.0f);
        const float RadiusPx = 15.0f; // ~150 m
        for (int32 Y = 0; Y < Res; ++Y)
        {
            for (int32 X = 0; X < Res; ++X)
            {
                Disc.Data[Y * Res + X] = FVector2f::Distance(FVector2f(X, Y), Center) < RadiusPx ? 1.0f : 0.0f;
            }
        }
        UTerrainDesignerFlattenNode* Flatten = NewObject<UTerrainDesignerFlattenNode>();
        TArray<FTerrainHeightfield> FlatOut;
        if (TestTrue(TEXT("Flatten ran"), Run(Flatten, Context, { &MountainOut[0], &Disc }, FlatOut)))
        {
            float InMin = 1e9f, InMax = -1e9f, OutMin = 1e9f, OutMax = -1e9f, MaxSlope = 0.0f;
            double FarChange = 0.0;
            for (int32 Y = 0; Y < Res; ++Y)
            {
                for (int32 X = 0; X < Res; ++X)
                {
                    const int32 I = Y * Res + X;
                    const float D = FVector2f::Distance(FVector2f(X, Y), Center);
                    if (D < RadiusPx - 1.0f)
                    {
                        InMin = FMath::Min(InMin, MountainOut[0].Data[I]);
                        InMax = FMath::Max(InMax, MountainOut[0].Data[I]);
                        OutMin = FMath::Min(OutMin, FlatOut[0].Data[I]);
                        OutMax = FMath::Max(OutMax, FlatOut[0].Data[I]);
                    }
                    if (D > RadiusPx + 15.0f)
                    {
                        FarChange = FMath::Max(FarChange, double(FMath::Abs(FlatOut[0].Data[I] - MountainOut[0].Data[I])));
                    }
                    if (D < RadiusPx + 8.0f)
                    {
                        float GX, GY;
                        FlatOut[0].Gradient(X, Y, GX, GY);
                        MaxSlope = FMath::Max(MaxSlope, Context.SlopeDegrees(GX, GY));
                    }
                }
            }
            const float HeightM = Context.TerrainHeightMeters;
            AddInfo(FString::Printf(TEXT("Flatten: inside range %.1f m -> %.3f m, far change %.4f m, max slope in/around area %.1f deg"),
                (InMax - InMin) * HeightM, (OutMax - OutMin) * HeightM, FarChange * HeightM, MaxSlope));
            TestTrue(TEXT("Flatten: area is level (< 0.1 m)"), (OutMax - OutMin) * HeightM < 0.1f);
            TestTrue(TEXT("Flatten: far terrain unchanged"), FarChange * HeightM < 0.01);
            TestTrue(TEXT("Flatten: area mask output"), FlatOut[1].Data[int32(Center.Y) * Res + int32(Center.X)] > 0.99f);
        }
    }

    // Walkable colors.
    TestTrue(TEXT("Walkable: 20 deg green"), TP::WalkableColor(20.0f).G > TP::WalkableColor(20.0f).R);
    TestTrue(TEXT("Walkable: 40 deg yellow"), TP::WalkableColor(40.0f).R > 0.5f && TP::WalkableColor(40.0f).G > 0.5f);
    TestTrue(TEXT("Walkable: 60 deg red"), TP::WalkableColor(60.0f).R > 0.5f && TP::WalkableColor(60.0f).G < 0.2f);
    return true;
}
#endif

// ---------------------------------------------------------------------------
// Faz 4: PCG integration
// ---------------------------------------------------------------------------
#include "Nodes/TerrainDesignerPlacementNode.h"
#include "Nodes/TerrainDesignerPaintLayerNode.h"
#include "Landscape/TerrainDesignerLandscapeWriter.h"
#include "PCG/TerrainDesignerPCG.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "PCGGraph.h"
#include "PCGNode.h"
#include "PCGPin.h"
#include "PCGEdge.h"
#include "Elements/Metadata/PCGAttributeRemap.h"
#include "Elements/PCGDensityFilter.h"
#include "Elements/PCGSelfPruning.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Elements/PCGSurfaceSampler.h"
#include "Elements/PCGTypedGetter.h"
#include "MeshSelectors/PCGMeshSelectorWeighted.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerPlacementMasksTest, "TerrainDesigner.PlacementMasks",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerPlacementMasksTest::RunTest(const FString& Parameters)
{
    using namespace TerrainQuality;
    const int32 Res = 1025;
    FTerrainDesignerEvalContext Context = GameContext(Res);
    Context.TerrainHeightMeters = 800.0f;
    Context.bUseGPU = false;

    UTerrainDesignerMountainNode* Mountain = NewObject<UTerrainDesignerMountainNode>(GetTransientPackage());
    UTerrainDesignerErosionNode* Erosion = NewObject<UTerrainDesignerErosionNode>(GetTransientPackage());
    Erosion->Duration = 0.1f;
    TArray<FTerrainHeightfield> M, E;
    if (!TestTrue(TEXT("Mountain"), Run(Mountain, Context, {}, M)) || !TestTrue(TEXT("Erosion"), Run(Erosion, Context, { &M[0] }, E)))
    {
        return false;
    }
    // Water: a disc in the south-west quarter.
    FTerrainHeightfield Water;
    Water.Initialize(Res);
    for (int32 Y = 0; Y < Res; ++Y)
    {
        for (int32 X = 0; X < Res; ++X)
        {
            Water.Data[Y * Res + X] = FVector2f(X - Res * 0.3f, Y - Res * 0.7f).Size() < Res * 0.08f ? 1.0f : 0.0f;
        }
    }

    UTerrainDesignerPlacementNode* Node = NewObject<UTerrainDesignerPlacementNode>(GetTransientPackage());
    TArray<FTerrainHeightfield> P;
    const double Start = FPlatformTime::Seconds();
    if (!TestTrue(TEXT("Placement ran"), Run(Node, Context, { &E[0], &E[1], &E[2], &E[3], &Water, nullptr }, P)))
    {
        return false;
    }
    const double Seconds = FPlatformTime::Seconds() - Start;
    TestEqual(TEXT("5 outputs"), P.Num(), 5);
    const FTerrainHeightfield& Tree = P[0];
    const FTerrainHeightfield& Rock = P[1];
    const FTerrainHeightfield& Ore = P[2];
    const FTerrainHeightfield& Grass = P[3];
    const FTerrainHeightfield& NoSpawn = P[4];

    FTerrainDesignerEvalContext SizeContext = Context;
    SizeContext.Resolution = Res;
    const float Half = 0.5f * Node->SlopeFalloff + 0.01f;
    int32 Bad[6] = {}; // range, tree slope, rock slope, ore slope, grass slope, water
    double Sum[4] = {};
    int32 OreCells = 0, NumWater = 0;
    int32 SteepCells = 0;
    double RockOnSteep = 0.0;
    for (int32 Y = 0; Y < Res; ++Y)
    {
        for (int32 X = 0; X < Res; ++X)
        {
            const int32 I = Y * Res + X;
            float GX, GY;
            E[0].Gradient(X, Y, GX, GY);
            const float Slope = SizeContext.SlopeDegrees(GX, GY);
            for (const FTerrainHeightfield* F : { &Tree, &Rock, &Ore, &Grass, &NoSpawn })
            {
                Bad[0] += F->Data[I] < 0.0f || F->Data[I] > 1.0f;
            }
            Bad[1] += Tree.Data[I] > 0.0f && Slope > Node->TreeMaxSlope + Half;
            Bad[2] += Rock.Data[I] > 0.0f && Slope < Node->RockMinSlope - Half;
            Bad[3] += Ore.Data[I] > 0.0f && (Slope < Node->OreMinSlope - Half || Slope > Node->OreMaxSlope + Half);
            Bad[4] += Grass.Data[I] > 0.0f && Slope > Node->GrassMaxSlope + Half;
            if (Water.Data[I] > 0.5f)
            {
                ++NumWater;
                Bad[5] += Tree.Data[I] > 0.0f || Rock.Data[I] > 0.0f || Ore.Data[I] > 0.0f || Grass.Data[I] > 0.0f || NoSpawn.Data[I] < 1.0f;
            }
            Sum[0] += Tree.Data[I];
            Sum[1] += Rock.Data[I];
            Sum[2] += Ore.Data[I];
            Sum[3] += Grass.Data[I];
            OreCells += Ore.Data[I] > 0.5f;
            if (Slope > Node->RockMinSlope + Half)
            {
                ++SteepCells;
                RockOnSteep += Rock.Data[I];
            }
        }
    }
    const double Num = double(Res) * Res;
    FTerrainHeightfield OreMask;
    OreMask.Initialize(Res);
    for (int32 I = 0; I < OreMask.Num(); ++I)
    {
        OreMask.Data[I] = Ore.Data[I] > 0.5f ? 1.0f : 0.0f;
    }
    const int32 OreIslands = CountRegions(OreMask);

    // Main flow lines stay free of trees.
    TArray<float> FlowSorted = E[1].Data;
    FlowSorted.Sort();
    const float FlowCut = FlowSorted[FMath::FloorToInt32(0.97 * (FlowSorted.Num() - 1))]; // well inside the top 5 %
    double TreeOnStreams = 0.0;
    int32 StreamCells = 0;
    for (int32 I = 0; I < E[1].Num(); ++I)
    {
        if (E[1].Data[I] >= FlowCut && E[1].Data[I] > 0.0f)
        {
            TreeOnStreams += Tree.Data[I];
            ++StreamCells;
        }
    }
    const double TreeOnStreamsMean = StreamCells ? TreeOnStreams / StreamCells : 0.0;

    AddInfo(FString::Printf(TEXT("Placement %d (%.2f s): tree %.1f%%, rock %.1f%%, ore %.2f%% (%d islands), grass %.1f%% | tree on top-3%% flow %.3f | violations range %d, tree %d, rock %d, ore %d, grass %d, water %d/%d"),
        Res, Seconds, Sum[0] / Num * 100.0, Sum[1] / Num * 100.0, OreCells / Num * 100.0, OreIslands, Sum[3] / Num * 100.0,
        TreeOnStreamsMean, Bad[0], Bad[1], Bad[2], Bad[3], Bad[4], Bad[5], NumWater));

    TestEqual(TEXT("All masks in 0..1"), Bad[0], 0);
    TestEqual(TEXT("No trees above max slope"), Bad[1], 0);
    TestEqual(TEXT("No rocks below min slope"), Bad[2], 0);
    TestEqual(TEXT("No ore outside the slope band"), Bad[3], 0);
    TestEqual(TEXT("No grass above max slope"), Bad[4], 0);
    TestEqual(TEXT("Nothing spawns in water, NoSpawn = 1 there"), Bad[5], 0);
    TestTrue(TEXT("Trees cover a real share (> 10 %)"), Sum[0] / Num > 0.10);
    TestTrue(TEXT("Grass covers most gentle ground (> 30 %)"), Sum[3] / Num > 0.30);
    const double RockShareOfSteep = SteepCells ? RockOnSteep / SteepCells : 0.0;
    AddInfo(FString::Printf(TEXT("Steep ground (> %.1f deg): %.2f%% of the map, rock density there %.2f"),
        Node->RockMinSlope + Half, SteepCells / Num * 100.0, RockShareOfSteep));
    TestTrue(TEXT("Steep ground exists in the test terrain"), SteepCells > 0);
    TestTrue(TEXT("Rocks cover steep ground (mean density > 0.3)"), RockShareOfSteep > 0.3);
    TestTrue(TEXT("Ore is sparse (0.01 .. 3 %)"), OreCells / Num > 0.0001 && OreCells / Num < 0.03);
    TestTrue(TEXT("Ore forms separate islands (>= 5)"), OreIslands >= 5);
    TestTrue(TEXT("Main flow lines nearly free of trees (< 0.05)"), TreeOnStreamsMean < 0.05);

    // Deterministic; seed moves the ore.
    TArray<FTerrainHeightfield> P2, P3;
    Run(Node, Context, { &E[0], &E[1], &E[2], &E[3], &Water, nullptr }, P2);
    Node->Seed = 7;
    Run(Node, Context, { &E[0], &E[1], &E[2], &E[3], &Water, nullptr }, P3);
    TestTrue(TEXT("Deterministic"), MeanAbsDiff(P[2], P2[2]) == 0.0 && MeanAbsDiff(P[0], P2[0]) == 0.0);
    TestTrue(TEXT("Seed changes ore spots"), MeanAbsDiff(P[2], P3[2]) > 1e-4);

    // Exclude input (e.g. Flatten Area) ends up in NoSpawn and clears the others.
    FTerrainHeightfield Exclude;
    Exclude.Initialize(Res);
    for (int32 Y = Res / 2; Y < Res / 2 + 50; ++Y)
    {
        for (int32 X = Res / 2; X < Res / 2 + 50; ++X)
        {
            Exclude.Data[Y * Res + X] = 1.0f;
        }
    }
    TArray<FTerrainHeightfield> P4;
    Run(Node, Context, { &E[0], &E[1], &E[2], &E[3], &Water, &Exclude }, P4);
    int32 ExcludeBad = 0;
    for (int32 I = 0; I < Exclude.Num(); ++I)
    {
        if (Exclude.Data[I] > 0.5f)
        {
            ExcludeBad += P4[0].Data[I] > 0.0f || P4[1].Data[I] > 0.0f || P4[2].Data[I] > 0.0f || P4[4].Data[I] < 1.0f;
        }
    }
    TestEqual(TEXT("Exclude area: no trees / rocks / ore, NoSpawn = 1"), ExcludeBad, 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerLayerWeightsTest, "TerrainDesigner.LayerWeights",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerLayerWeightsTest::RunTest(const FString& Parameters)
{
    namespace LW = TerrainDesignerLandscapeWriter;
    const int32 Size = 65;
    auto Layer = [Size](const TCHAR* Name, int32 Order, bool bBlended, TFunction<float(int32, int32)> Fn)
    {
        LW::FPaintLayer L;
        L.Name = Name;
        L.Order = Order;
        L.bWeightBlended = bBlended;
        L.Mask.Initialize(Size);
        for (int32 Y = 0; Y < Size; ++Y)
        {
            for (int32 X = 0; X < Size; ++X)
            {
                L.Mask.Data[Y * Size + X] = Fn(X, Y);
            }
        }
        return L;
    };
    TArray<LW::FPaintLayer> Layers;
    Layers.Add(Layer(TEXT("TreeDensity"), 10, false, [](int32 X, int32) { return X / 64.0f; }));
    Layers.Add(Layer(TEXT("Grass"), 0, true, [](int32, int32) { return 0.3f; }));
    Layers.Add(Layer(TEXT("Rock"), 1, true, [](int32, int32 Y) { return Y / 64.0f; }));
    Layers.Add(Layer(TEXT("OreSpots"), 12, false, [](int32 X, int32 Y) { return (X + Y) % 2 ? 1.0f : 0.0f; }));

    TArray<TArray<uint8>> Weights;
    LW::ComputeLayerWeights(Layers, Size, Weights);
    int32 SumBad = 0, DensityBad = 0;
    int32 Grass = INDEX_NONE, Rock = INDEX_NONE, Tree = INDEX_NONE, Ore = INDEX_NONE;
    for (int32 L = 0; L < Layers.Num(); ++L)
    {
        const FName N = Layers[L].Name;
        Grass = N == TEXT("Grass") ? L : Grass;
        Rock = N == TEXT("Rock") ? L : Rock;
        Tree = N == TEXT("TreeDensity") ? L : Tree;
        Ore = N == TEXT("OreSpots") ? L : Ore;
    }
    for (int32 I = 0; I < Size * Size; ++I)
    {
        SumBad += FMath::Abs(int32(Weights[Grass][I]) + int32(Weights[Rock][I]) - 255) > 1;
        DensityBad += FMath::Abs(int32(Weights[Tree][I]) - FMath::RoundToInt32(Layers[Tree].Mask.Data[I] * 255.0f)) > 0;
        DensityBad += FMath::Abs(int32(Weights[Ore][I]) - FMath::RoundToInt32(Layers[Ore].Mask.Data[I] * 255.0f)) > 0;
    }
    AddInfo(FString::Printf(TEXT("Layer weights: blended sum errors %d, density layer errors %d"), SumBad, DensityBad));
    TestEqual(TEXT("Weight-blended layers sum to 255 (density layers do not take a share)"), SumBad, 0);
    TestEqual(TEXT("Density layers are written as their mask"), DensityBad, 0);
    TestTrue(TEXT("Grass is the base (bottom row is all grass)"), Weights[Grass][0] == 255);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerMaskTexturesTest, "TerrainDesigner.MaskTextures",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerMaskTexturesTest::RunTest(const FString& Parameters)
{
    UPackage* GraphPackage = CreatePackage(TEXT("/Temp/TerrainDesignerTests/G_MaskTest"));
    UTerrainDesignerGraphAsset* Asset = NewObject<UTerrainDesignerGraphAsset>(GraphPackage, TEXT("G_MaskTest"), RF_Transient);

    auto Field = [](int32 Size)
    {
        FTerrainHeightfield F;
        F.Initialize(Size);
        for (int32 I = 0; I < F.Num(); ++I)
        {
            F.Data[I] = float(I % Size) / float(Size - 1);
        }
        F.Data[0] = 0.123456f;
        return F;
    };
    TArray<TerrainDesignerExport::FMaskLayer> Masks;
    Masks.Add({ TEXT("Tree8"), Field(513), false, false });
    Masks.Add({ TEXT("Tree16"), Field(513), true, false });
    Masks.Add({ TEXT("Mips"), Field(513), true, true });
    Masks.Add({ TEXT("MipsPow2"), Field(512), false, true });
    FString Message;
    if (!TestTrue(TEXT("Textures created"), TerrainDesignerExport::CreateMaskTextures(Asset, Masks, Message)))
    {
        return false;
    }
    auto Find = [](const TCHAR* Name)
    {
        const FString Path = FString::Printf(TEXT("/Temp/TerrainDesignerTests/G_MaskTest_Masks/T_G_MaskTest_%s.T_G_MaskTest_%s"), Name, Name);
        return FindObject<UTexture2D>(nullptr, *Path);
    };
    UTexture2D* T8 = Find(TEXT("Tree8"));
    UTexture2D* T16 = Find(TEXT("Tree16"));
    UTexture2D* TMips = Find(TEXT("Mips"));
    UTexture2D* TPow2 = Find(TEXT("MipsPow2"));
    if (!TestTrue(TEXT("Asset names: <Graph>_Masks/T_<Graph>_<Name>"), T8 && T16 && TMips && TPow2))
    {
        return false;
    }
    TestEqual(TEXT("8-bit source is G8"), int32(T8->Source.GetFormat()), int32(TSF_G8));
    TestEqual(TEXT("8-bit: no mips"), int32(T8->MipGenSettings), int32(TMGS_NoMipmaps));
    TestEqual(TEXT("16-bit source is G16"), int32(T16->Source.GetFormat()), int32(TSF_G16));
    TestEqual(TEXT("Grayscale compression"), int32(T16->CompressionSettings), int32(TC_Grayscale));
    TestFalse(TEXT("Linear (not sRGB)"), bool(T16->SRGB));
    uint16 First = 0;
    {
        const uint8* Data = T16->Source.LockMipReadOnly(0);
        if (Data)
        {
            FMemory::Memcpy(&First, Data, sizeof(uint16));
        }
        T16->Source.UnlockMip(0);
    }
    const float Value16 = First / 65535.0f;
    TestTrue(TEXT("16-bit keeps precision (< 1e-4)"), FMath::Abs(Value16 - 0.123456f) < 1e-4f);
    TestTrue(TEXT("Mips: generated"), TMips->MipGenSettings != TMGS_NoMipmaps && TPow2->MipGenSettings != TMGS_NoMipmaps);
    TestEqual(TEXT("NPOT + mips: stretched to power of two"), int32(TMips->PowerOfTwoMode), int32(ETexturePowerOfTwoSetting::StretchToPowerOfTwo));
    TestEqual(TEXT("POT + mips: kept"), int32(TPow2->PowerOfTwoMode), int32(ETexturePowerOfTwoSetting::None));
    AddInfo(FString::Printf(TEXT("Mask textures: G8 / G16 ok, 16-bit value %.6f (8-bit step %.4f), mips %d / %d"),
        Value16, 1.0f / 255.0f, TMips->GetNumMips(), TPow2->GetNumMips()));

    for (UTexture2D* T : { T8, T16, TMips, TPow2 })
    {
        T->ClearFlags(RF_Public | RF_Standalone);
        T->MarkAsGarbage();
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerPCGGraphTest, "TerrainDesigner.PCGGraph",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerPCGGraphTest::RunTest(const FString& Parameters)
{
    // Writes the shipped sample graph into the plugin content, then checks the saved asset.
    FString Message;
    const bool bSaved = TerrainDesignerPCG::CreateScatterGraphAsset(Message);
    TestTrue(FString::Printf(TEXT("Sample graph saved (%s)"), *Message), bSaved);
    FString Filename;
    FPackageName::TryConvertLongPackageNameToFilename(TerrainDesignerPCG::ScatterGraphPackage, Filename, FPackageName::GetAssetPackageExtension());
    TestTrue(FString::Printf(TEXT("File exists: %s"), *Filename), IFileManager::Get().FileExists(*Filename));

    const FString ObjectPath = FString(TerrainDesignerPCG::ScatterGraphPackage) + TEXT(".") + FPackageName::GetShortName(TerrainDesignerPCG::ScatterGraphPackage);
    UPCGGraph* Graph = LoadObject<UPCGGraph>(nullptr, *ObjectPath);
    if (!TestNotNull(TEXT("Graph loads"), Graph))
    {
        return false;
    }

    auto Upstream = [](const UPCGNode* Node, FName Pin) -> const UPCGNode*
    {
        const UPCGPin* In = Node ? Node->GetInputPin(Pin) : nullptr;
        if (!In || In->Edges.Num() != 1)
        {
            return nullptr;
        }
        const UPCGPin* Other = In->Edges[0]->GetOtherPin(In);
        return Other ? Other->Node.Get() : nullptr;
    };

    int32 Landscapes = 0, Spawners = 0, Chains = 0;
    TSet<FName> Layers;
    const UPCGNode* LandscapeNode = nullptr;
    for (const UPCGNode* Node : Graph->GetNodes())
    {
        if (const UPCGGetLandscapeSettings* S = Cast<UPCGGetLandscapeSettings>(Node->GetSettings()))
        {
            ++Landscapes;
            LandscapeNode = Node;
            TestTrue(TEXT("Landscape layer weights sampled"), S->SamplingProperties.bGetLayerWeights);
        }
    }
    for (const UPCGNode* Node : Graph->GetNodes())
    {
        const UPCGStaticMeshSpawnerSettings* Spawn = Cast<UPCGStaticMeshSpawnerSettings>(Node->GetSettings());
        if (!Spawn)
        {
            continue;
        }
        ++Spawners;
        const UPCGMeshSelectorWeighted* Selector = Cast<UPCGMeshSelectorWeighted>(Spawn->MeshSelectorParameters);
        TestTrue(TEXT("Spawner has a placeholder mesh"), Selector && Selector->MeshEntries.Num() == 1
            && !Selector->MeshEntries[0].Descriptor.StaticMesh.IsNull());

        // Spawner <- Self Pruning <- Density Filter <- Remap <- Surface Sampler <- Get Landscape Data.
        const UPCGNode* Prune = Upstream(Node, PCGPinConstants::DefaultInputLabel);
        const UPCGNode* Filter = Upstream(Prune, PCGPinConstants::DefaultInputLabel);
        const UPCGNode* Remap = Upstream(Filter, PCGPinConstants::DefaultInputLabel);
        const UPCGNode* Sampler = Upstream(Remap, PCGPinConstants::DefaultInputLabel);
        const UPCGNode* Source = Upstream(Sampler, PCGSurfaceSamplerConstants::SurfaceLabel);
        const UPCGAttributeRemapSettings* R = Remap ? Cast<UPCGAttributeRemapSettings>(Remap->GetSettings()) : nullptr;
        const bool bChain = Prune && Cast<UPCGSelfPruningSettings>(Prune->GetSettings())
            && Filter && Cast<UPCGDensityFilterSettings>(Filter->GetSettings())
            && R && R->OutputTarget.GetSelection() == EPCGAttributePropertySelection::Property
            && R->OutputTarget.GetPointProperty() == EPCGPointProperties::Density
            && Sampler && Cast<UPCGSurfaceSamplerSettings>(Sampler->GetSettings())
            && Source == LandscapeNode;
        if (bChain)
        {
            ++Chains;
            Layers.Add(R->InputSource.GetAttributeName());
        }
    }
    AddInfo(FString::Printf(TEXT("PCG graph: %d nodes, %d landscape getter, %d spawners, %d complete chains, layers: %s"),
        Graph->GetNodes().Num(), Landscapes, Spawners, Chains,
        *FString::JoinBy(Layers, TEXT(", "), [](FName N) { return N.ToString(); })));
    TestEqual(TEXT("One Get Landscape Data"), Landscapes, 1);
    TestEqual(TEXT("Three spawners"), Spawners, 3);
    TestEqual(TEXT("Three complete chains"), Chains, 3);
    TestTrue(TEXT("Reads TreeDensity / RockOutcrop / OreSpots"), Layers.Contains(TerrainDesignerPCG::TreeLayer)
        && Layers.Contains(TerrainDesignerPCG::RockLayer) && Layers.Contains(TerrainDesignerPCG::OreLayer));

    // The game map template writes exactly these layers as density (non weight-blended) layers.
    UEdGraph* GameMap = NewObject<UEdGraph>(GetTransientPackage());
    GameMap->Schema = UTerrainDesignerGraphSchema::StaticClass();
    GameMap->GetSchema()->CreateDefaultNodesForGraph(*GameMap);
    TerrainDesignerTemplates::BuildGameMapGraph(*GameMap);
    TSet<FName> DensityLayers;
    int32 PlacementNodes = 0, ConnectedDensity = 0;
    for (const UEdGraphNode* Node : GameMap->Nodes)
    {
        PlacementNodes += Node->IsA<UTerrainDesignerPlacementNode>();
        if (const UTerrainDesignerPaintLayerNode* L = Cast<UTerrainDesignerPaintLayerNode>(Node))
        {
            if (!L->bWeightBlended)
            {
                DensityLayers.Add(L->LayerName);
                const UEdGraphPin* Pin = L->FindPin(UTerrainDesignerNodeBase::MaskPinName, EGPD_Input);
                ConnectedDensity += Pin && Pin->LinkedTo.Num() == 1 && Pin->LinkedTo[0]->GetOwningNode()->IsA<UTerrainDesignerPlacementNode>();
            }
        }
    }
    TestEqual(TEXT("Game map has a Placement Masks node"), PlacementNodes, 1);
    TestTrue(TEXT("Game map density layers match the PCG graph"), DensityLayers.Num() == 3 && DensityLayers.Includes(Layers));
    TestEqual(TEXT("Density layers fed by Placement Masks"), ConnectedDensity, 3);

    // The game map still evaluates with the extra nodes.
    FTerrainDesignerEvalContext Context;
    Context.Resolution = 513;
    Context.TerrainScaleMeters = TerrainDesignerTemplates::GameMapScaleMeters;
    Context.TerrainHeightMeters = TerrainDesignerTemplates::GameMapHeightMeters;
    FTerrainHeightfield Result;
    FString Error;
    const bool bEvaluated = FTerrainDesignerGraphEvaluator::Evaluate(GameMap, Context, Result, Error);
    TestTrue(FString::Printf(TEXT("Game map evaluates (%s)"), *Error), bEvaluated);
    return true;
}

// ---------------------------------------------------------------------------
// Largest landscapes Unreal supports (8129 / 8161)
// ---------------------------------------------------------------------------
#include "Nodes/TerrainDesignerMaskExportNode.h"
#include "Editor.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "HAL/PlatformMemory.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerMaxResolutionTest, "TerrainDesigner.MaxResolution",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerMaxResolutionTest::RunTest(const FString& Parameters)
{
    namespace LW = TerrainDesignerLandscapeWriter;

    // 1. Component layouts within the Landscape tool's limits
    //    (whole components below 8192 vertices, at most 256 components per side).
    for (const ETerrainDesignerResolution R : { ETerrainDesignerResolution::R4033, ETerrainDesignerResolution::R8129, ETerrainDesignerResolution::R8161 })
    {
        const int32 Size = TerrainDesignerResolutionToInt(R);
        int32 Quads = 0, Sections = 0, Components = 0;
        const bool bLayout = LW::GetLandscapeLayout(Size, Quads, Sections, Components);
        TestTrue(FString::Printf(TEXT("%d: landscape layout exists"), Size), bLayout);
        const int32 QuadsPerComponent = Quads * Sections;
        TestEqual(FString::Printf(TEXT("%d: components x quads + 1 = size"), Size), Components * QuadsPerComponent + 1, Size);
        TestTrue(FString::Printf(TEXT("%d: below 8192 vertices, <= 256 components"), Size),
            Components <= FMath::Min(256, 8191 / FMath::Max(1, QuadsPerComponent)));
        AddInfo(FString::Printf(TEXT("Layout %d: %d x %d components, %d quads x %dx%d sections"), Size, Components, Components, Quads, Sections, Sections));
    }

    // 2. Game map at 8161 over 10 km: output + every paint layer / mask export in one pass.
    UEdGraph* Graph = NewObject<UEdGraph>(GetTransientPackage());
    Graph->Schema = UTerrainDesignerGraphSchema::StaticClass();
    Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);
    TerrainDesignerTemplates::BuildGameMapGraph(*Graph);

    FTerrainDesignerEvalContext Context;
    Context.Resolution = 8161;
    Context.TerrainScaleMeters = 10000.0f;
    Context.TerrainHeightMeters = 1000.0f;
    Context.bUseGPU = true;

    TArray<FTerrainCompiledGraph> Compiled;
    Compiled.SetNum(1);
    FString Error;
    if (!TestTrue(TEXT("Output compiles"), FTerrainDesignerGraphEvaluator::Compile(Graph, nullptr, 0, Context, Compiled[0], Error)))
    {
        return false;
    }
    TArray<FString> LayerNames;
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        UTerrainDesignerNodeBase* Layer = Cast<UTerrainDesignerPaintLayerNode>(Node);
        if (!Layer)
        {
            Layer = Cast<UTerrainDesignerMaskExportNode>(Node);
        }
        if (Layer)
        {
            FTerrainCompiledGraph& Job = Compiled.AddDefaulted_GetRef();
            TestTrue(TEXT("Layer compiles"), FTerrainDesignerGraphEvaluator::Compile(Graph, Layer, 0, Context, Job, Error));
            LayerNames.Add(Layer->GetTerrainNodeTitle().ToString());
        }
    }
    TArray<const FTerrainCompiledGraph*> Jobs;
    int32 SeparateSteps = 0;
    for (const FTerrainCompiledGraph& Job : Compiled)
    {
        Jobs.Add(&Job);
        SeparateSteps += Job.Steps.Num();
    }

    const FPlatformMemoryStats Before = FPlatformMemory::GetStats();
    const double Start = FPlatformTime::Seconds();
    TArray<FTerrainExecuteResult> Results;
    const bool bOk = FTerrainDesignerGraphEvaluator::ExecuteMulti(Jobs, Context, nullptr, Results, Error, [](int32, int32, const FString&) {});
    const double Seconds = FPlatformTime::Seconds() - Start;
    const FPlatformMemoryStats After = FPlatformMemory::GetStats();
    if (!TestTrue(FString::Printf(TEXT("8161 game map evaluates (%s)"), *Error), bOk))
    {
        return false;
    }
    int32 ValidTargets = 0;
    for (const FTerrainExecuteResult& R : Results)
    {
        ValidTargets += R.Target.IsValid() && R.Target.Size == 8161;
    }
    const double FieldMB = double(Context.Resolution) * Context.Resolution * sizeof(float) / (1024.0 * 1024.0);
    const double PeakGB = double(After.PeakUsedPhysical) / (1024.0 * 1024.0 * 1024.0);
    const double BeforeGB = double(Before.UsedPhysical) / (1024.0 * 1024.0 * 1024.0);
    const TerrainDesignerPlayability::FStats Stats = TerrainDesignerPlayability::Compute(Results[0].Target, Context);
    AddInfo(FString::Printf(TEXT("8161 / 10 km (%.2f m/px): %.1f s, %d jobs, %d steps computed (separately %d), field %.0f MB, memory before %.1f GB, process peak %.1f GB | <35 %.1f%%, >45 %.1f%%"),
        Context.PixelSizeMeters(), Seconds, Jobs.Num(), Results[0].Computed, SeparateSteps, FieldMB, BeforeGB, PeakGB,
        Stats.EasyPercent, Stats.SteepPercent));
    TestEqual(TEXT("Every job got its 8161 result"), ValidTargets, Jobs.Num());
    TestTrue(TEXT("Shared steps run once"), Results[0].Computed < SeparateSteps);
    TestTrue(TEXT("Fits in memory (process peak < 24 GB)"), PeakGB < 24.0);

    // 3. A real 8161 landscape in the editor world (heights only), then removed again.
    UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!World)
    {
        AddWarning(TEXT("No editor world: landscape creation skipped."));
        return true;
    }
    UPackage* Package = CreatePackage(TEXT("/Temp/TerrainDesignerTests/G_MaxRes"));
    UTerrainDesignerGraphAsset* Asset = NewObject<UTerrainDesignerGraphAsset>(Package, TEXT("G_MaxRes"), RF_Transient);
    Asset->TerrainScaleMeters = Context.TerrainScaleMeters;
    Asset->TerrainHeightMeters = Context.TerrainHeightMeters;
    Asset->bRegeneratePCGAfterLandscapeUpdate = false;
    TArray<LW::FPaintLayer> NoLayers;
    const double LandscapeStart = FPlatformTime::Seconds();
    const LW::FResult Written = LW::CreateOrUpdate(Asset, Results[0].Target, Context, NoLayers);
    const double LandscapeSeconds = FPlatformTime::Seconds() - LandscapeStart;
    ALandscape* Landscape = Asset->TargetLandscape.Get();
    AddInfo(FString::Printf(TEXT("Landscape 8161: %.1f s, size %d, created %d, resampled %d: %s"),
        LandscapeSeconds, Written.Size, Written.bCreated, Written.bResampled, *Written.Message));
    TestTrue(TEXT("Landscape created"), Written.bSuccess && Written.bCreated && Landscape != nullptr);
    TestEqual(TEXT("Landscape is 8161 x 8161"), Written.Size, 8161);
    TestFalse(TEXT("No resampling needed"), Written.bResampled);
    if (Landscape)
    {
        if (ULandscapeInfo* Info = Landscape->GetLandscapeInfo())
        {
            FIntRect Extent;
            if (Info->GetLandscapeExtent(Extent))
            {
                TestEqual(TEXT("Landscape extent: 8160 quads"), Extent.Width(), 8160);
            }
            TArray<ALandscapeProxy*> Proxies;
            Info->ForEachLandscapeProxy([&Proxies](ALandscapeProxy* Proxy) { Proxies.Add(Proxy); return true; });
            for (ALandscapeProxy* Proxy : Proxies)
            {
                if (Proxy != Landscape)
                {
                    World->DestroyActor(Proxy);
                }
            }
        }
        World->DestroyActor(Landscape);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Water stays the same between a 2017 and a 4033 build
// ---------------------------------------------------------------------------
namespace
{
    // Node and output index feeding an input pin.
    bool FindInputSource(UEdGraphNode* Node, FName PinName, UTerrainDesignerNodeBase*& OutNode, int32& OutOutput)
    {
        UEdGraphPin* Pin = Node->FindPin(PinName, EGPD_Input);
        if (!Pin || Pin->LinkedTo.IsEmpty())
        {
            return false;
        }
        UEdGraphPin* Source = Pin->LinkedTo[0];
        OutNode = Cast<UTerrainDesignerNodeBase>(Source->GetOwningNode());
        OutOutput = 0;
        for (UEdGraphPin* P : Source->GetOwningNode()->Pins)
        {
            if (P == Source)
            {
                break;
            }
            OutOutput += P->Direction == EGPD_Output;
        }
        return OutNode != nullptr;
    }

    // 8-connected regions with Mask >= 0.5 and at least MinPixels.
    int32 CountRegions(const FTerrainHeightfield& Mask, int32 MinPixels)
    {
        const int32 Size = Mask.Size;
        TBitArray<> Seen(false, Mask.Num());
        TArray<int32> Stack;
        int32 Count = 0;
        for (int32 Start = 0; Start < Mask.Num(); ++Start)
        {
            if (Seen[Start] || Mask.Data[Start] < 0.5f)
            {
                continue;
            }
            int32 Pixels = 0;
            Seen[Start] = true;
            Stack.Add(Start);
            while (!Stack.IsEmpty())
            {
                const int32 C = Stack.Pop(EAllowShrinking::No);
                ++Pixels;
                const int32 X = C % Size, Y = C / Size;
                for (int32 DY = -1; DY <= 1; ++DY)
                {
                    for (int32 DX = -1; DX <= 1; ++DX)
                    {
                        const int32 NX = X + DX, NY = Y + DY;
                        if (NX >= 0 && NY >= 0 && NX < Size && NY < Size)
                        {
                            const int32 N = NY * Size + NX;
                            if (!Seen[N] && Mask.Data[N] >= 0.5f)
                            {
                                Seen[N] = true;
                                Stack.Add(N);
                            }
                        }
                    }
                }
            }
            Count += Pixels >= MinPixels;
        }
        return Count;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerWaterConsistencyTest, "TerrainDesigner.WaterConsistency",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerWaterConsistencyTest::RunTest(const FString& Parameters)
{
    UEdGraph* Graph = NewObject<UEdGraph>(GetTransientPackage());
    Graph->Schema = UTerrainDesignerGraphSchema::StaticClass();
    Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);
    TerrainDesignerTemplates::BuildGameMapGraph(*Graph);

    UTerrainDesignerRiversNode* Rivers = nullptr;
    UTerrainDesignerLakesNode* Lakes = nullptr;
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        Rivers = Rivers ? Rivers : Cast<UTerrainDesignerRiversNode>(Node);
        Lakes = Lakes ? Lakes : Cast<UTerrainDesignerLakesNode>(Node);
    }
    UTerrainDesignerNodeBase* RiverSource = nullptr;
    int32 RiverSourceOutput = 0;
    if (!TestTrue(TEXT("Game map has Rivers and Lakes"), Rivers && Lakes
        && FindInputSource(Rivers, UTerrainDesignerNodeBase::InputPinName, RiverSource, RiverSourceOutput)))
    {
        return false;
    }

    struct FRun
    {
        FTerrainDesignerEvalContext Context;
        FTerrainHeightfield RiverInput, Carved, RiverMask, LakeMask;
        TArray<TerrainHydrology::FRiverPath> Paths;
        TerrainDesignerExport::FWaterShapes Shapes;
        double Seconds = 0.0;
    };
    TArray<FRun> Runs;
    for (const int32 Resolution : { 2017, 4033 })
    {
        FRun& Run = Runs.AddDefaulted_GetRef();
        Run.Context.Resolution = Resolution;
        Run.Context.TerrainScaleMeters = 8000.0f;
        Run.Context.TerrainHeightMeters = 800.0f;
        Run.Context.bUseGPU = true;

        TArray<FTerrainCompiledGraph> Compiled;
        Compiled.SetNum(4);
        FString Error;
        bool bCompiled = FTerrainDesignerGraphEvaluator::Compile(Graph, RiverSource, RiverSourceOutput, Run.Context, Compiled[0], Error);
        bCompiled &= FTerrainDesignerGraphEvaluator::Compile(Graph, Rivers, 0, Run.Context, Compiled[1], Error);
        bCompiled &= FTerrainDesignerGraphEvaluator::Compile(Graph, Rivers, 1, Run.Context, Compiled[2], Error);
        bCompiled &= FTerrainDesignerGraphEvaluator::Compile(Graph, Lakes, 1, Run.Context, Compiled[3], Error);
        if (!TestTrue(FString::Printf(TEXT("%d compiles (%s)"), Resolution, *Error), bCompiled))
        {
            return false;
        }
        TArray<const FTerrainCompiledGraph*> Jobs = { &Compiled[0], &Compiled[1], &Compiled[2], &Compiled[3] };
        TArray<FTerrainExecuteResult> Results;
        const double Start = FPlatformTime::Seconds();
        if (!TestTrue(FString::Printf(TEXT("%d evaluates (%s)"), Resolution, *Error),
            FTerrainDesignerGraphEvaluator::ExecuteMulti(Jobs, Run.Context, nullptr, Results, Error, [](int32, int32, const FString&) {})))
        {
            return false;
        }
        Run.RiverInput = MoveTemp(Results[0].Target);
        Run.Carved = MoveTemp(Results[1].Target);
        Run.RiverMask = MoveTemp(Results[2].Target);
        Run.LakeMask = MoveTemp(Results[3].Target);
        TerrainHydrology::BuildRiverPaths(Run.RiverInput, nullptr, Run.Context, Rivers->MakeRiverParams(), Run.Paths);
        TerrainDesignerExport::BuildRiverShapes(Run.RiverInput, nullptr, Run.Context, Rivers->MakeRiverParams(), 0.0f, Run.Shapes.Rivers);
        TerrainDesignerExport::BuildLakeShapes(Run.Carved, Run.LakeMask, Run.Context, 0.0f, Run.Shapes.Lakes, Lakes->MinAreaM2);
        TerrainDesignerExport::ConformRiversToLakes(Run.Shapes);
        Run.Seconds = FPlatformTime::Seconds() - Start;
    }

    // 1. Same river network: masks compared on the 2017 grid.
    FTerrainHeightfield FineRivers;
    TerrainOpUtils::ResampleField(Runs[1].RiverMask, 2017, FineRivers);
    // Channel pixels of one build within 3 cells (~12 m) of a channel of the other, both ways.
    auto Matched = [](const FTerrainHeightfield& From, float FromThreshold, const FTerrainHeightfield& To, float ToThreshold)
    {
        const int32 Size = From.Size;
        int64 Total = 0, Hit = 0;
        for (int32 Y = 0; Y < Size; ++Y)
        {
            for (int32 X = 0; X < Size; ++X)
            {
                if (From.Data[Y * Size + X] < FromThreshold)
                {
                    continue;
                }
                ++Total;
                bool bFound = false;
                for (int32 DY = -3; DY <= 3 && !bFound; ++DY)
                {
                    for (int32 DX = -3; DX <= 3 && !bFound; ++DX)
                    {
                        const int32 NX = X + DX, NY = Y + DY;
                        bFound = NX >= 0 && NY >= 0 && NX < Size && NY < Size && To.Data[NY * Size + NX] >= ToThreshold;
                    }
                }
                Hit += bFound;
            }
        }
        return Total > 0 ? double(Hit) / double(Total) : 1.0;
    };
    const double IoU = FMath::Min(Matched(Runs[0].RiverMask, 0.5f, FineRivers, 0.35f), Matched(FineRivers, 0.35f, Runs[0].RiverMask, 0.5f));

    // 2. Same lakes.
    const float PixelArea2017 = FMath::Square(Runs[0].Context.PixelSizeMeters());
    const int32 MinLakePx = FMath::CeilToInt32(Lakes->MinAreaM2 / PixelArea2017);
    FTerrainHeightfield FineLakes;
    TerrainOpUtils::ResampleField(Runs[1].LakeMask, 2017, FineLakes);
    const int32 Lakes2017 = CountRegions(Runs[0].LakeMask, MinLakePx);
    const int32 Lakes4033 = CountRegions(FineLakes, MinLakePx);

    // 3. Continuous channels at 4033: the carved mask follows every path point.
    const FRun& Fine = Runs[1];
    int64 OnChannel = 0, PathPoints = 0;
    bool bBedMonotone = true;
    for (const TerrainHydrology::FRiverPath& Path : Fine.Paths)
    {
        for (int32 I = 0; I < Path.Points.Num(); ++I)
        {
            const int32 X = FMath::Clamp(FMath::RoundToInt32(Path.Points[I].X), 0, Fine.RiverMask.Size - 1);
            const int32 Y = FMath::Clamp(FMath::RoundToInt32(Path.Points[I].Y), 0, Fine.RiverMask.Size - 1);
            OnChannel += Fine.RiverMask.Get(X, Y) > 0.5f;
            ++PathPoints;
            bBedMonotone &= I == 0 || Path.Bed[I] <= Path.Bed[I - 1] + 1e-6f;
        }
    }
    const double Continuity = PathPoints > 0 ? double(OnChannel) / double(PathPoints) : 1.0;

    // 4. Exported river surfaces: never rising, never above a lake they cross.
    bool bSurfaceMonotone = true;
    for (const TerrainDesignerExport::FRiverShape& River : Fine.Shapes.Rivers)
    {
        for (int32 I = 1; I < River.Points.Num(); ++I)
        {
            bSurfaceMonotone &= River.Points[I].Z <= River.Points[I - 1].Z + 1e-2f;
        }
    }

    AddInfo(FString::Printf(TEXT("2017: %.1f s, %d paths, %d lakes | 4033: %.1f s, %d paths, %d lakes | river match %.2f, channel continuity %.1f%%, %d river shapes, %d lake shapes"),
        Runs[0].Seconds, Runs[0].Paths.Num(), Lakes2017, Runs[1].Seconds, Runs[1].Paths.Num(), Lakes4033,
        IoU, Continuity * 100.0, Fine.Shapes.Rivers.Num(), Fine.Shapes.Lakes.Num()));
    TestTrue(TEXT("River reach count within 5%"), FMath::Abs(Runs[1].Paths.Num() - Runs[0].Paths.Num()) <= FMath::Max(2, Runs[0].Paths.Num() / 20));
    TestTrue(TEXT("River channels match within 12 m (> 90%)"), IoU > 0.9);
    TestTrue(TEXT("Lake count within 20%"), FMath::Abs(Lakes4033 - Lakes2017) <= FMath::Max(1, FMath::RoundToInt32(0.2f * Lakes2017)));
    TestTrue(TEXT("Channels continuous (> 95% of path points carved)"), Continuity > 0.95);
    TestTrue(TEXT("River beds never rise downstream"), bBedMonotone);
    TestTrue(TEXT("River surfaces never rise downstream"), bSurfaceMonotone);
    return true;
}

// ---------------------------------------------------------------------------
// Sculpt layer (hand edits) and the Landscape brush size limit
// ---------------------------------------------------------------------------
#include "TerrainDesignerSculpt.h"
#include "TerrainDesignerSettings.h"
#include "LandscapeSettings.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerSculptTest, "TerrainDesigner.Sculpt",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerSculptTest::RunTest(const FString& Parameters)
{
    namespace TS = TerrainDesignerSculpt;
    FTerrainDesignerEvalContext Context;
    Context.TerrainScaleMeters = 8000.0f;
    Context.TerrainHeightMeters = 800.0f;

    // Gentle slope plus a bumpy band, at two preview resolutions.
    auto MakeBase = [](int32 Size)
    {
        FTerrainHeightfield Base;
        Base.Initialize(Size);
        for (int32 Y = 0; Y < Size; ++Y)
        {
            for (int32 X = 0; X < Size; ++X)
            {
                const float U = float(X) / (Size - 1), V = float(Y) / (Size - 1);
                Base.Set(X, Y, 0.3f + 0.1f * U + 0.01f * FMath::Sin(U * 400.0f) * FMath::Sin(V * 400.0f));
            }
        }
        return Base;
    };

    // 1. Raise: one second of strokes at the centre.
    FTerrainDesignerSculptLayer Layer;
    TS::FDab Dab;
    Dab.Tool = ETerrainSculptTool::Sculpt;
    Dab.UV = FVector2f(0.5f, 0.5f);
    Dab.RadiusMeters = 200.0f;
    Dab.Strength = 0.5f;
    Dab.Falloff = 0.5f;
    Dab.DeltaTime = 1.0f / 60.0f;
    const FTerrainHeightfield Base513 = MakeBase(513);
    for (int32 I = 0; I < 60; ++I)
    {
        TS::ApplyDab(Layer, Dab, Base513, Context);
    }
    TestEqual(TEXT("Layer size for 8 km"), Layer.Size, 2049);
    const float Centre = Layer.SampleMeters(0.5f, 0.5f);
    const float Outside = Layer.SampleMeters(0.5f + 300.0f / 8000.0f, 0.5f);
    TestTrue(FString::Printf(TEXT("Centre raised by ~10 m (%.2f m)"), Centre), FMath::IsNearlyEqual(Centre, 0.1f * 200.0f * 0.5f, 0.5f));
    TestEqual(TEXT("Nothing outside the brush"), Outside, 0.0f);

    // Same metres on any resolution.
    FTerrainHeightfield Out513 = Base513, Out2017 = MakeBase(2017);
    const FTerrainHeightfield Base2017 = Out2017;
    TS::Apply(Layer, Context, Out513);
    TS::Apply(Layer, Context, Out2017);
    const float Raised513 = (Out513.Get(256, 256) - Base513.Get(256, 256)) * Context.TerrainHeightMeters;
    const float Raised2017 = (Out2017.Get(1008, 1008) - Base2017.Get(1008, 1008)) * Context.TerrainHeightMeters;
    TestTrue(FString::Printf(TEXT("Same raise at 513 and 2017 (%.2f / %.2f m)"), Raised513, Raised2017),
        FMath::IsNearlyEqual(Raised513, Raised2017, 0.05f));

    // Live region update matches the full apply.
    FTerrainHeightfield Live = Base513;
    TS::ApplyRegion(Layer, Context, Base513, Live, FBox2f(FVector2f(0.4f, 0.4f), FVector2f(0.6f, 0.6f)));
    TestTrue(TEXT("Region update = full apply"), FMath::IsNearlyEqual(Live.Get(256, 256), Out513.Get(256, 256), 1e-6f));

    // 2. Smooth lowers the bumpiness inside the brush.
    auto Roughness = [&](const FTerrainDesignerSculptLayer& L, const FTerrainHeightfield& Base)
    {
        double Sum = 0.0;
        int32 Count = 0;
        for (int32 I = -20; I <= 20; ++I)
        {
            const FVector2f A(0.3f + I * 0.0005f, 0.3f), B(0.3f + (I + 1) * 0.0005f, 0.3f);
            Sum += FMath::Abs(TS::HeightMetersAt(L, Base, Context, A) - TS::HeightMetersAt(L, Base, Context, B));
            ++Count;
        }
        return Sum / Count;
    };
    FTerrainDesignerSculptLayer Smooth;
    const FTerrainHeightfield Base2017Bumpy = MakeBase(2017);
    const double Before = Roughness(Smooth, Base2017Bumpy);
    Dab.Tool = ETerrainSculptTool::Smooth;
    Dab.UV = FVector2f(0.3f, 0.3f);
    Dab.RadiusMeters = 150.0f;
    for (int32 I = 0; I < 120; ++I)
    {
        TS::ApplyDab(Smooth, Dab, Base2017Bumpy, Context);
    }
    const double After = Roughness(Smooth, Base2017Bumpy);
    TestTrue(FString::Printf(TEXT("Smooth reduces roughness (%.3f -> %.3f m)"), Before, After), After < 0.6 * Before);

    // 3. Flatten pulls towards the start height.
    FTerrainDesignerSculptLayer Flat;
    Dab.Tool = ETerrainSculptTool::Flatten;
    Dab.UV = FVector2f(0.7f, 0.5f);
    Dab.FlattenHeightMeters = 100.0f;
    Dab.Strength = 1.0f;
    for (int32 I = 0; I < 240; ++I)
    {
        TS::ApplyDab(Flat, Dab, Base513, Context);
    }
    const float FlatHeight = TS::HeightMetersAt(Flat, Base513, Context, Dab.UV);
    TestTrue(FString::Printf(TEXT("Flatten reaches the target (%.1f m)"), FlatHeight), FMath::IsNearlyEqual(FlatHeight, 100.0f, 1.0f));

    // 4. Erase removes the raise.
    Dab.Tool = ETerrainSculptTool::Erase;
    Dab.UV = FVector2f(0.5f, 0.5f);
    Dab.RadiusMeters = 400.0f;
    Dab.Falloff = 0.0f;
    for (int32 I = 0; I < 240; ++I)
    {
        TS::ApplyDab(Layer, Dab, Base513, Context);
    }
    TestTrue(FString::Printf(TEXT("Erase back to ~0 (%.3f m)"), Layer.SampleMeters(0.5f, 0.5f)), FMath::Abs(Layer.SampleMeters(0.5f, 0.5f)) < 0.05f);

    // 5. The asset keeps the layer through serialization (copy via the property system).
    UTerrainDesignerGraphAsset* Asset = NewObject<UTerrainDesignerGraphAsset>(GetTransientPackage());
    Asset->Sculpt = Smooth;
    TArray<uint8> Bytes;
    {
        FMemoryWriter Writer(Bytes);
        FObjectAndNameAsStringProxyArchive Ar(Writer, false);
        Asset->Serialize(Ar);
    }
    UTerrainDesignerGraphAsset* Loaded = NewObject<UTerrainDesignerGraphAsset>(GetTransientPackage());
    {
        FMemoryReader Reader(Bytes);
        FObjectAndNameAsStringProxyArchive Ar(Reader, true);
        Loaded->Serialize(Ar);
    }
    TestTrue(TEXT("Sculpt layer saved with the asset"), Loaded->Sculpt.Size == Smooth.Size && Loaded->Sculpt.DeltaMeters == Smooth.DeltaMeters);
    AddInfo(FString::Printf(TEXT("Layer %d x %d, raise %.2f m, smooth %.3f -> %.3f m, flatten %.1f m, asset +%.1f MB"),
        Layer.Size, Layer.Size, Centre, Before, After, FlatHeight, Bytes.Num() / (1024.0 * 1024.0)));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerBrushSizeTest, "TerrainDesigner.BrushSize",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerBrushSizeTest::RunTest(const FString& Parameters)
{
    const ULandscapeSettings* Settings = GetDefault<ULandscapeSettings>();
    const float Configured = GetDefault<UTerrainDesignerSettings>()->LandscapeBrushSizeMaxMeters;
    TestTrue(FString::Printf(TEXT("Startup applied the plugin limit (slider %.0f m, typed %.0f m)"),
        Settings->GetBrushSizeUIMax() / 100.0f, Settings->GetBrushSizeClampMax() / 100.0f),
        Settings->GetBrushSizeUIMax() >= Configured * 100.0f - 1.0f && Settings->GetBrushSizeClampMax() >= Configured * 100.0f - 1.0f);

    // A 10 km landscape: at least 5 km.
    TerrainDesignerBrushSize::EnsureLandscapeBrushLimit(5000.0f);
    TestTrue(TEXT("Raised for a 10 km map"), Settings->GetBrushSizeUIMax() >= 500000.0f - 1.0f);
    // Never lowered.
    TestFalse(TEXT("Smaller request changes nothing"), TerrainDesignerBrushSize::EnsureLandscapeBrushLimit(100.0f));
    TestTrue(TEXT("Still 5 km"), Settings->GetBrushSizeUIMax() >= 500000.0f - 1.0f);
    AddInfo(FString::Printf(TEXT("Landscape brush: slider max %.0f m, typed max %.0f m"),
        Settings->GetBrushSizeUIMax() / 100.0f, Settings->GetBrushSizeClampMax() / 100.0f));
    return true;
}
