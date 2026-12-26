#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlanetSkin.h"
#include "PlanetFaunaModel.generated.h"

class UStaticMesh;

/**
 * Bodies of the wild animals, one per species of PlanetFauna. A body is a set of smooth volumes (round cones,
 * ellipsoids, thin sheets for fins and wings) melted into one skin, coloured per vertex, with the data a material
 * needs to make it walk, fly or swim. Modelled one body length (or wingspan) long, X forward, Z up.
 */
namespace PlanetFaunaModel
{
	/** The skin of a species, with a vertex about every Cell body lengths. */
	UNREALMCPTEST_API PlanetSkin::FMesh Build(int32 Species, float Cell);

	/** Name of the species' mesh asset. */
	UNREALMCPTEST_API FString AssetName(int32 Species);

	/** How a four-legged body bows its head to the ground and sinks to lie; centimetres of a body 100 cm long, radians. All 0 for the others. */
	struct FStance { float ShoulderX = 0.f, ShoulderZ = 0.f, Bow = 0.f, Sink = 0.f; };
	UNREALMCPTEST_API FStance StanceOf(int32 Species);
}

/** Editor side: writes the bodies as assets, and draws them for a quick look. */
UCLASS()
class UNREALMCPTEST_API UPlanetFaunaModelLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Builds the mesh asset of a species under Folder with three levels of detail; null outside the editor. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Fauna")
	static UStaticMesh* BuildAsset(int32 Species, const FString& Folder, UMaterialInterface* Material);

	UFUNCTION(BlueprintCallable, Category = "Planet|Fauna")
	static int32 SpeciesCount();

	/** A picture of the body, traced straight from its volumes. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Fauna")
	static bool Picture(int32 Species, const FString& File, int32 Width = 480, int32 Height = 360);
};
