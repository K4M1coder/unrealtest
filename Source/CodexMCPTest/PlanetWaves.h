#pragma once

#include "CoreMinimal.h"

/** The sea surface. M_PlanetOcean displaces its vertices with the same formula (build_materials.py). */
namespace PlanetWaves
{
	/** Highest crest above sea level, cm. */
	constexpr double MaxHeight = 130.0;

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
	CODEXMCPTEST_API double Height(const FVector& Local, double Time, double DepthCm);
}
