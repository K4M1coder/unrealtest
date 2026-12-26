#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Async/Future.h"
#include "PlanetSites.h"
#include "PlanetUnderground.h"
#include "PlanetSitesView.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class USkyLightComponent;
namespace PlanetCaves { struct FMesh; }
class UStaticMesh;

/**
 * Builds the points of interest near the viewer (B7) from the wood and stone meshes of the project, each stretched to
 * the box its piece asks for. Lives in planet space, under the planet's root, like the vegetation.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetSitesComponent : public USceneComponent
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

	/** Share of the daylight where the viewer is: 1 outside, 0 deep in a cave. */
	double GetDaylight() const { return Daylight; }
	/** The medium where the viewer is: every system reads this one. */
	const PlanetUnderground::FAround& GetAround() const { return Around; }
	/** How far under the face of an underground stream a point in planet space is, cm; 0 out of the water. */
	double StreamDepth(const FVector& Local) const;

private:
	struct FShown
	{
		PlanetSites::FSite Site;
		TArray<TWeakObjectPtr<USceneComponent>> Parts;
		TArray<TWeakObjectPtr<USceneComponent>> Decor;   // one never touches it
		TWeakObjectPtr<class APlanetSiteDressing> Dressing;
		/** The day that comes in by the mouth of a cave. */
		TWeakObjectPtr<class URectLightComponent> Mouth;
		/** The rock of a cave, the water the land above holds and the rain that sank into it; its dripping stalactites. */
		TWeakObjectPtr<UPrimitiveComponent> Rock;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Drops;
		TArray<FVector4> Tips;     // from the origin of the drops; W: height over the floor, cm
		double Surface = 0.0, Soak = 0.0, SoakShown = -1.0;
		int32 Pieces = 0;
		bool bSolid = false;
		/** The inside of a cave, worked out away from the game thread. */
		TFuture<TSharedPtr<PlanetCaves::FMesh>> Cave;
	};

	void Hide(int32 Index);
	void ShowCave(FShown& Place, const PlanetCaves::FMesh& Cave);
	/** The sky does not shine through the rock: its light follows the viewer into a cave. */
	void DimSky(const FVector& LocalView);
	/** The damp of the caves, their drops, and the medium around the viewer. */
	void Seep(const FVector& LocalView);
	void Show(const PlanetSites::FSite& Site);

	/** One per EPart. Found by the class itself, so that they are packaged with it. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Meshes;

	/** One per PlanetCaves::EDecor. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> CaveMeshes;

	TSharedPtr<PlanetSites::FAtlas> Atlas;
	TArray<FShown> Shown;
	FVector LastLook = FVector(1.0e30);
	TWeakObjectPtr<USkyLightComponent> Sky;
	float SkyIntensity = 1.f;
	TWeakObjectPtr<class ULightComponent> NightFill;
	float NightIntensity = 0.f;
	double Daylight = 1.0;
	float Ambient = 1.f;   // gain of the sky light at night (UPlanetSky::GetAmbientGain)
	PlanetUnderground::FAround Around;
};
