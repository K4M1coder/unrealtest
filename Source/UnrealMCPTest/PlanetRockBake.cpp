#if WITH_EDITOR
#include "CoreMinimal.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "FractureEngineFracturing.h"
#include "GeometryCollection/GeometryCollection.h"
#include "GeometryCollection/GeometryCollectionEngineConversion.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"

namespace
{
	bool BakePlanetRock(const TCHAR* Source, const TCHAR* Name)
	{
		const FString PackageName = FString(TEXT("/Game/ProceduralPlanet/Explorer/")) + Name;
		if (FPackageName::DoesPackageExist(PackageName)) return false;
		UStaticMesh* Stone = LoadObject<UStaticMesh>(nullptr, Source);
		if (!Stone) return false;
		UPackage* Package = CreatePackage(*PackageName);
		UGeometryCollection* Asset = NewObject<UGeometryCollection>(Package, FName(Name), RF_Public | RF_Standalone);
		TArray<UMaterialInterface*> Materials;
		for (const FStaticMaterial& Slot : Stone->GetStaticMaterials()) Materials.Add(Slot.MaterialInterface);
		if (!FGeometryCollectionEngineConversion::AppendStaticMesh(Stone, Materials, FTransform::Identity, Asset)) return false;
		auto Collection = Asset->GetGeometryCollection();
		FDataflowTransformSelection All;
		All.Initialize(Collection->NumElements(FGeometryCollection::TransformGroup), true);
		const FBox Box = Stone->GetBoundingBox();
		FRandomStream Random(7781);
		TArray<FVector> Sites;
		for (int32 I = 0; I < 10; ++I) Sites.Add(Random.RandPointInBox(Box));
		const int32 First = FFractureEngineFracturing::VoronoiFracture(*Collection, All, Sites, FTransform::Identity,
			7781, 1.f, FIslandSplitSettings(false), 0.f, 0.f, 0.1f, 0.5f, 2.f, 1, 15.f, false, 10.f);
		if (First == INDEX_NONE || Collection->NumElements(FGeometryCollection::GeometryGroup) < 2) return false;
		Asset->InitializeMaterials();
		Asset->InvalidateCollection();
		Asset->UpdateConvexGeometry();
		Asset->PostEditChange();
		FAssetRegistryModule::AssetCreated(Asset);
		Package->MarkPackageDirty();
		FSavePackageArgs Save;
		Save.TopLevelFlags = RF_Public | RF_Standalone;
		const FString Path = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
		return UPackage::SavePackage(Package, Asset, *Path, Save);
	}

	FAutoConsoleCommand BakeRocks(TEXT("planet.BakeRocks"), TEXT("Bake missing rock and cliff fracture assets"),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			if (!IsRunningCommandlet()) return;
			BakePlanetRock(TEXT("/Game/MWBroadleafForest/Meshes/Rocks/SM_BF_RockLarge_A.SM_BF_RockLarge_A"), TEXT("GC_PlanetRock"));
			BakePlanetRock(TEXT("/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Slab_01/S_Cliff_Slab_01_Desert.S_Cliff_Slab_01_Desert"), TEXT("GC_PlanetCliff"));
		}));
}
#endif
