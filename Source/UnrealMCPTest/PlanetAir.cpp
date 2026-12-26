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

PlanetAir::FAir PlanetAir::Earthly(const FAir& Air, double Blue)
{
	FAir Out = Air;
	const double Depth = Air.Rayleigh * Air.RayleighScaleKm * Blue;
	if (Depth > 1.e-9) Out.Rayleigh *= EarthBlueDepth / Depth;
	return Out;
}

PlanetAir::FHue PlanetAir::HueOf(PlanetSystem::EKind Kind, double AirShare)
{
	using PlanetSystem::EKind;
	FHue Out;
	if (AirShare <= 0.05) return { 0.0, 0.0, FLinearColor::White, false };
	Out.Gas = FMath::Min(AirShare, 2.0);
	switch (Kind)
	{
	case EKind::Temperate: case EKind::Ocean: Out.Dust = AirShare; break;
	// The dust in the air scatters warm light: the sky is that of butterscotch, and bluish around the sun at dusk.
	case EKind::Desert: Out.Dust = 4.0; Out.Colour = FLinearColor(4.2f, 1.25f, 0.28f); Out.bClouds = false; break;
	case EKind::Volcanic: Out.Dust = 5.0; Out.Colour = FLinearColor(3.8f, 0.95f, 0.22f); Out.bClouds = false; break;
	case EKind::Dense: Out.Dust = 8.0; Out.Colour = FLinearColor(4.5f, 1.6f, 0.22f); break;
	case EKind::Ice: Out.Dust = 0.5; Out.Colour = FLinearColor(0.8f, 1.05f, 1.f); break;
	case EKind::GasGiant: Out.Colour = FLinearColor(3.0f, 1.3f, 0.4f); Out.bClouds = false; break;
	case EKind::IceGiant: Out.Colour = FLinearColor(0.5f, 1.2f, 1.1f); Out.bClouds = false; break;
	default: Out.bClouds = false; break;
	}
	return Out;
}
