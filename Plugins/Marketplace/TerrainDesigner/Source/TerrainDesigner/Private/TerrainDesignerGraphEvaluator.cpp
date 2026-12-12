// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerGraphEvaluator.h"
#include "Nodes/TerrainDesignerRerouteNode.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Nodes/TerrainDesignerNodeBase.h"
#include "Nodes/TerrainDesignerOutputNode.h"
#include "TerrainDesignerResultCache.h"

namespace
{
    FString GetNodeDisplayName(const UEdGraphNode* Node)
    {
        return Node ? Node->GetNodeTitle(ENodeTitleType::ListView).ToString() : FString(TEXT("<null>"));
    }

    uint32 HashContext(const FTerrainDesignerEvalContext& Context)
    {
        uint32 Hash = GetTypeHash(Context.Resolution);
        Hash = HashCombine(Hash, GetTypeHash(Context.TerrainScaleMeters));
        Hash = HashCombine(Hash, GetTypeHash(Context.TerrainHeightMeters));
        Hash = HashCombine(Hash, GetTypeHash(Context.bUseGPU));
        return Hash;
    }

    struct FCompiler
    {
        const FTerrainDesignerEvalContext& Context;
        FTerrainCompiledGraph& Compiled;
        FString& Error;
        uint32 ContextHash = 0;
        TMap<const UTerrainDesignerNodeBase*, int32> StepOfNode;
        TSet<const UTerrainDesignerNodeBase*> InProgress;

        // Returns the step index or INDEX_NONE on error.
        int32 Visit(const UTerrainDesignerNodeBase* Node)
        {
            if (const int32* Existing = StepOfNode.Find(Node))
            {
                return *Existing;
            }
            if (InProgress.Contains(Node))
            {
                Error = FString::Printf(TEXT("Cycle detected at node '%s'."), *GetNodeDisplayName(Node));
                return INDEX_NONE;
            }
            InProgress.Add(Node);

            FTerrainCompiledStep Step;
            Step.Name = GetNodeDisplayName(Node);
            Step.NumOutputs = Node->GetNumOpOutputs();
            {
                const int32 WaterOutput = Node->GetWaterOutputIndex();
                Step.WaterOutput = (WaterOutput >= 0 && WaterOutput < Step.NumOutputs) ? WaterOutput : INDEX_NONE;
            }
            uint32 Hash = HashCombine(Node->ComputeParamHash(), ContextHash);

            for (const FTerrainPinDesc& Desc : Node->GetInputPins())
            {
                const UEdGraphPin* InputPin = Node->FindInputPin(Desc.Name);
                const UEdGraphPin* SourcePin =
                    (InputPin && !InputPin->LinkedTo.IsEmpty()) ? InputPin->LinkedTo[0] : nullptr;
                // Follow reroute knots to the real source (cycle-safe).
                for (int32 Hops = 0; SourcePin && Hops < 256; ++Hops)
                {
                    const UTerrainDesignerRerouteNode* Reroute = Cast<UTerrainDesignerRerouteNode>(SourcePin->GetOwningNode());
                    if (!Reroute)
                    {
                        break;
                    }
                    const UEdGraphPin* RerouteIn = Reroute->GetInPin();
                    SourcePin = (RerouteIn && !RerouteIn->LinkedTo.IsEmpty()) ? RerouteIn->LinkedTo[0] : nullptr;
                }
                const UTerrainDesignerNodeBase* SourceNode = SourcePin
                    ? Cast<UTerrainDesignerNodeBase>(SourcePin->GetOwningNode())
                    : nullptr;

                if (!SourceNode)
                {
                    if (!Desc.bOptional)
                    {
                        Error = FString::Printf(TEXT("%s: input '%s' is not connected."),
                            *Step.Name, *Desc.Name.ToString());
                        InProgress.Remove(Node);
                        return INDEX_NONE;
                    }
                    Step.Inputs.Add(TPair<int32, int32>(INDEX_NONE, 0));
                    Hash = HashCombine(Hash, 0x9E3779B9u);
                    continue;
                }

                const int32 SourceStep = Visit(SourceNode);
                if (SourceStep == INDEX_NONE)
                {
                    InProgress.Remove(Node);
                    return INDEX_NONE;
                }

                const TArray<FTerrainPinDesc> SourceOutputs = SourceNode->GetOutputPins();
                const int32 OutputIndex = FMath::Max(0, SourceOutputs.IndexOfByPredicate(
                    [SourcePin](const FTerrainPinDesc& Out) { return Out.Name == SourcePin->PinName; }));

                Step.Inputs.Add(TPair<int32, int32>(SourceStep, OutputIndex));
                Hash = HashCombine(Hash, HashCombine(Compiled.Steps[SourceStep].Hash, uint32(OutputIndex + 1)));
            }

            Step.Op = Node->CreateOp();
            if (!Step.Op.IsValid())
            {
                Error = FString::Printf(TEXT("%s: node cannot be evaluated."), *Step.Name);
                InProgress.Remove(Node);
                return INDEX_NONE;
            }
            Step.Hash = HashCombine(Hash, Step.Op->DataHash);

            InProgress.Remove(Node);
            const int32 Index = Compiled.Steps.Add(MoveTemp(Step));
            Compiled.StepNodes.Add(FObjectKey(Node));
            StepOfNode.Add(Node, Index);
            return Index;
        }
    };
}

