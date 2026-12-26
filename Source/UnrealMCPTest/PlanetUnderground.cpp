#include "PlanetUnderground.h"

double PlanetUnderground::Infiltration(double RoofCm)
{
	return FMath::Exp(-FMath::Max(0.0, RoofCm) / 900.0);
}

double PlanetUnderground::Damp(double Surface, double RoofCm, double Soak)
{
	const double Through = Infiltration(RoofCm);
	return FMath::Clamp(0.08 + (0.6 + 0.15 * Through) * Surface + 0.65 * Through * Soak, 0.0, 1.0);
}

double PlanetUnderground::StepSoak(double Before, double Rain, double TemperatureC, double Seconds)
{
	const double Falling = TemperatureC > 0.0 ? FMath::Clamp(Rain, 0.0, 1.0) : 0.0;
	return Falling + (Before - Falling) * FMath::Exp(-FMath::Max(0.0, Seconds) / (Falling > Before ? 200.0 : 900.0));
}

double PlanetUnderground::Drop(int32 Index, double Time, double Damp, double HeightCm, double Gravity)
{
	// Each keeps its own beat, 3 to 12 s; the dry ones of a cave stop first.
	const double Own = FMath::Frac(Index * 0.618034), Beat = 3.0 + 9.0 * FMath::Frac(Index * 0.754878);
	if (Own * 0.8 + 0.12 > Damp || Gravity <= 0.0) return -1.0;
	const double T = FMath::Fmod(Time + Own * 57.0, Beat);
	const double Fallen = 0.5 * Gravity * T * T;
	return Fallen < HeightCm ? Fallen : -1.0;
}
