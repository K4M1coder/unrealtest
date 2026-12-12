// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TerrainDesignerTypes.h"
#include "TerrainDesignerHeightData.h"
#include "TerrainDesignerOp.h"
#include "UObject/ObjectKey.h"

class UEdGraph;
class UEdGraphNode;
class UTerrainDesignerNodeBase;
class UTerrainDesignerOutputNode;
class FTerrainDesignerResultCache;

// One node of a compiled graph. Holds no UObject references.
struct FTerrainCompiledStep
{
    TSharedPtr<FTerrainOp> Op;
    FString Name;

    // Per input pin: (step index, output index), or (INDEX_NONE, 0) when unconnected.
    TArray<TPair<int32, int32>> Inputs;

    int32 NumOutputs = 1;
    uint32 Hash = 0;

    // Output index of a water mask, or INDEX_NONE (see GetWaterOutputIndex).
    int32 WaterOutput = INDEX_NONE;
};

// Topologically sorted graph ready to run on any thread.
struct FTerrainCompiledGraph
{
    TArray<FTerrainCompiledStep> Steps;

    // Node of each step (editor bookkeeping, e.g. thumbnails). Never resolved off the game thread.
    TArray<FObjectKey> StepNodes;

    int32 TargetStep = INDEX_NONE;
    int32 TargetOutput = 0;
    bool bTargetIsMask = false;

    // When the target is a mask: heightfield the mask is draped over in 3D.
    int32 DrapeStep = INDEX_NONE;
    int32 DrapeOutput = 0;
};

struct FTerrainExecuteResult
{
    FTerrainHeightfield Target;
    FTerrainHeightfield Drape; // empty unless the target is a mask with a drape source

    // Max of every water mask (Rivers, Lakes, Sea) upstream of and including
    // the target. Empty when the chain has no water node.
    FTerrainHeightfield Water;
    int32 CacheHits = 0;
    int32 Computed = 0;
};

// Two-phase evaluation:
//   Compile (game thread): nodes -> ops holding parameter copies.
//   Execute (any thread):  runs ops in order, reusing cached results.
class TERRAINDESIGNER_API FTerrainDesignerGraphEvaluator
{
public:
    static bool Compile(
        const UEdGraph* Graph,
        const UTerrainDesignerNodeBase* TargetNode,
        int32 TargetOutput,
        const FTerrainDesignerEvalContext& Context,
        FTerrainCompiledGraph& OutCompiled,
        FString& OutError
    );

    static bool Execute(
        const FTerrainCompiledGraph& Compiled,
        const FTerrainDesignerEvalContext& Context,
        FTerrainDesignerResultCache* Cache,
        FTerrainExecuteResult& OutResult,
        FString& OutError,
        TFunctionRef<void(int32 StepIndex, int32 NumSteps, const FString& StepName)> OnStepStarted
    );

    // Runs several compiled graphs (e.g. the output plus every paint layer) in one
    // pass: steps shared between jobs run once, and results are released as soon
    // as nothing downstream needs them. OutResults[i] belongs to Jobs[i]; the
    // CacheHits / Computed totals are in OutResults[0].
    static bool ExecuteMulti(
        TConstArrayView<const FTerrainCompiledGraph*> Jobs,
        const FTerrainDesignerEvalContext& Context,
        FTerrainDesignerResultCache* Cache,
        TArray<FTerrainExecuteResult>& OutResults,
        FString& OutError,
        TFunctionRef<void(int32 StepIndex, int32 NumSteps, const FString& StepName)> OnStepStarted
    );

    // Synchronous convenience: evaluates the graph's output node.
    static bool Evaluate(
        const UEdGraph* Graph,
        const FTerrainDesignerEvalContext& Context,
        FTerrainHeightfield& OutHeightfield,
        FString& OutError
    );

    static UTerrainDesignerOutputNode* FindOutputNode(const UEdGraph* Graph);

    // True when a path of links leads from From's outputs to To.
    static bool IsReachableDownstream(const UEdGraphNode* From, const UEdGraphNode* To);
};
