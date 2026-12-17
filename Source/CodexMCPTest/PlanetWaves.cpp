#include "PlanetWaves.h"

namespace
{
	// Same table as the OCEAN shaders.
	const FVector Directions[4] = { FVector(0.82, 0.33, 0.47), FVector(-0.41, 0.79, 0.45), FVector(0.21, -0.55, 0.81), FVector(-0.76, -0.28, -0.59) };
	const double Lengths[4] = { 5200.0, 3100.0, 1900.0, 1100.0 };
	const double Amplitudes[4] = { 38.0, 22.0, 12.0, 7.0 };
	// The long swell of the open sea, absent near the coasts. Its length is fixed: only its amplitude varies from place to place.
	const FVector LongDirection(0.62, -0.35, 0.70);
	constexpr double LongLength = 15000.0;
	constexpr double LongAmplitude = 24.0;
	constexpr double ShoreFade = 400.0;
	constexpr double BreezeSpeed = 130.0;
}

double PlanetWaves::WindGain(double Time)
{
	return 1.0 + 0.35 * FMath::Sin(Time * 0.061) + 0.15 * FMath::Sin(Time * 0.17);
}

FVector PlanetWaves::Wind(double Time)
{
	// The direction swings slowly, the strength follows the gusts that raise the swell.
	const double Heading = 0.6 * FMath::Sin(Time * 0.043) + 0.25 * FMath::Sin(Time * 0.71);
	const double Gust = WindGain(Time);
	return FVector(FMath::Cos(Heading), FMath::Sin(Heading), 0.0) * (BreezeSpeed * Gust * Gust);
}

FVector PlanetWaves::Current(const FVector& Local)
{
	// Flowing across each slope of two broad undulations keeps the water circling in gyres.
	const FVector Up = Local.GetSafeNormal();
	const FVector A(0.62, -0.35, 0.70), B(-0.48, 0.80, 0.36);
	const double Ka = 2.0 * UE_DOUBLE_PI / 90000.0, Kb = 2.0 * UE_DOUBLE_PI / 37000.0;
	return FVector::CrossProduct(Up, A) * (90.0 * FMath::Cos(FVector::DotProduct(Local, A) * Ka))
		+ FVector::CrossProduct(Up, B) * (60.0 * FMath::Cos(FVector::DotProduct(Local, B) * Kb + 1.3));
}

FVector PlanetWaves::Bent(const FVector& Local)
{
	// Same table as the OCEAN shaders.
	return Local + 1200.0 * FVector(
		FMath::Sin(FVector::DotProduct(Local, FVector(0.000231, 0.000147, -0.000309))),
		FMath::Sin(FVector::DotProduct(Local, FVector(-0.000283, 0.000197, 0.000119))),
		FMath::Sin(FVector::DotProduct(Local, FVector(0.000101, -0.000337, 0.000173))));
}

double PlanetWaves::ExposureScale(double Exposure)
{
	return Calm + (1.0 - Calm) * FMath::Clamp(Exposure, 0.0, 1.0);
}

double PlanetWaves::LongShare(double Exposure)
{
	return FMath::Clamp(2.0 * Exposure - 1.0, 0.0, 1.0);
}

double PlanetWaves::Height(const FVector& Local, double Time, double DepthCm, double Exposure)
{
	const FVector Read = Bent(Local);
	const double Scale = ExposureScale(Exposure);
	double Sum = 0.0;
	for (int32 i = 0; i < 4; ++i)
	{
		const double K = 2.0 * UE_DOUBLE_PI / Lengths[i];
		Sum += Amplitudes[i] * Scale * FMath::Sin(FVector::DotProduct(Read, Directions[i]) * K + Time * FMath::Sqrt(980.0 * K) + i * 1.7);
	}
	const double KL = 2.0 * UE_DOUBLE_PI / LongLength;
	Sum += LongAmplitude * LongShare(Exposure) * FMath::Sin(FVector::DotProduct(Read, LongDirection) * KL + Time * FMath::Sqrt(980.0 * KL) + 4 * 1.7);
	return Sum * WindGain(Time) * FMath::Clamp(DepthCm / ShoreFade, 0.0, 1.0);
}
