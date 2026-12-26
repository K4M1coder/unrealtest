#pragma once

#include "CoreMinimal.h"
#include "PlanetSystem.h"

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

	/**
	 * The air of the map, on a planet of another size (docs/specs/planete-100km.md, step 6): the ground lies 10 m
	 * under the sea and the sky ends ThicknessKm above it, scattering unchanged since it depends on the height
	 * above the ground. RadiusKm is the sea level. At the radius the map was made for, the map's own air.
	 */
	UNREALMCPTEST_API FAir Fitted(const FAir& Map, double RadiusKm, double ThicknessKm);

	/**
	 * The same amount of air spread over ScaleKm of height instead of the map's (never less than it): the ground
	 * keeps its sky while the sky stays blue higher up, where planes fly among the clouds. The haze stretches by the
	 * same ratio; the top of the sky goes up to 8 scale heights so the air is not cut off.
	 */
	UNREALMCPTEST_API FAir Thickened(const FAir& Air, double ScaleKm);
	/** The same air made as deep to look through as that of the Earth: what gives the sky of noon its light. Blue is the map's own coefficient. */
	UNREALMCPTEST_API FAir Earthly(const FAir& Air, double Blue);
	/** Share of the blue light the air of the Earth takes from a ray straight down, as an optical depth. */
	constexpr double EarthBlueDepth = 0.265;

	/** What makes the sky of a world its own: shares of the gas and dust of home, colour over that of home, and clouds or not. */
	struct FHue
	{
		double Gas = 1.0;
		double Dust = 1.0;
		FLinearColor Colour = FLinearColor::White;
		bool bClouds = true;
	};
	UNREALMCPTEST_API FHue HueOf(PlanetSystem::EKind Kind, double AirShare);

	/** The same air over a ground brought down to FloorKm. A ground already lower is left as it is. */
	UNREALMCPTEST_API FAir Sunk(const FAir& Air, double FloorKm);
}
