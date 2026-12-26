#pragma once

#include "CoreMinimal.h"
#include "PlanetHydrology.h"
#include "PlanetSystem.h"

namespace PlanetWater
{
	struct FWater
	{
		FVector3f Absorption;
		FVector3f Scattering;
	};
}

/** Dominant surface type: chooses vegetation, ground tint, wildlife and weather. New values go at the end. */
enum class EPlanetBiome : uint8
{
	Underwater,     // open ocean, seen from the sea bed or the surface
	Beach,
	Desert,
	Grassland,      // lowland plains
	Forest,         // continental forest
	Rock,           // rocky peaks and cliffs
	Snow,
	Trench,
	Marsh,
	Savanna,
	HighPlains,
	TropicalForest,
	MountainForest,
	Glacier,
	Volcanic,
	Count
};

/** Long-term climate of a place; the weather of the day varies around it. */
struct FPlanetClimate
{
	double TemperatureC = 15.0;
	double Moisture = 0.5;   // 0 arid, 1 soaked
};

/**
 * Deterministic description of the planet surface. Everything (terrain, ocean depth,
 * biomes, vegetation) is derived from the seed, so the mesh, the collision and the
 * scatter always agree. Plain data: safe to copy to worker threads.
 */
struct FPlanetShape
{
	int32 Seed = 1;
	double Radius = 10000000.0;        // sea level, cm (100 km by default, R93)
	double MountainHeight = 20000.0;   // cm above sea level
	double OceanDepth = 6000.0;        // cm below sea level

	FVector Offset[11];

	/** What kind of world it is (G22). Temperate is the planet as it always was; set before Init. */
	PlanetSystem::EKind Nature = PlanetSystem::EKind::Temperate;
	/** Mean temperature at the ground and share of the home planet's air. */
	double MeanC = 15.0;
	double AirShare = 1.0;

	/** The ground of a body of a system, ready to use. */
	static FPlanetShape Of(const PlanetSystem::FBody& Body);
	/** Worlds without sea, rivers nor plants. */
	bool IsDry() const { return Nature != PlanetSystem::EKind::Temperate && Nature != PlanetSystem::EKind::Ocean; }
	bool HasAir() const { return AirShare > 0.05; }
	/** Height left by the impacts, cm: bowls below zero, rims above. Zero where the air or the lava wiped them. */
	double Craters(const FVector& Dir) const;
	/** Multiplies the ground colour: the biome's own on living worlds, the rock's on the others. */
	FLinearColor Tint(EPlanetBiome Biome, const FVector& Dir) const;

	/**
	 * The shape is written in metres (docs/specs/planete-100km.md, step 2). Everything that has a size of its own
	 * (a hill, a river, a cliff, a volcano) keeps it whatever the radius, so there are more of them on a bigger
	 * planet; continents, mountain belts and climate zones grow with the planet. Scale: radius over
	 * ShapeUnit. Rise: height of the mountains over ReliefUnit; mountains are as wide as they are high.
	 * The two units only set the frequencies of the noise: no body has that size (R93, R107).
	 */
	static constexpr double ShapeUnit = 300000.0, ReliefUnit = 20000.0;
	double Scale = 1.0;
	double Rise = 1.0;

	/** Cones with a crater, placed on land by Init: four per ShapeUnit squared, up to MostVolcanoes. Few large, many small;
	 *  most have slept long enough for plants to climb back to the summit. */
	static constexpr int32 MaxVolcanoes = 4;
	static constexpr int32 MostVolcanoes = 120;
	static constexpr double VolcanoRadius = 40000.0;   // cm, at 200 m mountains
	static constexpr double VolcanoHeight = 8000.0;    // cm above the surrounding ground
	TArray<FVector> Volcanoes;
	TArray<float> VolcanoShare;    // size of each over VolcanoSize, negative when it sleeps
	int32 VolcanoCount = 0;
	double VolcanoSize() const { return VolcanoRadius * Rise; }
	double VolcanoRise() const { return VolcanoHeight * Rise; }

