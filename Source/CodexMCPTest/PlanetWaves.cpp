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

static double GSeaState = 1.0;
void PlanetWaves::SetSeaState(double Gain) { GSeaState = FMath::Clamp(Gain, 0.5, 2.0); }
double PlanetWaves::SeaState() { return GSeaState; }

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
	return Sum * WindGain(Time) * GSeaState * FMath::Clamp(DepthCm / ShoreFade, 0.0, 1.0);
}

double PlanetSurf::FetchHeight(double FetchM, double WindMs)
{
	constexpr double G = 9.81;
	const double U2 = WindMs * WindMs;
	return 0.0016 * FMath::Sqrt(G * FMath::Max(FetchM, 0.0) / U2) * U2 / G;
}

double PlanetSurf::FetchPeriod(double FetchM, double WindMs)
{
	constexpr double G = 9.81;
	return 0.286 * FMath::Pow(G * FMath::Max(FetchM, 0.0) / (WindMs * WindMs), 1.0 / 3.0) * WindMs / G;
}

double PlanetSurf::Iribarren(double TanBeta, double HeightM, double LengthM)
{
	return TanBeta / FMath::Sqrt(FMath::Max(HeightM, 1.0e-4) / FMath::Max(LengthM, 1.0e-3));
}

PlanetSurf::EBreaker PlanetSurf::BreakerKind(double Xi)
{
	return Xi < 0.5 ? EBreaker::Spilling : Xi <= 3.3 ? EBreaker::Plunging : EBreaker::Surging;
}

double PlanetSurf::DeepLength(double PeriodS)
{
	return 1.56 * PeriodS * PeriodS;
}

double PlanetSurf::HeightAtDepth(double OffshoreM, double DepthM)
{
	const double D = FMath::Max(DepthM, 0.0);
	const double Shoaled = OffshoreM * FMath::Pow(15.0 / FMath::Max(D, 0.05), 0.25);
	return FMath::Min(D >= 15.0 ? OffshoreM : Shoaled, 0.78 * D);
}

bool PlanetSurf::IsBreaking(double OffshoreM, double DepthM)
{
	const double D = FMath::Max(DepthM, 0.0);
	return D < 15.0 && OffshoreM * FMath::Pow(15.0 / FMath::Max(D, 0.05), 0.25) >= 0.78 * D;
}

double PlanetSurf::Profile(double Phase, double Xi)
{
	// 0.3 of skew on a spilling wave, 0.85 on a plunging one (its front steepens), none once it only surges.
	const double Skew = FMath::Lerp(0.3, 0.85, FMath::SmoothStep(0.4, 0.8, Xi)) * (1.0 - FMath::SmoothStep(3.3, 4.5, Xi));
	return FMath::Sin(Phase + Skew * FMath::Sin(Phase));
}

double PlanetSurf::Phase(double DepthCm, double TanBeta, double PeriodS, double Time)
{
	// The crests slow down as the water shallows (speed sqrt(g d)); summing their phase along the bed gives 2 w sqrt(d / g) / tan(beta).
	const double Omega = 2.0 * UE_DOUBLE_PI / FMath::Max(PeriodS, 0.5);
	return 2.0 * Omega * FMath::Sqrt(FMath::Max(DepthCm, 0.0) / 981.0) / FMath::Max(TanBeta, 1.0e-3) + Omega * Time;
}

double PlanetSurf::Height(double DepthCm, double TanBeta, double HsCm, double PeriodS, double Time)
{
	if (DepthCm <= 0.0 || DepthCm >= FadeDepth || TanBeta < 2.0e-3) return 0.0;
	const double HsM = HsCm / 100.0;
	const double Roll = FMath::SmoothStep(MinRoller, 1.4 * MinRoller, HsM);
	if (Roll <= 0.0) return 0.0;
	const double Xi = Iribarren(TanBeta, HsM, DeepLength(PeriodS));
	const double Fade = 1.0 - FMath::SmoothStep(0.6 * FadeDepth, FadeDepth, DepthCm);
	// Trains: the height swells and falls over a few waves.
	const double Omega = 2.0 * UE_DOUBLE_PI / FMath::Max(PeriodS, 0.5);
	const double Group = 0.8 + 0.2 * FMath::Sin(Omega * Time / 6.0);
	const double H = HeightAtDepth(HsM, DepthCm / 100.0) * 100.0 * Group;
	return 0.5 * H * Fade * Roll * Profile(Phase(DepthCm, TanBeta, PeriodS, Time), Xi);
}
