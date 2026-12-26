#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlanetSkin.h"
#include "PlanetSeaFlora.generated.h"

/** What grows on the sea floor: sea grass, kelp forests, corals, fans, sponges and the worms of the trenches. */
namespace PlanetSeaFlora
{
	struct FPlant
	{
		const TCHAR* Name = TEXT("");
		const TCHAR* Biome = TEXT("Underwater");
		double Depth[3] = { 0.0, 1000.0, 2000.0 };    // cm: from, in full to, gone by
		double Water[3] = { 0.0, 5.0, 30.0 };         // degrees C: from, in full from, gone by
		float Density = 1.f;                          // per 100 square metres where it is at home
		float MinScale = 1.f, MaxScale = 1.f;
		int32 Tier = 1;                               // FPlanetSpecies::Tier
	};

	UNREALMCPTEST_API int32 Num();
	UNREALMCPTEST_API const FPlant& Get(int32 Index);
	UNREALMCPTEST_API FString AssetName(int32 Index);

	/** Share of its full density at this depth and water temperature, 0..1. */
	UNREALMCPTEST_API double Share(const FPlant& Plant, double DepthCm, double TemperatureC);

	/** Meadows, reefs and forests with bare sand between: how thick the plant grows at a place (cm), 0..1. */
	UNREALMCPTEST_API double Patch(int32 Index, const FVector& Place);

	/** The mesh of a plant, in metres; Detail 0 is the finest of three. */
	UNREALMCPTEST_API PlanetSkin::FMesh Build(int32 Index, int32 Detail);
}

UCLASS()
class UNREALMCPTEST_API UPlanetSeaFloraLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Planet|Sea")
	static UStaticMesh* BuildAsset(int32 Index, const FString& Folder, UMaterialInterface* Material);

	UFUNCTION(BlueprintCallable, Category = "Planet|Sea")
	static int32 PlantCount();
};
