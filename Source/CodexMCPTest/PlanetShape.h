#pragma once

#include "CoreMinimal.h"

/** Dominant surface type, used to choose vegetation. */
enum class EPlanetBiome : uint8
{
	Underwater,
	Beach,
	Desert,
	Grassland,
	Forest,
	Rock,
	Snow
};

/**
 * Deterministic description of the planet surface. Everything (terrain, ocean depth,
 * biomes, vegetation) is derived from the seed, so the mesh, the collision and the
 * scatter always agree. Plain data: safe to copy to worker threads.
 */
struct FPlanetShape
{
	int32 Seed = 1;
	double Radius = 300000.0;          // sea level, cm
	double MountainHeight = 20000.0;   // cm above sea level
	double OceanDepth = 6000.0;        // cm below sea level

	FVector Offset[8];

	/** Lowland channels cut below sea level, so the sea, its currents and swimming fill them. */
	bool bRivers = true;

	void Init(int32 InSeed, double InRadius, double InMountainHeight, double InOceanDepth);

	/** Height relative to sea level, in cm, for a unit direction from the planet centre. */
	double Height(const FVector& Dir) const;

	/** 1 in a river bed, 0 away from it, whatever the altitude. */
	double River(const FVector& Dir) const;

	/** Tallest grass of the short patches, cm: about the height of a shoe. */
	static constexpr double ShortGrass = 11.0;

	/** 0 where the grass is short, 1 where it grows to its full height, patches tens of metres wide. */
	double GrassGrowth(const FVector& Dir) const;

	/** Surface position relative to the planet centre. */
	FVector Surface(const FVector& Dir) const { return Dir * (Radius + Height(Dir)); }

	/** Surface normal from finite differences over StepCm. */
	FVector Normal(const FVector& Dir, double StepCm) const;

	/** Material weights: R rock, G lush, B sand, A snow. */
	FLinearColor Weights(const FVector& Dir, double HeightCm, double SlopeCos) const;

	static EPlanetBiome Biome(const FLinearColor& W, double HeightCm);

	/** A dry, fairly flat spot near a coast, searched from the north pole downwards. */
	FVector FindSpawnDirection() const;
};
