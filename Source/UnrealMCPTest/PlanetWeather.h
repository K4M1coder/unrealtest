#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/**
 * The weather of the day over the climate of the place: fronts drift across the planet and bring cloud,
 * then rain or snow according to the temperature, and fog where the air is soaked. Pure and deterministic.
 */
namespace PlanetWeather
{
	struct FState
	{
		float Cloud = 0.f;   // 0 clear sky, 1 overcast
		float Rain = 0.f;    // 0..1
		float Snow = 0.f;    // 0..1
		float Fog = 0.f;     // 0..1
		float Storm = 0.f;   // 0..1: squalls, and lightning when it rains (PlanetStorm)
	};

	/** Seconds for a front to move by one of its own widths. */
	constexpr double FrontSeconds = 180.0;

	UNREALMCPTEST_API FState At(int32 Seed, double Seconds, const FVector& Dir, const FPlanetClimate& Climate, EPlanetBiome Biome);

	/** What becomes of that weather on a world of another kind: nothing without air, dust on the deserts, a lid of cloud on the dense ones. */
	UNREALMCPTEST_API FState OnWorld(const FState& Weather, const FPlanetShape& World);
}
