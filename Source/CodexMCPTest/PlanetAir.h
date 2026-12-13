#pragma once

#include "CoreMinimal.h"

/**
 * The ground of the sky atmosphere. The sun is cut off below it, so it has to lie under the deepest sea bed;
 * lowering it must not change the air above the sea. Heights and radii in km, as the engine counts them.
 */
namespace PlanetAir
{
	struct FAir
	{
		double BottomKm = 0.0;
		double HeightKm = 0.0;
		double Rayleigh = 0.0;          // scattering scale at the ground
		double RayleighScaleKm = 1.0;   // height over which it fades by e
		double Mie = 0.0;
		double MieScaleKm = 1.0;
	};

	/** The same air over a ground brought down to FloorKm. A ground already lower is left as it is. */
	CODEXMCPTEST_API FAir Sunk(const FAir& Air, double FloorKm);
}
