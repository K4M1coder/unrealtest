#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PlanetFaunaView.generated.h"

class UInstancedStaticMeshComponent;
struct FPlanetShape;

/**
 * Draws the wildlife around the viewer, one mesh per species (PlanetFaunaModel): herds, flocks, insect swarms and fish schools,
 * chosen per place by PlanetFauna (biome, temperature, depth). Lives in planet space, under the planet's
 * root, so the planet can turn under the player without moving the animals off their ground.
 */
UCLASS()
class CODEXMCPTEST_API UPlanetFaunaComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** LocalView: the viewer in planet space. Call once per frame. */
	/** LocalPawn: where the player is, for the big animals to go round them and the camera behind.
	 *  SunHeight: sine of the sun's height over the viewer; insects of the day and of the night take turns. */
	void Update(const FPlanetShape& Shape, const FVector& LocalView, const FVector& LocalPawn, double TimeSeconds, double SunHeight = 1.0);

	UFUNCTION(BlueprintPure, Category = "Planet|Fauna")
	int32 GetAnimalCount() const { return AnimalCount; }

	/** World position of the drawn animal nearest to World, of a species whose name contains Name (any if empty);
	 *  zero when none. For pictures and tests. */
	UFUNCTION(BlueprintPure, Category = "Planet|Fauna")
	FVector NearestAnimal(FVector World, const FString& Name) const;

	/** Body length (wingspan for fliers) of the first species whose name contains Name, cm; 0 if none. */
	UFUNCTION(BlueprintPure, Category = "Planet|Fauna")
	static double SizeOf(const FString& Name);

	/** Names of the species drawn now, comma separated. */
	UFUNCTION(BlueprintPure, Category = "Planet|Fauna")
	FString GetSpeciesShown() const;

	/** Side of a wildlife cell, cm: one group per species living there. */
	double CellSize = 30000.0;

	/** Groups are drawn within this distance of the viewer, cm. */
	double Range = 80000.0;

	/** Animals of one group, at most; each way of travelling has its own limit below this one (BandLimit). */
	int32 MaxPerGroup = 300;
	int32 MaxGroups = 60;

private:
	struct FGroup
	{
		int32 Species = 0;
		int32 Seed = 0;
		FVector Home = FVector::ZeroVector;    // planet-space direction of the group's centre
		FVector Along = FVector::ForwardVector, Across = FVector::RightVector;
		double Water = 0.0;
		TArray<double> Ground;                 // per member, refreshed a few at a time
		TArray<float> Rise;                    // per member, how the ground climbs along its way
		TArray<float> Spread;                  // per member, its place in the water or air column
		TArray<int8> Side;                     // per member, the side it goes round the player by (Aside)
	};

	/** The animals of one species, one instance each. */
	struct FBody
	{
		UInstancedStaticMeshComponent* Skin = nullptr;   // owned by the actor, like every component
		TArray<FTransform> Pending;
		TArray<float> Beats, Told;                       // place in the stride: wanted now, last sent
		int32 LastUsed = 0;
	};

	void Refresh(const FPlanetShape& Shape, const FVector& LocalView);
	FBody& BodyFor(int32 Species);

	TArray<FGroup> Groups;
	TMap<int32, FBody> Bodies;
	FVector LastRefresh = FVector(1.0e30);
	FVector Origin = FVector::ZeroVector;   // planet-space point the instances are counted from (float precision)
	double LastRefreshTime = -100.0;
	int32 GroundCursor = 0;
	int32 AnimalCount = 0;
};
