#pragma once

#include "CoreMinimal.h"

namespace PlanetGiants { struct FWave; }

/** The sea surface. M_PlanetOcean displaces its vertices with the same formula (build_materials.py). */
namespace PlanetWaves
{
	/** Highest crest above sea level, cm, in the worst storm; a rogue wave comes on top (PlanetGiants). */
	constexpr double MaxHeight = 1500.0;

	/** Share of the swell kept in sheltered water (exposure 0). */
	constexpr double Calm = 0.35;
	/** Scale of the four short waves at an exposure (0 to 1): Calm at the coast, 1 in the open sea. */
	UNREALMCPTEST_API double ExposureScale(double Exposure);
	/** Share of the three long waves (97 to 230 m) at an exposure: none up to half, all over the abysses far from any coast. */
	UNREALMCPTEST_API double LongShare(double Exposure);
	/** Height of the long waves for a state of the sea and a gust: they follow the storm as its square and hardly feel the gusts. */
	UNREALMCPTEST_API double LongGain(double SeaState, double Gust);
	/** Direction of the longest wave in the table; it runs the other way. */
	UNREALMCPTEST_API FVector LongWay();
	/** Significant height, cm, crest to trough: four times the spread of the surface, over deep water in a mean wind. */
	UNREALMCPTEST_API double Significant(double Exposure, double SeaState);
	/** How far the surface may stray, cm, from a mesh with a vertex every Spacing cm: what hides the seam between two squares. */
	UNREALMCPTEST_API double Gap(double Spacing);

	/** The rogue wave of the moment, the one the ocean shader draws. */
	UNREALMCPTEST_API void SetGiant(const PlanetGiants::FWave& Wave);

	/** How hard the wind blows on the sea, about 1; gusts last tens of seconds. */
	UNREALMCPTEST_API double WindGain(double Time);

	/** The storm raises the swell: 1 in ordinary weather. One value for the whole sea, the one the ocean shader reads as SeaState. */
	UNREALMCPTEST_API void SetSeaState(double Gain);
	UNREALMCPTEST_API double SeaState();

	/** The breeze that raises the sea, along the ground, cm/s; what one feels on land has gusts and storms on top (PlanetStorm::Wind). */
	UNREALMCPTEST_API FVector Wind(double Time);

	/** Fastest sea current, cm/s. */
	constexpr double MaxCurrent = 150.0;

	/** Surface current at a planet space position: large gyres along the sphere. Same formula as the ocean shader. */
	UNREALMCPTEST_API FVector Current(const FVector& Local);

	/** Where the waves are read for a planet space position: slow undulations bend their straight fronts, which
	 *  would draw a lattice seen from above. Same formula as the ocean shader. */
	UNREALMCPTEST_API FVector Bent(const FVector& Local);

	/** The same without the rogue wave. */
	UNREALMCPTEST_API double Swell(const FVector& Local, double Time, double DepthCm, double Exposure = 1.0);
	/** Wave height above sea level at a planet space position. Waves die out in shallow water. */
	UNREALMCPTEST_API double Height(const FVector& Local, double Time, double DepthCm, double Exposure = 1.0);

	/** How fast the water rises under a body that floats, cm/s: a spring alone stays metres behind a wave of the open sea. */
	struct FRide
	{
		UNREALMCPTEST_API double Step(double Surface, double Dt);
		double Rise = 0.0;
	private:
		double Last = 0.0;
		bool bKnown = false;
	};
}

/** Waves at the shore (spec rouleaux, T176): their size follows the stretch of water the wind blows over, their shape the slope of the bed. */
namespace PlanetSurf
{
	/** The wind of the formulas, m/s. */
	constexpr double Wind = 7.0;
	/** Under this height (m) there is no roller, only chop. */
	constexpr double MinRoller = 0.10;
	/** The bed is read down to this depth (cm) and the rollers fade in under 10 m of water. */
	constexpr double FadeDepth = 1000.0;
	enum class EBreaker : uint8 { Spilling, Plunging, Surging };

	/** Significant height (m) and period (s) over a fetch (m) with a wind (m/s): JONSWAP, limited by the fetch. */
	UNREALMCPTEST_API double FetchHeight(double FetchM, double WindMs);
	UNREALMCPTEST_API double FetchPeriod(double FetchM, double WindMs);
	/** Iribarren number: bed slope over the root of the steepness. */
	UNREALMCPTEST_API double Iribarren(double TanBeta, double HeightM, double LengthM);
	/** Spilling under 0.5, plunging up to 3.3, surging above. */
	UNREALMCPTEST_API EBreaker BreakerKind(double Xi);
	/** Wavelength in deep water, m. */
	UNREALMCPTEST_API double DeepLength(double PeriodS);
	/** Height (m) of a wave of offshore height H0 over DepthM of water: it grows as it shoals (Green's law from 15 m), and never exceeds 0.78 of the depth. */
	UNREALMCPTEST_API double HeightAtDepth(double OffshoreM, double DepthM);
	/** True when the wave would be taller than the water allows: it is breaking. */
	UNREALMCPTEST_API bool IsBreaking(double OffshoreM, double DepthM);
	/** Crest shape (-1 to 1) of a wave at a phase: steeper on its front as the break goes from spilling to plunging, a plain swell when surging. */
	UNREALMCPTEST_API double Profile(double Phase, double Xi);
	/** Phase at a depth: the crests run along the isobaths and travel to the shore (radians). */
	UNREALMCPTEST_API double Phase(double DepthCm, double TanBeta, double PeriodS, double Time);
	/** Surface above sea level, cm, of the rollers at a depth (cm) in front of a bed of slope TanBeta, for offshore height Hs (cm) and period (s). */
	UNREALMCPTEST_API double Height(double DepthCm, double TanBeta, double HsCm, double PeriodS, double Time);
}
