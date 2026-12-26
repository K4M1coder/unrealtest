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
class UNREALMCPTEST_API UPlanetFaunaComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	/** LocalView: the viewer in planet space. Call once per frame. */
	/** LocalPawn: where the player is, for the big animals to go round them and the camera behind.
	 *  SunHeight: sine of the sun's height over the viewer; insects of the day and of the night take turns.
	 *  Noise: 0.4 the player crouches, 1 walks, 1.6 runs, 2.5 drives an engine (PlanetHerd::FThreat). */
	void Update(const FPlanetShape& Shape, const FVector& LocalView, const FVector& LocalPawn, double TimeSeconds, double SunHeight = 1.0, double Noise = 1.0);
	virtual void BeginDestroy() override;
	static void AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector);

	/** Each group alive around the player: species, how many, what it does, metres from the eye. For pictures and tests. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FString GetGroups() const;
	/** Milliseconds of the last update: the step of the animals, then all of it. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector2D GetCost() const { return Cost; }
	/** Makes the groups of a species do something for a while (0 feed, 1 rest, 2 travel, 3 watch, 4 flee). For pictures. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void Bid(const FString& Name, int32 Doing, float Seconds);

	UFUNCTION(BlueprintPure, Category = "Planet|Fauna")
	int32 GetAnimalCount() const { return AnimalCount; }

	/** World position of the drawn animal nearest to World, of a species whose name contains Name (any if empty);
	 *  zero when none. For pictures and tests. */
	UFUNCTION(BlueprintPure, Category = "Planet|Fauna")
	FVector NearestAnimal(FVector World, const FString& Name) const;
	/** Middle of the drawn animals of that name around World, and in W how far from it most of them are, cm. For pictures. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector4 CrowdAround(FVector World, const FString& Name) const;

	/** What an arrow going from A to B meets (R146), world. */
	struct FQuarry
	{
		int32 Species = INDEX_NONE;
		FVector Place = FVector::ZeroVector;
		bool bDown = false;
	};
	/** It counts the arrows: the last one brings it down, and the rest of its group runs. */
	FQuarry Shoot(const FVector& A, const FVector& B);
	/** How far from A the first beast stands beside the line to B, or Else. */
	double Sight(const FVector& A, const FVector& B, double Else) const;
	/** Something frightening there: the groups around run from it. */
	void Startle(const FVector& World, double Within);
	/** Takes up the nearest animal lying within reach; its species, or INDEX_NONE. */
	int32 Gather(const FVector& World, double Reach, bool bLookOnly = false);
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	int32 GetDownCount() const { return Down.Num(); }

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
	/** Animals alive at once in the groups that Mass moves; the nearest groups first. */
	int32 MaxAlive = 4500;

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
		/** The group in Herds, and the ground under its land: heights at the corners of squares, looked at as the animals come to them. */
		int32 Herd = INDEX_NONE;
		TMap<FIntPoint, float> Relief;
		float Square = 300.f;
		double Under = 0.0;                    // ground under the middle of a group that flies or swims
	};

	/** The animals of one species, one instance each. */
	struct FBody
	{
		UInstancedStaticMeshComponent* Skin = nullptr;   // owned by the actor, like every component
		TArray<FTransform> Pending;
		TArray<FIntPoint> Who;                           // group and member of each one drawn
		struct FPose { float Phase = 0.f, Beat = -1.f, Gait = 1.f, Graze = 0.f, Lie = 0.f; };
		TArray<FPose> Poses, Told;                       // place in the stride and stance: wanted now, last sent
		int32 LastUsed = 0;
	};

	void Refresh(const FPlanetShape& Shape, const FVector& LocalView);
	FBody& BodyFor(int32 Species);

	/** One that was shot: lies where it fell, for a while. */
	struct FDown
	{
		int32 Species = 0, Seed = 0, Member = 0;
		FQuat Facing = FQuat::Identity;
		FVector Place = FVector::ZeroVector;   // planet space, where it was hit
		double Ground = 0.0, Since = 0.0;      // height of the ground from the centre; when
	};
	TArray<FDown> Down;
	/** Taken away or gone: they do not come back with their group. */
	TSet<FIntVector> Missing;
	TMap<FIntVector, int32> Struck;
	/** Groups that run: until when, and how far ahead of their usual pace they are, s. */
	struct FFright { double Until = 0.0, Ahead = 0.0; };
	TMap<int32, FFright> Frights;
	double Clock = 0.0;
	/** Something loud a moment ago: planet space, how far it carries, until when. */
	struct FAlarm { FVector Place; double Within = 0.0, Until = 0.0; };
	TArray<FAlarm> Alarms;
	TSharedPtr<class FPlanetHerds> Herds;
	FVector2D Cost = FVector2D::ZeroVector;
	/** Steps the groups of Herds and lays out their animals. */
	void Live(const FPlanetShape& Shape, const FVector& LocalView, const FVector& LocalPawn, double Noise, double SunHeight);

	TArray<FGroup> Groups;
	TMap<int32, FBody> Bodies;
	FVector LastRefresh = FVector(1.0e30);
	FVector Origin = FVector::ZeroVector;   // planet-space point the instances are counted from (float precision)
	double LastRefreshTime = -100.0;
	int32 GroundCursor = 0;
	int32 AnimalCount = 0;
};
