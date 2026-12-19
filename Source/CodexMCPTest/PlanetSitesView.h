#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PlanetSites.h"
#include "PlanetSitesView.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMesh;

/**
 * Builds the points of interest near the viewer (B7) from the wood and stone meshes of the project, each stretched to
 * the box its piece asks for. Lives in planet space, under the planet's root, like the vegetation.
 */
UCLASS()
class CODEXMCPTEST_API UPlanetSitesComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UPlanetSitesComponent();

	/** The sites of the planet as it is now (a new planet brings a new atlas) and the viewer in planet space. Call once
	 *  per frame. */
	void Update(const TSharedPtr<PlanetSites::FAtlas>& Planet, const FVector& LocalView);

	/** Kinds of the sites drawn now with their number of pieces, as "camp 33, dock 90". */
	UFUNCTION(BlueprintPure, Category = "Planet|Sites")
	FString GetSitesShown() const;

	/** Sites are built within this distance of the viewer, cm. */
	double Range = 150000.0;
	/** Material of the ground and of the cave walls, the planet's own. */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Ground;

	/** One can touch them within this distance of their edge, cm. */
	double SolidRange = 8000.0;

private:
	struct FShown
	{
		PlanetSites::FSite Site;
		TArray<TWeakObjectPtr<USceneComponent>> Parts;
		int32 Pieces = 0;
		bool bSolid = false;
	};

	void Hide(int32 Index);
	void ShowCave(FShown& Place);
	void Show(const PlanetSites::FSite& Site);

	/** One per EPart. Found by the class itself, so that they are packaged with it. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Meshes;

	TSharedPtr<PlanetSites::FAtlas> Atlas;
	TArray<FShown> Shown;
	FVector LastLook = FVector(1.0e30);
};
