// Copyright 2026 Anjo. All Rights Reserved.

#include "PCG/TerrainDesignerPCG.h"

#include "PCGComponent.h"
#include "PCGGraph.h"
#include "PCGNode.h"
#include "PCGPin.h"
#include "Elements/Metadata/PCGAttributeRemap.h"
#include "Elements/PCGDensityFilter.h"
#include "Elements/PCGSelfPruning.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Elements/PCGSurfaceSampler.h"
#include "Elements/PCGTypedGetter.h"
#include "MeshSelectors/PCGMeshSelectorWeighted.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "UObject/UObjectIterator.h"

namespace
{
    struct FBranch
    {
        const TCHAR* Name;
        const TCHAR* Layer;
        float PointsPerSquaredMeter; // candidates before the density filter
        float ExtentMeters;          // point half size (also the pruning radius)
        float MinDensity;            // Density Filter lower bound
        const TCHAR* Mesh;           // placeholder: replace with real assets
    };

    // Trees are dense, rocks sparser, ore rare.
    const FBranch Branches[] = {
        { TEXT("Trees"), TerrainDesignerPCG::TreeLayer, 0.01f,   2.5f, 0.35f, TEXT("/Engine/BasicShapes/Cone.Cone") },
        { TEXT("Rocks"), TerrainDesignerPCG::RockLayer, 0.004f,  2.0f, 0.4f,  TEXT("/Engine/BasicShapes/Cube.Cube") },
        { TEXT("Ore"),   TerrainDesignerPCG::OreLayer,  0.002f,  1.5f, 0.3f,  TEXT("/Engine/BasicShapes/Sphere.Sphere") },
    };

    template <typename SettingsType>
    UPCGNode* AddNode(UPCGGraph& Graph, int32 X, int32 Y, const FString& Title, SettingsType*& OutSettings)
    {
        UPCGNode* Node = Graph.AddNodeOfType<SettingsType>(OutSettings);
        Node->SetNodePosition(X, Y);
        Node->SetNodeTitle(FName(*Title));
        return Node;
    }
}

void TerrainDesignerPCG::BuildScatterGraph(UPCGGraph& Graph)
{
    // Start clean (keeps the graph's own Input / Output nodes).
    TArray<UPCGNode*> Old = Graph.GetNodes();
    Graph.RemoveNodes(Old);

    const FName In = PCGPinConstants::DefaultInputLabel;
    const FName Out = PCGPinConstants::DefaultOutputLabel;

    UPCGGetLandscapeSettings* LandscapeSettings = nullptr;
    UPCGNode* Landscape = AddNode(Graph, -800, 300, TEXT("Get Landscape Data"), LandscapeSettings);
    LandscapeSettings->SamplingProperties.bGetLayerWeights = true; // layer weights become point attributes

    int32 Row = 0;
    for (const FBranch& Branch : Branches)
    {
        const int32 Y = Row++ * 300;

        UPCGSurfaceSamplerSettings* Sampler = nullptr;
        UPCGNode* SamplerNode = AddNode(Graph, -450, Y, FString::Printf(TEXT("%s: Sample"), Branch.Name), Sampler);
        Sampler->PointsPerSquaredMeter = Branch.PointsPerSquaredMeter;
        Sampler->PointExtents = FVector(Branch.ExtentMeters * 100.0f);
        Sampler->Looseness = 1.0f;

        // Landscape layer weight -> point density.
        UPCGAttributeRemapSettings* Remap = nullptr;
        UPCGNode* RemapNode = AddNode(Graph, -150, Y, FString::Printf(TEXT("%s: %s -> Density"), Branch.Name, Branch.Layer), Remap);
        Remap->InputSource.SetAttributeName(FName(Branch.Layer));
        Remap->OutputTarget.SetPointProperty(EPCGPointProperties::Density);
        Remap->InRangeMin = 0.0;
        Remap->InRangeMax = 1.0;
        Remap->OutRangeMin = 0.0;
        Remap->OutRangeMax = 1.0;

        UPCGDensityFilterSettings* Filter = nullptr;
        UPCGNode* FilterNode = AddNode(Graph, 150, Y, FString::Printf(TEXT("%s: Density Filter"), Branch.Name), Filter);
        Filter->LowerBound = Branch.MinDensity;
        Filter->UpperBound = 1.0f;

        UPCGSelfPruningSettings* Pruning = nullptr;
        UPCGNode* PruningNode = AddNode(Graph, 450, Y, FString::Printf(TEXT("%s: Self Pruning"), Branch.Name), Pruning);

        UPCGStaticMeshSpawnerSettings* Spawner = nullptr;
        UPCGNode* SpawnerNode = AddNode(Graph, 750, Y, FString::Printf(TEXT("%s: Spawn"), Branch.Name), Spawner);
        Spawner->SetMeshSelectorType(UPCGMeshSelectorWeighted::StaticClass());
        if (UPCGMeshSelectorWeighted* Selector = Cast<UPCGMeshSelectorWeighted>(Spawner->MeshSelectorParameters))
        {
            Selector->MeshEntries.Emplace(TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(Branch.Mesh)), 1);
        }

        Graph.AddEdge(Landscape, Out, SamplerNode, PCGSurfaceSamplerConstants::SurfaceLabel);
        Graph.AddEdge(SamplerNode, Out, RemapNode, In);
        Graph.AddEdge(RemapNode, Out, FilterNode, In);
        Graph.AddEdge(FilterNode, Out, PruningNode, In);
        Graph.AddEdge(PruningNode, Out, SpawnerNode, In);
    }
}

bool TerrainDesignerPCG::CreateScatterGraphAsset(FString& OutMessage)
{
    const FString PackageName = ScatterGraphPackage;
    const FString AssetName = FPackageName::GetShortName(PackageName);
    UPackage* Package = CreatePackage(*PackageName);
    if (!Package)
    {
        OutMessage = FString::Printf(TEXT("Could not create package %s."), *PackageName);
        return false;
    }
    Package->FullyLoad();

    UPCGGraph* Graph = FindObject<UPCGGraph>(Package, *AssetName);
    const bool bCreated = Graph == nullptr;
    if (bCreated)
    {
        Graph = NewObject<UPCGGraph>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
    }
    Graph->Modify();
    BuildScatterGraph(*Graph);
    Package->MarkPackageDirty();
    if (bCreated)
    {
        FAssetRegistryModule::AssetCreated(Graph);
    }

    FString Filename;
    if (!FPackageName::TryConvertLongPackageNameToFilename(PackageName, Filename, FPackageName::GetAssetPackageExtension()))
    {
        OutMessage = FString::Printf(TEXT("%s is not a mounted content path."), *PackageName);
        return false;
    }
    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
    if (!UPackage::SavePackage(Package, Graph, *Filename, SaveArgs))
    {
        OutMessage = FString::Printf(TEXT("Failed to save %s."), *Filename);
        return false;
    }
    OutMessage = FString::Printf(TEXT("Saved PCG scatter graph %s (%d nodes)."), *PackageName, Graph->GetNodes().Num());
    return true;
}

int32 TerrainDesignerPCG::RegenerateComponents(UWorld* World)
{
    if (!World)
    {
        return 0;
    }
    int32 Count = 0;
    for (TObjectIterator<UPCGComponent> It; It; ++It)
    {
        UPCGComponent* Component = *It;
        if (IsValid(Component) && Component->GetWorld() == World && Component->GetGraph())
        {
            Component->GenerateLocal(/*bForce*/ true);
            ++Count;
        }
    }
    return Count;
}
