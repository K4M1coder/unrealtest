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

	/**
	 * How the animals of a group travel. Solitary: each on its own winding way. Herd: all along the same way, looking the same way.
	 * School: a tight volume that twists, its turns running from head to tail. Flock: the same, wider and always changing.
	 * Vee: two files behind a leader. Orbit: wide circles, slowly up and down. Swarm: a cloud that stays, nervous within.
	 */
	enum class EBand : uint8 { Solitary, Herd, School, Flock, Vee, Orbit, Swarm };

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
		EBand Band = EBand::Solitary;
	};

	UNREALMCPTEST_API int32 NumSpecies();
	UNREALMCPTEST_API const FSpecies& GetSpecies(int32 Index);

	/** Depth bracket of a cell under water: Trench is whatever PlanetShape already called Trench, otherwise
	 *  Seabed below six tenths of the ocean's depth, Surface above. Land/Air callers can ignore the result. */
	UNREALMCPTEST_API EDepth DepthAt(EPlanetBiome Biome, double HeightCm, double OceanDepthCm);

	/** Whether Species could live in a cell with this biome, temperature and (for sea species) depth. */
	UNREALMCPTEST_API bool CanInhabit(const FSpecies& Species, EPlanetBiome Biome, double TemperatureC, EDepth Depth);

	/**
	 * Which species occupy a cell: every species that CanInhabit it, kept or dropped by a hash of
	 * Seed, CellId and the species index against its Abundance. Same inputs, same answer, anywhere.
	 */
	UNREALMCPTEST_API void SpeciesInCell(int32 Seed, int64 CellId, EPlanetBiome Biome, double TemperatureC, EDepth Depth, TArray<int32>& OutSpeciesIndices);

	/**
	 * Position of group member Member (0-based) relative to its group's home at TimeSeconds, Z up and down from the height
	 * the group is carried at. No state kept between calls: GroupSeed (e.g. derived from the cell) picks the group's way,
	 * a closed curve around its home; whoever travels further back passes the same place later.
	 */
	UNREALMCPTEST_API FVector MemberOffset(const FSpecies& Species, int32 GroupSeed, int32 Member, double TimeSeconds);

	/** No member ever goes further than this from its group's home (cm, along the ground). */
	UNREALMCPTEST_API double GroupReach(const FSpecies& Species);

	/** Half the height of the group itself, cm: a school keeps that much water above and below. */
	UNREALMCPTEST_API double GroupHalfHeight(const FSpecies& Species);

	/** Whether the group is carried as one body, over the ground under its leader. */
	UNREALMCPTEST_API bool TravelsAsOne(EBand Band);

	/** Most animals drawn for one group. */
	UNREALMCPTEST_API int32 BandLimit(EBand Band);

	/** Whether the species is out, the sun standing SunHeight (sine of its height) over the place. */
	UNREALMCPTEST_API bool IsAwake(const FSpecies& Species, double SunHeight);

	/** How far to the side an animal walks to go round someone in its way: X and Y are where it would be, along and across its way,
	 *  seen from them; the result replaces Y. It never comes nearer than Room, starts to turn three times as far, and those who
	 *  follow each other keep their order. Side: 1 or -1 from the moment it starts to turn, 0 before: kept by the caller, so that
	 *  it does not change its mind on the way (T265). */
	UNREALMCPTEST_API double Aside(double X, double Y, double Room, int8& Side);

	/** Turns a body (nose along X, back along Z) from the direction Dir it is at towards Ahead, where it will be a moment
	 *  later, both seen from the centre of the planet. Fallback: the way it looks when it does not move at all.
	 *  Rise: how much the ground climbs along the way (0.3: three metres in ten), for those who stand on it. */
	UNREALMCPTEST_API FQuat FacingAlong(const FVector& Dir, const FVector& Ahead, const FVector& Fallback, double Rise = 0.0);

	/** How an animal is drawn from simple shapes. */
	enum class EBodyPlan : uint8 { Quadruped, Crawler, Flier, Swimmer };
	UNREALMCPTEST_API EBodyPlan BodyPlanOf(const FSpecies& Species);

	/**
	 * Height above sea level (cm) where an animal is carried: walkers on Ground, fliers above it, swimmers between
	 * the floor and the water surface (Water: sea 0, or a lake's level). U in [0,1] spreads swimmers in the column.
	 */
	UNREALMCPTEST_API double CarryHeight(const FSpecies& Species, double Ground, double Water, double U);

	/** Temperature of the sea at a depth, from that of its surface: near 3 degrees in the deep. OceanDepthCm sets the scale. */
	UNREALMCPTEST_API double WaterTemperature(double SurfaceC, double DepthCm, double OceanDepthCm);

	/** Least depth of water (cm) a sea animal enters: a whale keeps off the shore, a crab does not. */
	UNREALMCPTEST_API double LeastDepth(const FSpecies& Species);

	/** Individuals drawn for one group, at most Cap. */
	UNREALMCPTEST_API int32 ShownCount(const FSpecies& Species, int32 Cap);

	/** Wing beats per second: small fliers beat faster. */
	UNREALMCPTEST_API double WingRate(const FSpecies& Species);

	/** Cycles per second of the limbs: wing beats for fliers; for the others the strides or tail strokes that
	 *  carry them at their cruise speed, so that feet do not slide. */
	UNREALMCPTEST_API double BeatRate(const FSpecies& Species);

	/** Share of the time a flier glides on still wings, 0..1. */
	UNREALMCPTEST_API double GlideShare(const FSpecies& Species);
}