	/** Channels cut below sea level along the coasts, so the sea and swimming fill them. */
	bool bRivers = true;

	/** Courses running down from the heights, their lakes and falls, cut into the relief (R88). Shared, read only. */
	bool bHydrology = true;
	TSharedPtr<const FPlanetHydrology> Hydrology;

	/** Water surface at Dir, cm above sea level: that of a course or a lake, else the sea's (0). */
	double WaterLevel(const FVector& Dir) const;

	void Init(int32 InSeed, double InRadius, double InMountainHeight, double InOceanDepth);
	/** The seed of a game: the level option "Seed" (launch menu), else -PlanetSeed=, else the map's own. */
	static int32 ChooseSeed(int32 MapSeed, const TCHAR* CommandLine, const TCHAR* LevelOption);
	/** Smallest and largest radius a game can ask for, km (the planet is 100 km or more, R93). */
	static constexpr double MinRadiusKm = 100.0, MaxRadiusKm = 10000.0;
	/** The radius of a game, cm: the level option "Radius" (km, launch menu), else -PlanetRadius=km, else the map's own. */
	static double ChooseRadius(double MapRadius, const TCHAR* CommandLine, const TCHAR* LevelOption);

	/** Height relative to sea level, in cm, for a unit direction from the planet centre. */
	double Height(const FVector& Dir) const;

	/** The same before any water course was cut into it. */
	double RawHeight(const FVector& Dir) const;
	/** Whether one may land at Dir, H above the sea: grass, hardly any slope, far enough from the coast, room and mild air if asked. */
	bool CanLand(const FVector& Dir, double H, double InlandCm, bool bOpen, bool bMild) const;

	/** 1 in a tidal channel, 0 away from it: they wind through the low ground along the coasts only (T238). */
	double River(const FVector& Dir) const;
	/** Current of the tidal channels, planet space, cm/s: along the channel, towards the sea (T239). */
	FVector Stream(const FVector& Dir) const;
	/** 1 at the bottom of a lake basin, 0 elsewhere; only inland lowlands hold one. */
	double LakeMask(const FVector& Dir) const;
	/** Water standing or running at Dir: X how clouded (0 clear sea, 1 bog), Y how brown rather than green. */
	FVector2f WaterLook(const FVector& Dir) const;
	/** What such water takes from light, per centimetre and per colour (same table as the ocean material). */
	static PlanetWater::FWater WaterCoefficients(FVector2f Look);
	/** How far one sees into such water, metres. */
	static double WaterVisibility(FVector2f Look);
	/** A swimmable spot of one kind of water, "sea", "river", "lake" or "marsh"; zero when the planet has none.
	 *  On the courses (R88): "source", "torrent", "tarn" (a lake), "fall" (the pool under the waterfall nearest
	 *  the landing site) and "fall-view" (a spot downstream of it, to look back at it). */
	FVector FindWaterDirection(const FString& Kind) const;

	/** The waterfall nearest the landing site, null when there is none. */
	const FPlanetFall* LandingFall() const;

	/** Tallest grass of the short patches, cm: about the height of a shoe. */
	static constexpr double ShortGrass = 11.0;

	/** 0 where the grass is short, 1 where it grows to its full height, patches tens of metres wide. */
	double GrassGrowth(const FVector& Dir) const;
	/** Share of the stones that lie here, 0.05 to 1: they gather in fields, with almost bare ground between them. */
	double StoneField(const FVector& Dir) const;

	/** Surface position relative to the planet centre. */
	FVector Surface(const FVector& Dir) const { return Dir * (Radius + Height(Dir)); }

	/** Surface normal from finite differences over StepCm. */
	FVector Normal(const FVector& Dir, double StepCm) const;

	/** Signed continent field: negative in the sea, positive on land. */
	double Continent(const FVector& Dir) const;

