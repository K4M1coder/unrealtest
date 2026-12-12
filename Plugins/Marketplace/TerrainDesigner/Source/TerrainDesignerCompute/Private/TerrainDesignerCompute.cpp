// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerCompute.h"

#include "DataDrivenShaderPlatformInfo.h"
#include "GlobalShader.h"
#include "HAL/Event.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "RHIGPUReadback.h"
#include "ShaderParameterStruct.h"

IMPLEMENT_MODULE(FTerrainDesignerComputeModule, TerrainDesignerCompute)

void FTerrainDesignerComputeModule::StartupModule()
{
    const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("TerrainDesigner"));
    if (Plugin.IsValid())
    {
        AddShaderSourceDirectoryMapping(TEXT("/Plugin/TerrainDesigner"), FPaths::Combine(Plugin->GetBaseDir(), TEXT("Shaders")));
    }
}

// ---------------------------------------------------------------------------
// Shaders
// ---------------------------------------------------------------------------

namespace
{
    bool ShouldCompileTerrainShader(const FGlobalShaderPermutationParameters& Parameters)
    {
        return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
    }
}

class FTerrainThermalAmountCS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FTerrainThermalAmountCS);
    SHADER_USE_PARAMETER_STRUCT(FTerrainThermalAmountCS, FGlobalShader);

    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
        SHADER_PARAMETER(uint32, Size)
        SHADER_PARAMETER(float, Talus)
        SHADER_PARAMETER(float, Rate)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, InHeight)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, OutAmount)
    END_SHADER_PARAMETER_STRUCT()

    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    {
        return ShouldCompileTerrainShader(Parameters);
    }
};
IMPLEMENT_GLOBAL_SHADER(FTerrainThermalAmountCS, "/Plugin/TerrainDesigner/Private/TerrainThermal.usf", "AmountCS", SF_Compute);

class FTerrainThermalApplyCS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FTerrainThermalApplyCS);
    SHADER_USE_PARAMETER_STRUCT(FTerrainThermalApplyCS, FGlobalShader);

    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
        SHADER_PARAMETER(uint32, Size)
        SHADER_PARAMETER(float, Talus)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, InHeight)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, InAmount)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, OutHeight)
    END_SHADER_PARAMETER_STRUCT()

    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    {
        return ShouldCompileTerrainShader(Parameters);
    }
};
IMPLEMENT_GLOBAL_SHADER(FTerrainThermalApplyCS, "/Plugin/TerrainDesigner/Private/TerrainThermal.usf", "ApplyCS", SF_Compute);

class FTerrainErosionDropletCS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FTerrainErosionDropletCS);
    SHADER_USE_PARAMETER_STRUCT(FTerrainErosionDropletCS, FGlobalShader);

    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
        SHADER_PARAMETER(uint32, Size)
        SHADER_PARAMETER(uint32, NumDroplets)
        SHADER_PARAMETER(uint32, DropletOffset)
        SHADER_PARAMETER(uint32, Seed)
        SHADER_PARAMETER(uint32, MaxLifetime)
        SHADER_PARAMETER(uint32, NumBrush)
        SHADER_PARAMETER(float, Inertia)
        SHADER_PARAMETER(float, CapacityFactor)
        SHADER_PARAMETER(float, MinCapacity)
        SHADER_PARAMETER(float, ErodeSpeed)
        SHADER_PARAMETER(float, DepositSpeed)
        SHADER_PARAMETER(float, Evaporation)
        SHADER_PARAMETER(float, Gravity)
        SHADER_PARAMETER(float, MaxSpeed)
        SHADER_PARAMETER(float, InvCellSize)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, Height)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<FIntPoint>, BrushOffsets)
        SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, BrushWeights)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaHeight)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaWear)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaDeposit)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaFlow)
    END_SHADER_PARAMETER_STRUCT()

    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    {
        return ShouldCompileTerrainShader(Parameters);
    }
};
IMPLEMENT_GLOBAL_SHADER(FTerrainErosionDropletCS, "/Plugin/TerrainDesigner/Private/TerrainErosion.usf", "DropletCS", SF_Compute);

