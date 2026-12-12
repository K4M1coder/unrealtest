// Copyright 2026 Anjo. All Rights Reserved.

// Automation test: GPU Thermal / Erosion against the CPU implementation.
// Run: Session Frontend > Automation > "TerrainDesigner.GPU", or
//      UnrealEditor-Cmd <project> -ExecCmds="Automation RunTests TerrainDesigner.GPU; Quit"

#include "Misc/AutomationTest.h"

#include "Nodes/TerrainDesignerSimulationNodes.h"
#include "Noise/TerrainNoise.h"
#include "TerrainDesignerCompute.h"

#include "Tasks/Task.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
    FTerrainHeightfield MakeTestTerrain(int32 Size)
    {
        FTerrainHeightfield Field;
        Field.Initialize(Size);
        for (int32 Y = 0; Y < Size; ++Y)
        {
            for (int32 X = 0; X < Size; ++X)
            {
                const FVector2f P(X / 40.0f, Y / 40.0f);
                Field.Data[Y * Size + X] = 0.6f * TerrainNoise::Fbm(P, 7u, 6);
            }
        }
        return Field;
    }

    // Runs a node's op on a worker thread (GPU calls must not come from the game thread).
    bool RunNode(const UTerrainDesignerNodeBase* Node, const FTerrainHeightfield& Input, bool bUseGPU,
        TArray<FTerrainHeightfield>& Outputs, double& OutSeconds)
    {
        FTerrainDesignerEvalContext Context;
        Context.Resolution = Input.Size;
        Context.TerrainScaleMeters = 2000.0f;
        Context.TerrainHeightMeters = 600.0f;
        Context.bUseGPU = bUseGPU;

        TSharedPtr<FTerrainOp> Op = Node->CreateOp();
        TArray<const FTerrainHeightfield*> Inputs;
        Inputs.Init(nullptr, Node->GetInputPins().Num());
        Inputs[0] = &Input;
        Outputs.SetNum(Node->GetNumOpOutputs());

        bool bOk = false;
        const double Start = FPlatformTime::Seconds();
        UE::Tasks::Launch(UE_SOURCE_LOCATION, [&]()
        {
            FString Error;
            bOk = Op->Execute(Context, Inputs, Outputs, Error);
        }).Wait();
        OutSeconds = FPlatformTime::Seconds() - Start;
        return bOk;
    }

    void Compare(const FTerrainHeightfield& A, const FTerrainHeightfield& B, double& OutMaxDiff, double& OutMeanDiff, bool& bOutFinite)
    {
        OutMaxDiff = 0.0;
        OutMeanDiff = 0.0;
        bOutFinite = true;
        for (int32 I = 0; I < A.Num(); ++I)
        {
            bOutFinite &= FMath::IsFinite(B.Data[I]);
            const double D = FMath::Abs(double(A.Data[I]) - double(B.Data[I]));
            OutMaxDiff = FMath::Max(OutMaxDiff, D);
            OutMeanDiff += D / A.Num();
        }
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTerrainDesignerGPUTest, "TerrainDesigner.GPU",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTerrainDesignerGPUTest::RunTest(const FString& Parameters)
{
    if (!TerrainDesignerCompute::IsAvailable())
    {
        AddWarning(TEXT("GPU compute not available (null RHI?) - skipped."));
        return true;
    }
    const FTerrainHeightfield Input = MakeTestTerrain(513);

    // Thermal: same algorithm, results must match closely.
    {
        UTerrainDesignerThermalNode* Node = NewObject<UTerrainDesignerThermalNode>();
        Node->Iterations = 60;
        TArray<FTerrainHeightfield> Cpu, Gpu;
        double CpuTime = 0.0, GpuTime = 0.0;
        TestTrue(TEXT("Thermal CPU ran"), RunNode(Node, Input, false, Cpu, CpuTime));
        TestTrue(TEXT("Thermal GPU ran"), RunNode(Node, Input, true, Gpu, GpuTime));
        double MaxDiff, MeanDiff;
        bool bFinite;
        Compare(Cpu[0], Gpu[0], MaxDiff, MeanDiff, bFinite);
        double Changed, Unused;
        bool bUnused;
        Compare(Input, Cpu[0], Changed, Unused, bUnused);
        AddInfo(FString::Printf(TEXT("Thermal 513: CPU %.3f s, GPU %.3f s, max diff %.2e, mean diff %.2e, CPU max change %.2e"),
            CpuTime, GpuTime, MaxDiff, MeanDiff, Changed));
        TestTrue(TEXT("Thermal GPU finite"), bFinite);
        TestTrue(TEXT("Thermal changed the terrain"), Changed > 1e-4);
        TestTrue(TEXT("Thermal GPU matches CPU"), MaxDiff < 1e-3);
    }

    // Erosion: parallel droplets, so compare statistics instead of pixels.
    {
        UTerrainDesignerErosionNode* Node = NewObject<UTerrainDesignerErosionNode>();
        TArray<FTerrainHeightfield> Cpu, Gpu;
        double CpuTime = 0.0, GpuTime = 0.0;
        TestTrue(TEXT("Erosion CPU ran"), RunNode(Node, Input, false, Cpu, CpuTime));
        TestTrue(TEXT("Erosion GPU ran"), RunNode(Node, Input, true, Gpu, GpuTime));
        double CpuChange, GpuChange, Unused, Diff;
        bool bFinite, bUnused;
        Compare(Input, Cpu[0], Unused, CpuChange, bUnused);
        Compare(Input, Gpu[0], Unused, GpuChange, bFinite);
        Compare(Cpu[0], Gpu[0], Unused, Diff, bUnused);
        double FlowSum = 0.0;
        for (float V : Gpu[1].Data)
        {
            FlowSum += V;
        }
        AddInfo(FString::Printf(TEXT("Erosion 513: CPU %.3f s, GPU %.3f s, mean change CPU %.2e / GPU %.2e, mean CPU-GPU diff %.2e, GPU flow mask sum %.0f"),
            CpuTime, GpuTime, CpuChange, GpuChange, Diff, FlowSum));
        TestTrue(TEXT("Erosion GPU finite"), bFinite);
        TestTrue(TEXT("Erosion GPU produced flow"), FlowSum > 0.0);
        TestTrue(TEXT("Erosion GPU change in the same range as CPU"), GpuChange > CpuChange * 0.25 && GpuChange < CpuChange * 4.0);
    }
    return true;
}

#endif