UTerrainDesignerOutputNode* FTerrainDesignerGraphEvaluator::FindOutputNode(const UEdGraph* Graph)
{
    if (!Graph)
    {
        return nullptr;
    }
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        if (UTerrainDesignerOutputNode* Output = Cast<UTerrainDesignerOutputNode>(Node))
        {
            return Output;
        }
    }
    return nullptr;
}

bool FTerrainDesignerGraphEvaluator::IsReachableDownstream(const UEdGraphNode* From, const UEdGraphNode* To)
{
    if (!From || !To)
    {
        return false;
    }

    TArray<const UEdGraphNode*> Stack{ From };
    TSet<const UEdGraphNode*> Visited;
    while (!Stack.IsEmpty())
    {
        const UEdGraphNode* Current = Stack.Pop(EAllowShrinking::No);
        if (Current == To)
        {
            return true;
        }
        if (Visited.Contains(Current))
        {
            continue;
        }
        Visited.Add(Current);

        for (const UEdGraphPin* Pin : Current->Pins)
        {
            if (!Pin || Pin->Direction != EGPD_Output)
            {
                continue;
            }
            for (const UEdGraphPin* Linked : Pin->LinkedTo)
            {
                if (Linked && Linked->GetOwningNode())
                {
                    Stack.Add(Linked->GetOwningNode());
                }
            }
        }
    }
    return false;
}

bool FTerrainDesignerGraphEvaluator::Compile(
    const UEdGraph* Graph,
    const UTerrainDesignerNodeBase* TargetNode,
    int32 TargetOutput,
    const FTerrainDesignerEvalContext& Context,
    FTerrainCompiledGraph& OutCompiled,
    FString& OutError
)
{
    OutCompiled = FTerrainCompiledGraph();

    if (!Graph)
    {
        OutError = TEXT("Terrain Graph is unavailable.");
        return false;
    }
    if (!TargetNode)
    {
        TargetNode = FindOutputNode(Graph);
        TargetOutput = 0;
        if (!TargetNode)
        {
            OutError = TEXT("Add a Landscape Output node.");
            return false;
        }
    }

    FCompiler Compiler{ Context, OutCompiled, OutError };
    Compiler.ContextHash = HashContext(Context);

    const int32 TargetStep = Compiler.Visit(TargetNode);
    if (TargetStep == INDEX_NONE)
    {
        return false;
    }

    OutCompiled.TargetStep = TargetStep;
    OutCompiled.TargetOutput = FMath::Clamp(TargetOutput, 0, OutCompiled.Steps[TargetStep].NumOutputs - 1);
    OutCompiled.bTargetIsMask = TargetNode->IsMaskOutput(OutCompiled.TargetOutput);

    if (OutCompiled.bTargetIsMask)
    {
        const int32 DrapeIndex = TargetNode->GetDrapeOutputIndex(OutCompiled.TargetOutput);
        if (DrapeIndex != INDEX_NONE)
        {
            OutCompiled.DrapeStep = TargetStep;
            OutCompiled.DrapeOutput = DrapeIndex;
        }
        else if (!OutCompiled.Steps[TargetStep].Inputs.IsEmpty())
        {
            const TPair<int32, int32>& FirstInput = OutCompiled.Steps[TargetStep].Inputs[0];
            OutCompiled.DrapeStep = FirstInput.Key;
            OutCompiled.DrapeOutput = FirstInput.Value;
        }
    }
    return true;
}