class FTerrainErosionApplyCS : public FGlobalShader
{
public:
    DECLARE_GLOBAL_SHADER(FTerrainErosionApplyCS);
    SHADER_USE_PARAMETER_STRUCT(FTerrainErosionApplyCS, FGlobalShader);

    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
        SHADER_PARAMETER(uint32, Size)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, HeightRW)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, WearSum)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, DepositSum)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, FlowSum)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaHeight)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaWear)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaDeposit)
        SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int>, DeltaFlow)
    END_SHADER_PARAMETER_STRUCT()

    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
    {
        return ShouldCompileTerrainShader(Parameters);
    }
};
IMPLEMENT_GLOBAL_SHADER(FTerrainErosionApplyCS, "/Plugin/TerrainDesigner/Private/TerrainErosion.usf", "ApplyCS", SF_Compute);

// ---------------------------------------------------------------------------
// Dispatch helpers
// ---------------------------------------------------------------------------

namespace
{
    // Runs Work on the render thread and waits for it (and the GPU) to finish.
    void RunOnRenderThreadAndWait(TFunction<void(FRHICommandListImmediate&)> Work)
    {
        FEvent* Done = FPlatformProcess::GetSynchEventFromPool(true);
        ENQUEUE_RENDER_COMMAND(TerrainDesignerCompute)([&Work, Done](FRHICommandListImmediate& RHICmdList)
        {
            Work(RHICmdList);
            Done->Trigger();
        });
        Done->Wait();
        FPlatformProcess::ReturnSynchEventToPool(Done);
    }

    bool IsCancelled(const std::atomic<bool>* CancelFlag)
    {
        return CancelFlag && CancelFlag->load(std::memory_order_relaxed);
    }

    FRDGBufferRef CreateFloatBuffer(FRDGBuilder& GraphBuilder, const TCHAR* Name, int32 Num)
    {
        return GraphBuilder.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(float), Num), Name);
    }

    // Copies a GPU buffer back to the CPU after the graph has executed.
    struct FReadback
    {
        TUniquePtr<FRHIGPUBufferReadback> Readback;
        TArray<float>* Target = nullptr;

        void Enqueue(FRDGBuilder& GraphBuilder, FRDGBufferRef Buffer, TArray<float>& InTarget)
        {
            Readback = MakeUnique<FRHIGPUBufferReadback>(TEXT("TerrainDesigner.Readback"));
            Target = &InTarget;
            AddEnqueueCopyPass(GraphBuilder, Readback.Get(), Buffer, Target->Num() * sizeof(float));
        }

        void Finish()
        {
            const uint32 Bytes = Target->Num() * sizeof(float);
            const void* Data = Readback->Lock(Bytes);
            FMemory::Memcpy(Target->GetData(), Data, Bytes);
            Readback->Unlock();
        }
    };

    // Work is split over several graph executions so a long simulation never
    // keeps the GPU busy long enough to trigger a driver timeout, and so the
    // build can be cancelled in between.
    constexpr int32 ThermalIterationsPerSubmit = 24;
    constexpr int32 ErosionBatchesPerSubmit = 32;
}

bool TerrainDesignerCompute::IsAvailable()
{
    return GDynamicRHI != nullptr
        && FApp::CanEverRender()
        && !IsRunningCommandlet()
        && GMaxRHIFeatureLevel >= ERHIFeatureLevel::SM5
        && GetGlobalShaderMap(GMaxRHIFeatureLevel) != nullptr;
}

