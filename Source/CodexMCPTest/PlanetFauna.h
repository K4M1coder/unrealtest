#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/**
 * Wildlife as data and pure rules: which species a species table is built from, which of them can live in
 * a given cell (biome, temperature, sea depth), and where one individual of a group (school, flock, herd)
 * sits relative to its centre at a given time. No rendering, no actor: ProceduralPlanet turns this into
 * spawns and Niagara/skeletal instances.
 */
namespace PlanetFauna
{
	enum class EHabitat : uint8 { Land, Air, Sea };

	/** Where in the water column a sea species is found; meaningless for Land/Air. */
	enum class EDepth : uint8 { Surface, Seabed, Trench };

	/** When a species is out and about; a temperature band narrows this further. */
	enum class EActivity : uint8 { AllDay, Day, Night, Dawn };

	constexpr uint32 BiomeBit(EPlanetBiome Biome) { return 1u << uint8(Biome); }
	constexpr uint8 DepthBit(EDepth Depth) { return uint8(1u << uint8(Depth)); }

	/** One species: plain data, the same on every machine for a given table index. */
	struct FSpecies
	{
		const TCHAR* Name = TEXT("");
		EHabitat Medium = EHabitat::Land;

		/** Bit BiomeBit(B) set for every EPlanetBiome the species can be found in. */
		uint32 BiomeMask = 0;

		/** Bit DepthBit(D) set for every EDepth it is found at; Sea species only. */
		uint8 DepthMask = 0;

		double SizeCm = 10.0;          // adult body length (wingspan for fliers), cm
		int32 GroupSize = 1;           // individuals typically together; 1 = solitary
		double CruiseSpeedCms = 50.0;  // unhurried travel speed, cm/s
		double FleeSpeedCms = 100.0;   // speed fleeing a threat, cm/s
		EActivity Activity = EActivity::AllDay;
		double MinTemperatureC = -60.0;
		double MaxTemperatureC = 60.0;
		float Abundance = 0.3f;        // 0..1, how often it turns up where it can live
	};

	CODEXMCPTEST_API int32 NumSpecies();
	CODEXMCPTEST_API const FSpecies& GetSpecies(int32 Index);

	/** Depth bracket of a cell under water: Trench is whatever PlanetShape already called Trench, otherwise
	 *  Seabed below six tenths of the ocean's depth, Surface above. Land/Air callers can ignore the result. */
	CODEXMCPTEST_API EDepth DepthAt(EPlanetBiome Biome, double HeightCm, double OceanDepthCm);

	/** Whether Species could live in a cell with this biome, temperature and (for sea species) depth. */
	CODEXMCPTEST_API bool CanInhabit(const FSpecies& Species, EPlanetBiome Biome, double TemperatureC, EDepth Depth);

	/**
	 * Which species occupy a cell: every species that CanInhabit it, kept or dropped by a hash of
	 * Seed, CellId and the species index against its Abundance. Same inputs, same answer, anywhere.
	 */
	CODEXMCPTEST_API void SpeciesInCell(int32 Seed, int64 CellId, EPlanetBiome Biome, double TemperatureC, EDepth Depth, TArray<int32>& OutSpeciesIndices);

	/**
	 * Position of group member Member (of GroupSize, 0-based) relative to its group's centre at TimeSeconds.
	 * No state kept between calls: GroupSeed (e.g. derived from the cell) picks the group, Member its own
	 * orbit, so an individual's place in the world is a pure function of (GroupSeed, Member, Time).
	 */
	CODEXMCPTEST_API FVector MemberOffset(const FSpecies& Species, int32 GroupSeed, int32 Member, double TimeSeconds);

	/** How an animal is drawn from simple shapes. */
	enum class EBodyPlan : uint8 { Quadruped, Crawler, Flier, Swimmer };
	CODEXMCPTEST_API EBodyPlan BodyPlanOf(const FSpecies& Species);

	/**
	 * Height above sea level (cm) where an animal is carried: walkers on Ground, fliers above it, swimmers between
	 * the floor and the water surface (Water: sea 0, or a lake's level). U in [0,1] spreads swimmers in the column.
	 */
	CODEXMCPTEST_API double CarryHeight(const FSpecies& Species, double Ground, double Water, double U);

	/** Individuals drawn for one group, at most Cap. */
	CODEXMCPTEST_API int32 ShownCount(const FSpecies& Species, int32 Cap);

	/** Wing beats per second: small fliers beat faster. */
	CODEXMCPTEST_API double WingRate(const FSpecies& Species);

	/** Wing angle in degrees, up positive, at TimeSeconds for an individual of phase Phase (0..1). */
	CODEXMCPTEST_API double WingAngle(const FSpecies& Species, double TimeSeconds, double Phase);
}
