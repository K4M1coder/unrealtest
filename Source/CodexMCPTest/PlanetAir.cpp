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

PlanetAir::FAir PlanetAir::Fitted(const FAir& Map, double RadiusKm, double ThicknessKm)
{
	constexpr double GroundUnderSeaKm = 0.01;
	FAir Air = Map;
	Air.BottomKm = RadiusKm - GroundUnderSeaKm;
	Air.HeightKm = ThicknessKm + GroundUnderSeaKm;
	return Air;
}

PlanetAir::FAir PlanetAir::Thickened(const FAir& Air, double ScaleKm)
{
	FAir Out = Air;
	const double Ratio = FMath::Max(1.0, ScaleKm / FMath::Max(Air.RayleighScaleKm, 1.e-6));
	Out.RayleighScaleKm = Air.RayleighScaleKm * Ratio;
	Out.Rayleigh = Air.Rayleigh / Ratio;
	Out.MieScaleKm = Air.MieScaleKm * Ratio;
	Out.Mie = Air.Mie / Ratio;
	Out.HeightKm = FMath::Max(Air.HeightKm, 8.0 * Out.RayleighScaleKm);
	return Out;
}