	/**
	 * How exposed the sea is here, 0 to 1 (spec houle, T177): 0 for land, lakes, rivers and marshes; growing with the
	 * distance to the coast, estimated in metres from the continent field (so it means the same on a
	 * moon and on a 1000 km planet), and with the depth, until the abysses. Never decreasing with either.
	 */
	double Exposure(const FVector& Dir) const { return Exposure(Dir, Height(Dir)); }
	/** Same, when the height of the ground there is known. */
	double Exposure(const FVector& Dir, double Ground) const;
	/** Distance to the coast, cm, estimated from the continent field (0 on land). */
	double CoastDistance(const FVector& Dir) const;
	int32 ContinentOctaves() const;

	FPlanetClimate Climate(const FVector& Dir, double HeightCm) const;
	/** Pines and spruces cling to the crags of cool, damp country, not to those of a desert. */
	static bool TreesHoldOnRock(const FPlanetClimate& Climate);

	/** 0 dry ground, 1 heart of a marsh (warm, soaked lowland). */
	double MarshMask(const FVector& Dir) const;

	/** Distance to the nearest volcano over its radius: below 1 on a cone. Which receives its index. */
	double VolcanoDistance(const FVector& Dir, int32* Which = nullptr) const;
	/** The same for its bare lava: the summit only of a volcano that sleeps. */
	double LavaDistance(const FVector& Dir) const;

	/** Material weights: R rock, G lush, B sand, A snow. */
	FLinearColor Weights(const FVector& Dir, double HeightCm, double SlopeCos) const;

	EPlanetBiome Biome(const FVector& Dir, double HeightCm, const FLinearColor& W, double SlopeCos = 1.0, bool bMarshes = true) const;
	/** 0 to 1: how much of a marsh the ground is here. The biome is one thing or another, which a mesh draws as plates cut
	 *  along its triangles (T246): what is painted follows this, which fades over hundreds of metres. */
	double MarshShare(const FVector& Dir, double HeightCm, const FLinearColor& W) const;
	/** What the ground material needs at a point: the tint of the biome and, in alpha, the water the place holds. */
	/** Water the ground holds in fair weather: banks are soaked, except on worlds without a sea (T249). */
	float GroundWater(const FPlanetClimate& Climate, EPlanetBiome Biome, double HeightCm) const;
	FLinearColor GroundLook(const FVector& Dir, double HeightCm, const FLinearColor& W, double SlopeCos) const;
	/** 1 within 150 m of the sea, 0 from 500 m inland. */
	double Seaside(const FVector& Dir) const;
	/** 1 where the climate is a hot desert's. */
	static double Arid(const FPlanetClimate& Air);

	static const TCHAR* BiomeName(EPlanetBiome Biome);

	/** Multiplies the ground colour of the biome; white leaves it as the textures are. */
	static FLinearColor GroundTint(EPlanetBiome Biome);

	/** Middle of a wide patch of the biome, zero if the planet has none. */
	FVector FindBiomeDirection(EPlanetBiome Wanted) const;
	/** Where one layer of the ground gives way to grass: "sand", "rock", "snow" or "forest". Zero when there is none. */
	FVector FindEdgeDirection(const FString& Layer) const;

	/** A dry, fairly flat spot near a coast, searched from the north pole downwards. */
	FVector FindSpawnDirection() const;
	/** Where to leave a machine around a place, from MinDistance on: dry flat ground, or water deeper than Depth on every side.
	 *  12 m clear of the places taken. Zero when there is none: nothing is then left there, never on the place itself. */
	FVector FindSiteNear(const FVector& Dir, double MinDistance, bool bWater, const TArray<FVector>& Taken, double Depth = 250.0) const;

private:
	/** Height of a world without sea: never below DryFloor. */
	double DryHeight(const FVector& Dir) const;
	static constexpr double DryFloor = 100.0;
	void BuildHydrology();
};
