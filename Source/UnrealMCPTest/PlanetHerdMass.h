#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "MassEntityHandle.h"
#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "PlanetHerd.h"
#include "PlanetHerdMass.generated.h"

/**
 * The animals of PlanetHerd as entities of Mass, the engine's crowd tool. Each animal is an entity; those of one group share the number of
 * their group, so that Mass keeps them side by side in memory and hands them out to the threads group by group.
 */
USTRUCT()
struct FPlanetAnimalFragment : public FMassFragment
{
	GENERATED_BODY()

	PlanetHerd::FAnimal Animal;
	int32 Member = 0;
};

USTRUCT()
struct FPlanetHerdFragment : public FMassConstSharedFragment
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Herd = 0;
};

class FPlanetHerds;

/** Moves every animal of the groups whose turn it is, on all threads. */
UCLASS()
class UNREALMCPTEST_API UPlanetHerdProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UPlanetHerdProcessor();
	FPlanetHerds* Herds = nullptr;

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery Animals;
};

/** The groups alive around the player. */
class UNREALMCPTEST_API FPlanetHerds
{
public:
	struct FHerd
	{
		int32 Species = 0, Seed = 0;
		bool bLives = false;
		PlanetHerd::FMind Mind;
		/** Its animals as they were at the end of the last step: what the neighbours see and what is drawn. */
		TArray<PlanetHerd::FAnimal> Were, Are;
		PlanetHerd::FGrid Grid;
		TArray<PlanetHerd::FThreat> Threats;
		TOptional<FVector3f> Prey;
		TFunction<bool(const FVector3f&)> CanGo;
		bool bAwake = true;
		/** Seconds between two steps: near ones move at each picture, far ones seldom, those out of sight not at all. */
		float Every = 0.f;
		double Last = 0.0;
		bool bTurn = false;
		float Dt = 0.f;
		TArray<FMassEntityHandle> Who;
	};

	explicit FPlanetHerds(UObject& Owner);
	~FPlanetHerds();

	int32 Add(int32 Species, int32 Seed, int32 Count, double Now);
	void Remove(int32 Herd);
	FHerd& Get(int32 Herd) { return All[Herd]; }
	const FHerd& Get(int32 Herd) const { return All[Herd]; }
	/** A step of those whose turn it is. Returns how many animals moved. */
	int32 Step(double Now);
	int32 Num() const { return Living; }
	void Keep(class FReferenceCollector& Collector) { Collector.AddReferencedObject(Processor); }

private:
	friend class UPlanetHerdProcessor;
	TSharedPtr<struct FMassEntityManager> Manager;
	TObjectPtr<UPlanetHerdProcessor> Processor;
	FMassArchetypeHandle Kind;
	TIndirectArray<FHerd> All;   // never moved: the threads hold on to them
	int32 Living = 0;
	double Now = 0.0;
};
