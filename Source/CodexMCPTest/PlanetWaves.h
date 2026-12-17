#pragma once

#include "CoreMinimal.h"

/** The sea surface. M_PlanetOcean displaces its vertices with the same formula (build_materials.py). */
namespace PlanetWaves
{
	/** Highest crest above sea level, cm (the four short waves and the long one, at the strongest gust). */
	constexpr double MaxHeight = 160.0;

	/** Share of the swell kept in sheltered water (exposure 0). */
	constexpr double Calm = 0.35;
	/** Scale of the four short waves at an exposure (0 to 1): Calm at the coast, 1 in the open sea. */
	CODEXMCPTEST_API double ExposureScale(double Exposure);
	/** Share of the long wave (150 m) at an exposure: none up to half, all above the abysses' threshold. */
	CODEXMCPTEST_API double LongShare(double Exposure);

	/** How hard the wind blows on the sea, about 1; gusts last tens of seconds. */
	CODEXMCPTEST_API double WindGain(double Time);

	/** The one wind of the planet (hair, vegetation), along the ground, cm/s. Same gusts as the sea. */
	CODEXMCPTEST_API FVector Wind(double Time);

	/** Fastest sea current, cm/s. */
	constexpr double MaxCurrent = 150.0;

	/** Surface current at a planet space position: large gyres along the sphere. Same formula as the ocean shader. */
	CODEXMCPTEST_API FVector Current(const FVector& Local);

	/** Where the waves are read for a planet space position: slow undulations bend their straight fronts, which
	 *  would draw a lattice seen from above. Same formula as the ocean shader. */
	CODEXMCPTEST_API FVector Bent(const FVector& Local);

	/** Wave height above sea level at a planet space position. Waves die out in shallow water. */
	CODEXMCPTEST_API double Height(const FVector& Local, double Time, double DepthCm, double Exposure = 1.0);
}
