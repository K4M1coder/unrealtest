// Copyright 2026 Anjo. All Rights Reserved.

// Benchmark: times every node type at a given resolution.
// Run: UnrealEditor-Cmd <project> -TDBenchRes=4033 -ExecCmds="Automation RunTests TerrainDesigner.Benchmark; Quit"

#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Async/ParallelFor.h"
#include "Nodes/TerrainDesignerLevelInputNodes.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "Nodes/TerrainDesignerOutputNode.h"
#include "Noise/TerrainNoise.h"
#include "Tasks/Task.h"
#include "UObject/UObjectIterator.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerBenchmark, "TerrainDesigner.Benchmark",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerBenchmark::RunTest(const FString& Parameters)
{
    int32 Res = 2049;
    FParse::Value(FCommandLine::Get(), TEXT("TDBenchRes="), Res);

    FTerrainHeightfield Input;
    Input.Initialize(Res);
    ParallelFor(Res, [&](int32 Y)
    {
        for (int32 X = 0; X < Res; ++X)
        {
            const FVector2f P(X * 10.0f / Res, Y * 10.0f / Res);
            Input.Data[Y * Res + X] = 0.65f * TerrainNoise::Fbm(P, 7u, 8);
        }
    });

    struct FRow
    {
        FString Name;
        double Seconds;
    };
    TArray<FRow> Rows;

    for (TObjectIterator<UClass> It; It; ++It)
    {
        UClass* Class = *It;
        if (!Class->IsChildOf(UTerrainDesignerNodeBase::StaticClass()) || Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated)
            || Class->IsChildOf(UTerrainDesignerLevelInputNodeBase::StaticClass()) || Class->GetName().StartsWith(TEXT("SKEL_"))
            || Class->GetName().StartsWith(TEXT("REINST_")))
        {
            continue;
        }
        UTerrainDesignerNodeBase* Node = NewObject<UTerrainDesignerNodeBase>(GetTransientPackage(), Class);
        TSharedPtr<FTerrainOp> Op = Node->CreateOp();
        if (!Op.IsValid())
        {
            continue;
        }

        for (const bool bGpu : { true, false })
        {
            const bool bGpuNode = Class->GetName().Contains(TEXT("Erosion")) || Class->GetName().Contains(TEXT("Thermal"));
            if (!bGpu && !bGpuNode)
            {
                continue;
            }
            FTerrainDesignerEvalContext Context;
            Context.Resolution = Res;
            Context.TerrainScaleMeters = 4000.0f;
            Context.TerrainHeightMeters = 600.0f;
            Context.bUseGPU = bGpu;

            TArray<const FTerrainHeightfield*> Inputs;
            Inputs.Init(&Input, Node->GetInputPins().Num());
            TArray<FTerrainHeightfield> Outputs;
            Outputs.SetNum(Node->GetNumOpOutputs());

            bool bOk = false;
            FString Error;
            const double Start = FPlatformTime::Seconds();
            UE::Tasks::Launch(UE_SOURCE_LOCATION, [&]() { bOk = Op->Execute(Context, Inputs, Outputs, Error); }).Wait();
            const double Seconds = FPlatformTime::Seconds() - Start;

            FString Name = Class->GetName().Replace(TEXT("TerrainDesigner"), TEXT("")).Replace(TEXT("Node"), TEXT(""));
            if (bGpuNode)
            {
                Name += bGpu ? TEXT(" (GPU)") : TEXT(" (CPU)");
            }
            if (!bOk)
            {
                Name += FString::Printf(TEXT(" FAILED: %s"), *Error);
            }
            Rows.Add({ Name, Seconds });
        }
    }

    Rows.Sort([](const FRow& A, const FRow& B) { return A.Seconds > B.Seconds; });
    for (const FRow& Row : Rows)
    {
        AddInfo(FString::Printf(TEXT("BENCH %d  %8.3f s  %s"), Res, Row.Seconds, *Row.Name));
    }
    return true;
}

#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Hydrology/TerrainHydrology.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerDrainageTest, "TerrainDesigner.Drainage",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerDrainageTest::RunTest(const FString& Parameters)
{
    const int32 Res = 1025;
    FTerrainHeightfield Input;
    Input.Initialize(Res);
    for (int32 Y = 0; Y < Res; ++Y)
    {
        for (int32 X = 0; X < Res; ++X)
        {
            Input.Data[Y * Res + X] = 0.65f * TerrainNoise::Fbm(FVector2f(X / 60.0f, Y / 60.0f), 3u, 7);
        }
    }
    FTerrainDesignerEvalContext Context;
    Context.Resolution = Res;
    TerrainHydrology::FDrainage D;
    const double Start = FPlatformTime::Seconds();
    TestTrue(TEXT("Drainage ran"), TerrainHydrology::ComputeDrainage(Input, Context, D));
    const double Seconds = FPlatformTime::Seconds() - Start;

    int32 BelowInput = 0, Uphill = 0, NoOutlet = 0;
    double FilledVolume = 0.0;
    for (int32 I = 0; I < Input.Num(); ++I)
    {
        BelowInput += D.Filled[I] < Input.Data[I];
        FilledVolume += D.Filled[I] - Input.Data[I];
        const int32 R = D.Receiver[I];
        if (R != INDEX_NONE)
        {
            Uphill += D.Filled[R] > D.Filled[I];
        }
        else
        {
            const int32 X = I % Res, Y = I / Res;
            NoOutlet += !(X == 0 || Y == 0 || X == Res - 1 || Y == Res - 1);
        }
    }
    AddInfo(FString::Printf(TEXT("Drainage 1025: %.3f s, order %d / %d, filled volume %.3f"), Seconds, D.Order.Num(), Input.Num(), FilledVolume));
    TestEqual(TEXT("Every cell ordered"), D.Order.Num(), Input.Num());
    TestEqual(TEXT("Filled never below input"), BelowInput, 0);
    TestEqual(TEXT("Receivers never uphill"), Uphill, 0);
    TestEqual(TEXT("Only border cells are outlets"), NoOutlet, 0);
    return true;
}
#endif
