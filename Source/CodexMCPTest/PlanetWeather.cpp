#include "PlanetWeather.h"

PlanetWeather::FState PlanetWeather::At(int32 Seed, double Seconds, const FVector& Dir, const FPlanetClimate& Climate, EPlanetBiome Biome)
{
	// A noise field sliding over the sphere: each seed has its own starting point.
	const FRandomStream Rng(Seed);
	const FVector Start(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	const double Front = FMath::PerlinNoise3D(Dir * 3.0 + Start + FVector(Seconds / FrontSeconds, 0.0, 0.0))
		+ 0.35 * FMath::PerlinNoise3D(Dir * 9.0 - Start + FVector(0.0, Seconds / (FrontSeconds * 0.4), 0.0));

	FState Out;
	// Wet places cloud over more readily, arid ones rarely do.
	Out.Cloud = float(FMath::SmoothStep(-0.25, 0.45, Front + (Climate.Moisture - 0.5) * 0.9));

	const double Falling = FMath::SmoothStep(0.6, 0.95, double(Out.Cloud)) * FMath::SmoothStep(0.25, 0.5, Climate.Moisture);
	// Between -1 and 3 degrees it sleets: a bit of both.
	const double Frozen = 1.0 - FMath::SmoothStep(-1.0, 3.0, Climate.TemperatureC);
	Out.Rain = float(Falling * (1.0 - Frozen));
	Out.Snow = float(Falling * Frozen);

	// Fog settles on soaked ground in calm, mild air, and follows the rain.
	const double Damp = FMath::SmoothStep(0.55, 0.85, Climate.Moisture) * (Biome == EPlanetBiome::Marsh ? 1.0 : 0.5);
	const double Still = FMath::PerlinNoise3D(Dir * 5.0 + Start * 0.5 + FVector(0.0, 0.0, Seconds / (FrontSeconds * 2.0)));
	const double Calm = FMath::SmoothStep(-0.2, 0.4, Still);
	Out.Fog = float(FMath::Clamp(Damp * Calm + 0.35 * Falling, 0.0, 1.0));
	return Out;
}