bool TerrainDesignerCompute::RunThermal(TArray<float>& InOutHeights, const FThermalParams& Params,
    const std::atomic<bool>* CancelFlag)
{
    const int32 Size = Params.Size;
    const int32 Num = Size * Size;
    if (!IsAvailable() || IsInRenderingThread() || Size < 2 || InOutHeights.Num() != Num)
    {
        return false;
    }

    TRefCountPtr<FRDGPooledBuffer> Heights[2];
    TRefCountPtr<FRDGPooledBuffer> Amount;
    int32 Current = 0;
    int32 Done = 0;
    bool bOk = true;

    while (Done < Params.Iterations)
    {
        if (IsCancelled(CancelFlag))
        {
            bOk = false;
            break;
        }
        const int32 Count = FMath::Min(ThermalIterationsPerSubmit, Params.Iterations - Done);
        const bool bFirst = Done == 0;
        const bool bLast = Done + Count >= Params.Iterations;

        RunOnRenderThreadAndWait([&](FRHICommandListImmediate& RHICmdList)
        {
            FRDGBuilder GraphBuilder(RHICmdList, RDG_EVENT_NAME("TerrainDesigner.Thermal"));
            FRDGBufferRef H[2];
            FRDGBufferRef A;
            if (bFirst)
            {
                H[0] = CreateStructuredBuffer(GraphBuilder, TEXT("TerrainDesigner.ThermalA"), sizeof(float), Num,
                    InOutHeights.GetData(), Num * sizeof(float));
                H[1] = CreateFloatBuffer(GraphBuilder, TEXT("TerrainDesigner.ThermalB"), Num);
                A = CreateFloatBuffer(GraphBuilder, TEXT("TerrainDesigner.ThermalAmount"), Num);
            }
            else
            {
                H[0] = GraphBuilder.RegisterExternalBuffer(Heights[0]);
                H[1] = GraphBuilder.RegisterExternalBuffer(Heights[1]);
                A = GraphBuilder.RegisterExternalBuffer(Amount);
            }

            const FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
            TShaderMapRef<FTerrainThermalAmountCS> AmountShader(ShaderMap);
            TShaderMapRef<FTerrainThermalApplyCS> ApplyShader(ShaderMap);
            const FIntVector Groups = FComputeShaderUtils::GetGroupCount(FIntPoint(Size, Size), FIntPoint(8, 8));

            for (int32 Iter = 0; Iter < Count; ++Iter)
            {
                FRDGBufferRef Src = H[Current];
                FRDGBufferRef Dst = H[1 - Current];

                FTerrainThermalAmountCS::FParameters* AmountParams = GraphBuilder.AllocParameters<FTerrainThermalAmountCS::FParameters>();
                AmountParams->Size = uint32(Size);
                AmountParams->Talus = Params.Talus;
                AmountParams->Rate = Params.Rate;
                AmountParams->InHeight = GraphBuilder.CreateSRV(Src);
                AmountParams->OutAmount = GraphBuilder.CreateUAV(A);
                FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ThermalAmount"), AmountShader, AmountParams, Groups);

                FTerrainThermalApplyCS::FParameters* ApplyParams = GraphBuilder.AllocParameters<FTerrainThermalApplyCS::FParameters>();
                ApplyParams->Size = uint32(Size);
                ApplyParams->Talus = Params.Talus;
                ApplyParams->InHeight = GraphBuilder.CreateSRV(Src);
                ApplyParams->InAmount = GraphBuilder.CreateSRV(A);
                ApplyParams->OutHeight = GraphBuilder.CreateUAV(Dst);
                FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ThermalApply"), ApplyShader, ApplyParams, Groups);

                Current = 1 - Current;
            }

            FReadback Readback;
            if (bLast)
            {
                Readback.Enqueue(GraphBuilder, H[Current], InOutHeights);
            }
            else
            {
                Heights[0] = GraphBuilder.ConvertToExternalBuffer(H[0]);
                Heights[1] = GraphBuilder.ConvertToExternalBuffer(H[1]);
                Amount = GraphBuilder.ConvertToExternalBuffer(A);
            }
            GraphBuilder.Execute();
            RHICmdList.SubmitAndBlockUntilGPUIdle();
            if (bLast)
            {
                Readback.Finish();
            }
        });
        Done += Count;
    }

    // Release GPU memory on the render thread.
    if (Heights[0].IsValid() || Amount.IsValid())
    {
        ENQUEUE_RENDER_COMMAND(TerrainDesignerThermalRelease)(
            [H0 = MoveTemp(Heights[0]), H1 = MoveTemp(Heights[1]), A = MoveTemp(Amount)](FRHICommandListImmediate&) mutable {});
    }
    return bOk;
}

