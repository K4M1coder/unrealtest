#include "PlanetCockpit.h"

namespace
{
	const PlanetCockpit::FButton All[PlanetCockpit::Buttons] = {
		{ TEXT("VOL"), FVector(63.2, -25.0, 99.8) }, { TEXT("CAP"), FVector(63.2, -15.0, 99.8) }, { TEXT("PHARES"), FVector(63.2, -5.0, 99.8) },
		{ TEXT("HOLO"), FVector(63.2, 5.0, 99.8) }, { TEXT("PORTÉE"), FVector(63.2, 15.0, 99.8) }, { TEXT("SORTIE"), FVector(63.2, 25.0, 99.8) } };
}

const PlanetCockpit::FButton& PlanetCockpit::Button(int32 Index) { return All[FMath::Clamp(Index, 0, Buttons - 1)]; }

FVector PlanetCockpit::Face()
{
	const double A = FMath::DegreesToRadians(Slope);
	return FVector(-FMath::Sin(A), 0.0, FMath::Cos(A));
}

int32 PlanetCockpit::Aimed(const FVector& Eye, const FVector& Look, double Degrees)
{
	int32 Best = INDEX_NONE;
	double Most = FMath::Cos(FMath::DegreesToRadians(Degrees));
	for (int32 i = 0; i < Buttons; ++i)
	{
		const double Along = FVector::DotProduct((All[i].Place - Eye).GetSafeNormal(), Look.GetSafeNormal());
		if (Along <= Most) continue;
		Most = Along;
		Best = i;
	}
	return Best;
}

double PlanetCockpit::Pushed(double Seconds)
{
	return FMath::SmoothStep(0.1, 0.18, Seconds) * (1.0 - FMath::SmoothStep(0.28, 0.4, Seconds));
}

double PlanetCockpit::Reached(double Seconds)
{
	return FMath::SmoothStep(0.0, 0.15, Seconds) * (1.0 - FMath::SmoothStep(0.3, PressTime, Seconds));
}

int32 PlanetCockpit::HandFor(int32 Index) { return Button(Index).Place.Y < 0.0 ? 0 : 1; }

double PlanetCockpit::Nice(double Value)
{
	if (!(Value > 0.0)) return 1.0;
	const double Decade = FMath::Pow(10.0, FMath::FloorToDouble(FMath::LogX(10.0, Value) + 1.0e-9));
	for (const double Step : { 1.0, 2.0, 5.0 })
	{
		if (Value <= Step * Decade * (1.0 + 1.0e-9)) return Step * Decade;
	}
	return 10.0 * Decade;
}

double PlanetCockpit::Range(double Now, double HeightM, double SpeedMs, int32 Step)
{
	const double Want = FMath::Clamp(FMath::Max3(400.0, HeightM * 4.0, SpeedMs * 40.0) * FMath::Pow(5.0, double(FMath::Clamp(Step, 0, 2))), 400.0, 50000.0);
	// Kept until it is too small, or far too large: the figure must not dance.
	return Now >= Want * 0.999 && Now <= Want * 3.5 ? Now : Nice(Want);
}

double PlanetCockpit::Relief(double RangeM, double SpanM)
{
	const double Want = 0.35 * RangeM / FMath::Max(SpanM, 1.0);
	return Want >= 5.0 ? 5.0 : Want >= 2.0 ? 2.0 : 1.0;
}

double PlanetCockpit::LogDisc(double Distance, double Near, double Far)
{
	const double Share = FMath::Loge(FMath::Max(Distance, Near) / Near) / FMath::Loge(FMath::Max(Far / Near, 1.001));
	return 0.1 + 0.9 * FMath::Clamp(Share, 0.0, 1.0);
}

FVector PlanetCockpit::Ahead(const FVector& V, double YawRate, double Seconds)
{
	// An arc: the way turns with the nose.
	const double A = YawRate * Seconds;
	const double S = FMath::Abs(A) < 1.0e-4 ? 1.0 - A * A / 6.0 : FMath::Sin(A) / A;
	const double C = FMath::Abs(A) < 1.0e-4 ? A * 0.5 : (1.0 - FMath::Cos(A)) / A;
	return FVector(V.X * S - V.Y * C, V.X * C + V.Y * S, V.Z) * Seconds;
}

FString PlanetCockpit::Distance(double Metres)
{
	const double M = FMath::Max(0.0, Metres);
	auto Grouped = [](int64 N)
	{
		FString Out = FString::Printf(TEXT("%lld"), N);
		for (int32 i = Out.Len() - 3; i > 0; i -= 3) Out.InsertAt(i, TEXT(' '));
		return Out;
	};
	if (M < 999.5) return FString::Printf(TEXT("%.0f m"), M);
	const double Km = M / 1000.0;
	if (Km < 9.95) return FString::Printf(TEXT("%.1f km"), Km).Replace(TEXT("."), TEXT(","));
	if (Km < 999999.5) return Grouped(FMath::RoundToInt64(Km)) + TEXT(" km");
	const double Million = Km / 1.0e6;
	return Million < 99.95 ? FString::Printf(TEXT("%.1f M km"), Million).Replace(TEXT("."), TEXT(",")) : Grouped(FMath::RoundToInt64(Million)) + TEXT(" M km");
}