bool FTerrainDesignerGraphEvaluator::Execute(
    const FTerrainCompiledGraph& Compiled,
    const FTerrainDesignerEvalContext& Context,
    FTerrainDesignerResultCache* Cache,
    FTerrainExecuteResult& OutResult,
    FString& OutError,
    TFunctionRef<void(int32 StepIndex, int32 NumSteps, const FString& StepName)> OnStepStarted
)
{
    TArray<FTerrainExecuteResult> Results;
    const FTerrainCompiledGraph* Jobs[] = { &Compiled };
    const bool bOk = ExecuteMulti(Jobs, Context, Cache, Results, OutError, OnStepStarted);
    OutResult = bOk ? MoveTemp(Results[0]) : FTerrainExecuteResult();
    return bOk;
}

bool FTerrainDesignerGraphEvaluator::ExecuteMulti(
    TConstArrayView<const FTerrainCompiledGraph*> Jobs,
    const FTerrainDesignerEvalContext& Context,
    FTerrainDesignerResultCache* Cache,
    TArray<FTerrainExecuteResult>& OutResults,
    FString& OutError,
    TFunctionRef<void(int32 StepIndex, int32 NumSteps, const FString& StepName)> OnStepStarted
)
{
    using FResult = TSharedPtr<const TArray<FTerrainHeightfield>>;
    OutResults.Reset();
    OutResults.SetNum(Jobs.Num());

    // Merge the jobs into one step list: equal hashes are the same computation.
    // Each job is topologically sorted, so appending in job order keeps the merged list sorted.
    struct FMergedStep
    {
        const FTerrainCompiledStep* Step = nullptr;
        TArray<TPair<int32, int32>> Inputs; // merged step index, output index
        int32 Uses = 0;                     // remaining consumers (merged inputs)
        TArray<TPair<int32, int32>> Targets; // (job, output) whose Target this step is
        TArray<TPair<int32, int32>> Drapes;  // (job, output) whose Drape this step is
        TArray<int32> WaterJobs;             // jobs that combine this step's water output
    };
    TArray<FMergedStep> Merged;
    TMap<uint32, int32> ByHash;
    for (int32 JobIndex = 0; JobIndex < Jobs.Num(); ++JobIndex)
    {
        const FTerrainCompiledGraph& Compiled = *Jobs[JobIndex];
        if (!Compiled.Steps.IsValidIndex(Compiled.TargetStep))
        {
            OutError = TEXT("Nothing to evaluate.");
            return false;
        }
        TArray<int32> Map;
        Map.SetNum(Compiled.Steps.Num());
        for (int32 StepIndex = 0; StepIndex < Compiled.Steps.Num(); ++StepIndex)
        {
            const FTerrainCompiledStep& Step = Compiled.Steps[StepIndex];
            int32& MergedIndex = ByHash.FindOrAdd(Step.Hash, INDEX_NONE);
            const bool bNew = MergedIndex == INDEX_NONE;
            if (bNew)
            {
                MergedIndex = Merged.Num();
                FMergedStep& New = Merged.AddDefaulted_GetRef();
                New.Step = &Step;
                for (const TPair<int32, int32>& Input : Step.Inputs)
                {
                    const int32 Source = Input.Key == INDEX_NONE ? INDEX_NONE : Map[Input.Key];
                    New.Inputs.Emplace(Source, Input.Value);
                    if (Source != INDEX_NONE)
                    {
                        ++Merged[Source].Uses;
                    }
                }
            }
            Map[StepIndex] = MergedIndex;
            if (Step.WaterOutput != INDEX_NONE)
            {
                Merged[MergedIndex].WaterJobs.AddUnique(JobIndex);
            }
        }
        Merged[Map[Compiled.TargetStep]].Targets.Emplace(JobIndex, Compiled.TargetOutput);
        if (Compiled.Steps.IsValidIndex(Compiled.DrapeStep))
        {
            Merged[Map[Compiled.DrapeStep]].Drapes.Emplace(JobIndex, Compiled.DrapeOutput);
        }
    }

    TArray<FResult> Results;
    Results.SetNum(Merged.Num());
    int32 CacheHits = 0, Computed = 0;
    for (int32 Index = 0; Index < Merged.Num(); ++Index)
    {
        if (Context.IsCancelled())
        {
            OutError = TEXT("Cancelled");
            return false;
        }

        FMergedStep& M = Merged[Index];
        const FTerrainCompiledStep& Step = *M.Step;
        FResult Cached = Cache ? Cache->Find(Step.Hash) : nullptr;
        if (Cached.IsValid())
        {
            Results[Index] = Cached;
            ++CacheHits;
        }
        else
        {
            OnStepStarted(Index, Merged.Num(), Step.Name);

            TArray<const FTerrainHeightfield*> InputViews;
            InputViews.Reserve(M.Inputs.Num());
            for (const TPair<int32, int32>& Input : M.Inputs)
            {
                InputViews.Add(Input.Key == INDEX_NONE ? nullptr : &(*Results[Input.Key])[Input.Value]);
            }

            TSharedRef<TArray<FTerrainHeightfield>> Outputs = MakeShared<TArray<FTerrainHeightfield>>();
            Outputs->SetNum(Step.NumOutputs);

            FString StepError;
            if (!Step.Op->Execute(Context, InputViews, *Outputs, StepError))
            {
                OutError = StepError.IsEmpty()
                    ? FString::Printf(TEXT("%s: evaluation failed."), *Step.Name)
                    : (StepError == TEXT("Cancelled") ? StepError : FString::Printf(TEXT("%s: %s"), *Step.Name, *StepError));
                return false;
            }
            for (const FTerrainHeightfield& Field : *Outputs)
            {
                if (!Field.IsValid() || Field.Size != Context.Resolution)
                {
                    OutError = FString::Printf(TEXT("%s: produced an invalid heightfield."), *Step.Name);
                    return false;
                }
            }
            Results[Index] = Outputs;
            ++Computed;
            if (Cache)
            {
                Cache->Add(Step.Hash, Results[Index]);
            }
        }

        // Hand out what the jobs need from this step right away...
        const TArray<FTerrainHeightfield>& Fields = *Results[Index];
        for (const TPair<int32, int32>& Target : M.Targets)
        {
            OutResults[Target.Key].Target = Fields[Target.Value];
        }
        for (const TPair<int32, int32>& Drape : M.Drapes)
        {
            OutResults[Drape.Key].Drape = Fields[Drape.Value];
        }
        // Max of every water mask (Rivers, Lakes, Sea) feeding the job's target.
        for (const int32 JobIndex : M.WaterJobs)
        {
            const FTerrainHeightfield& Mask = Fields[Step.WaterOutput];
            FTerrainHeightfield& Water = OutResults[JobIndex].Water;
            if (!Water.IsValid())
            {
                Water = Mask;
            }
            else if (Mask.Size == Water.Size)
            {
                for (int32 I = 0; I < Mask.Num(); ++I)
                {
                    Water.Data[I] = FMath::Max(Water.Data[I], Mask.Data[I]);
                }
            }
        }

        // ...and drop results nobody reads any more (the cache may still hold them),
        // so peak memory follows the graph's width, not its length.
        for (const TPair<int32, int32>& Input : M.Inputs)
        {
            if (Input.Key != INDEX_NONE && --Merged[Input.Key].Uses == 0)
            {
                Results[Input.Key].Reset();
            }
        }
        if (M.Uses == 0)
        {
            Results[Index].Reset();
        }
    }

    OutResults[0].CacheHits = CacheHits;
    OutResults[0].Computed = Computed;
    return true;
}

bool FTerrainDesignerGraphEvaluator::Evaluate(
    const UEdGraph* Graph,
    const FTerrainDesignerEvalContext& Context,
    FTerrainHeightfield& OutHeightfield,
    FString& OutError
)
{
    FTerrainCompiledGraph Compiled;
    if (!Compile(Graph, nullptr, 0, Context, Compiled, OutError))
    {
        return false;
    }
    FTerrainExecuteResult Result;
    if (!Execute(Compiled, Context, nullptr, Result, OutError, [](int32, int32, const FString&) {}))
    {
        return false;
    }
    OutHeightfield = MoveTemp(Result.Target);
    return true;
}
