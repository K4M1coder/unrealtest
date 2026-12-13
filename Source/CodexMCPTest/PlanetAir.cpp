#include "PlanetAir.h"

PlanetAir::FAir PlanetAir::Sunk(const FAir& Air, double FloorKm)
{
	const double Drop = Air.BottomKm - FloorKm;
	if (Drop <= 0.0) return Air;
	FAir Deep = Air;
	Deep.BottomKm = FloorKm;
	Deep.HeightKm += Drop;
	// Density fades exponentially from the ground: what the ground gains in depth, the scattering gains back.
	Deep.Rayleigh *= FMath::Exp(Drop / Air.RayleighScaleKm);
	Deep.Mie *= FMath::Exp(Drop / Air.MieScaleKm);
	return Deep;
}