bool TerrainDesignerCompute::RunErosion(TArray<float>& InOutHeights, TArray<float>& OutFlow, TArray<float>& OutWear,
    TArray<float>& OutDeposits, const FErosionParams& Params, const std::atomic<bool>* CancelFlag)
{
    const int32 Size = Params.Size;
    const int32 Num = Size * Size;
    if (!IsAvailable() || IsInRenderingThread() || Size < 4 || InOutHeights.Num() != Num
        || Params.BrushOffsets.IsEmpty() || Params.BrushOffsets.Num() != Params.BrushWeights.Num())
    {
        return false;
    }
    OutFlow.SetNumZeroed(Num);
    OutWear.SetNumZeroed(Num);
    OutDeposits.SetNumZeroed(Num);

    // Droplets in one batch see the same heights and would all carve the same
    // channel; batches of ~1/64 of the cells keep that close to the sequential
    // CPU simulation.
    const int32 BatchSize = FMath::Clamp(Num / 64, 256, 16384);
    const int32 NumBatches = FMath::DivideAndRoundUp(FMath::Max(1, Params.NumDroplets), BatchSize);

    struct FState
    {
        TRefCountPtr<FRDGPooledBuffer> Height, Wear, Deposit, Flow, DeltaHeight, DeltaWear, DeltaDeposit, DeltaFlow, Offsets, Weights;
    } State;

    int32 Batch = 0;
    bool bOk = true;
    while (Batch < NumBatches)
    {
        if (IsCancelled(CancelFlag))
        {
            bOk = false;
            break;
        }
        const int32 Count = FMath::Min(ErosionBatchesPerSubmit, NumBatches - Batch);
        const bool bFirst = Batch == 0;
        const bool bLast = Batch + Count >= NumBatches;

        RunOnRenderThreadAndWait([&](FRHICommandListImmediate& RHICmdList)
        {
            FRDGBuilder GraphBuilder(RHICmdList, RDG_EVENT_NAME("TerrainDesigner.Erosion"));
            FRDGBufferRef Height, Wear, Deposit, Flow, DH, DW, DD, DF, Offsets, Weights;
            auto CreateInt = [&](const TCHAR* Name)
            {
                return GraphBuilder.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(int32), Num), Name);
            };
            if (bFirst)
            {
                Height = CreateStructuredBuffer(GraphBuilder, TEXT("TerrainDesigner.ErosionHeight"), sizeof(float), Num,
                    InOutHeights.GetData(), Num * sizeof(float));
                Wear = CreateFloatBuffer(GraphBuilder, TEXT("TerrainDesigner.ErosionWear"), Num);
                Deposit = CreateFloatBuffer(GraphBuilder, TEXT("TerrainDesigner.ErosionDeposit"), Num);
                Flow = CreateFloatBuffer(GraphBuilder, TEXT("TerrainDesigner.ErosionFlow"), Num);
                DH = CreateInt(TEXT("TerrainDesigner.ErosionDeltaHeight"));
                DW = CreateInt(TEXT("TerrainDesigner.ErosionDeltaWear"));
                DD = CreateInt(TEXT("TerrainDesigner.ErosionDeltaDeposit"));
                DF = CreateInt(TEXT("TerrainDesigner.ErosionDeltaFlow"));
                Offsets = CreateStructuredBuffer(GraphBuilder, TEXT("TerrainDesigner.ErosionBrushOffsets"), sizeof(FIntPoint),
                    Params.BrushOffsets.Num(), Params.BrushOffsets.GetData(), Params.BrushOffsets.Num() * sizeof(FIntPoint));
                Weights = CreateStructuredBuffer(GraphBuilder, TEXT("TerrainDesigner.ErosionBrushWeights"), sizeof(float),
                    Params.BrushWeights.Num(), Params.BrushWeights.GetData(), Params.BrushWeights.Num() * sizeof(float));
                for (FRDGBufferRef Buffer : { Wear, Deposit, Flow })
                {
                    AddClearUAVFloatPass(GraphBuilder, GraphBuilder.CreateUAV(Buffer), 0.0f);
                }
                for (FRDGBufferRef Buffer : { DH, DW, DD, DF })
                {
                    AddClearUAVPass(GraphBuilder, GraphBuilder.CreateUAV(Buffer), 0u);
                }
            }
            else
            {
                Height = GraphBuilder.RegisterExternalBuffer(State.Height);
                Wear = GraphBuilder.RegisterExternalBuffer(State.Wear);
                Deposit = GraphBuilder.RegisterExternalBuffer(State.Deposit);
                Flow = GraphBuilder.RegisterExternalBuffer(State.Flow);
                DH = GraphBuilder.RegisterExternalBuffer(State.DeltaHeight);
                DW = GraphBuilder.RegisterExternalBuffer(State.DeltaWear);
                DD = GraphBuilder.RegisterExternalBuffer(State.DeltaDeposit);
                DF = GraphBuilder.RegisterExternalBuffer(State.DeltaFlow);
                Offsets = GraphBuilder.RegisterExternalBuffer(State.Offsets);
                Weights = GraphBuilder.RegisterExternalBuffer(State.Weights);
            }

            const FGlobalShaderMap* ShaderMap = GetGlobalShaderMap(GMaxRHIFeatureLevel);
            TShaderMapRef<FTerrainErosionDropletCS> DropletShader(ShaderMap);
            TShaderMapRef<FTerrainErosionApplyCS> ApplyShader(ShaderMap);
            const FIntVector ApplyGroups = FComputeShaderUtils::GetGroupCount(FIntPoint(Size, Size), FIntPoint(8, 8));

            for (int32 B = 0; B < Count; ++B)
            {
                const int32 First = (Batch + B) * BatchSize;
                const int32 Droplets = FMath::Min(BatchSize, Params.NumDroplets - First);
                if (Droplets <= 0)
                {
                    break;
                }

                FTerrainErosionDropletCS::FParameters* P = GraphBuilder.AllocParameters<FTerrainErosionDropletCS::FParameters>();
                P->Size = uint32(Size);
                P->NumDroplets = uint32(Droplets);
                P->DropletOffset = uint32(First);
                P->Seed = Params.Seed;
                P->MaxLifetime = uint32(Params.MaxLifetime);
                P->NumBrush = uint32(Params.BrushOffsets.Num());
                P->Inertia = Params.Inertia;
                P->CapacityFactor = Params.CapacityFactor;
                P->MinCapacity = Params.MinCapacity;
                P->ErodeSpeed = Params.ErodeSpeed;
                P->DepositSpeed = Params.DepositSpeed;
                P->Evaporation = Params.Evaporation;
                P->Gravity = Params.Gravity;
                P->MaxSpeed = Params.MaxSpeed;
                P->InvCellSize = Params.InvCellSize;
                P->Height = GraphBuilder.CreateSRV(Height);
                P->BrushOffsets = GraphBuilder.CreateSRV(Offsets);
                P->BrushWeights = GraphBuilder.CreateSRV(Weights);
                P->DeltaHeight = GraphBuilder.CreateUAV(DH);
                P->DeltaWear = GraphBuilder.CreateUAV(DW);
                P->DeltaDeposit = GraphBuilder.CreateUAV(DD);
                P->DeltaFlow = GraphBuilder.CreateUAV(DF);
                FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ErosionDroplets"), DropletShader, P,
                    FComputeShaderUtils::GetGroupCount(Droplets, 64));

                FTerrainErosionApplyCS::FParameters* A = GraphBuilder.AllocParameters<FTerrainErosionApplyCS::FParameters>();
                A->Size = uint32(Size);
                A->HeightRW = GraphBuilder.CreateUAV(Height);
                A->WearSum = GraphBuilder.CreateUAV(Wear);
                A->DepositSum = GraphBuilder.CreateUAV(Deposit);
                A->FlowSum = GraphBuilder.CreateUAV(Flow);
                A->DeltaHeight = GraphBuilder.CreateUAV(DH);
                A->DeltaWear = GraphBuilder.CreateUAV(DW);
                A->DeltaDeposit = GraphBuilder.CreateUAV(DD);
                A->DeltaFlow = GraphBuilder.CreateUAV(DF);
                FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("ErosionApply"), ApplyShader, A, ApplyGroups);
            }

            FReadback Readbacks[4];
            if (bLast)
            {
                Readbacks[0].Enqueue(GraphBuilder, Height, InOutHeights);
                Readbacks[1].Enqueue(GraphBuilder, Flow, OutFlow);
                Readbacks[2].Enqueue(GraphBuilder, Wear, OutWear);
                Readbacks[3].Enqueue(GraphBuilder, Deposit, OutDeposits);
            }
            else
            {
                State.Height = GraphBuilder.ConvertToExternalBuffer(Height);
                State.Wear = GraphBuilder.ConvertToExternalBuffer(Wear);
                State.Deposit = GraphBuilder.ConvertToExternalBuffer(Deposit);
                State.Flow = GraphBuilder.ConvertToExternalBuffer(Flow);
                State.DeltaHeight = GraphBuilder.ConvertToExternalBuffer(DH);
                State.DeltaWear = GraphBuilder.ConvertToExternalBuffer(DW);
                State.DeltaDeposit = GraphBuilder.ConvertToExternalBuffer(DD);
                State.DeltaFlow = GraphBuilder.ConvertToExternalBuffer(DF);
                State.Offsets = GraphBuilder.ConvertToExternalBuffer(Offsets);
                State.Weights = GraphBuilder.ConvertToExternalBuffer(Weights);
            }
            GraphBuilder.Execute();
            RHICmdList.SubmitAndBlockUntilGPUIdle();
            if (bLast)
            {
                for (FReadback& Readback : Readbacks)
                {
                    Readback.Finish();
                }
            }
        });
        Batch += Count;
    }

    // Release GPU memory on the render thread.
    ENQUEUE_RENDER_COMMAND(TerrainDesignerErosionRelease)([State = MoveTemp(State)](FRHICommandListImmediate&) mutable {});
    return bOk;
}
