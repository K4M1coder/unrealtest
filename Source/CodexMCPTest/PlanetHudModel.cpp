#include "PlanetHudModel.h"

FString PlanetHudModel::Number(double Value, int32 Decimals)
{
	const double Scale = FMath::Pow(10.0, double(Decimals));
	const double Rounded = FMath::RoundToDouble(FMath::Abs(Value) * Scale) / Scale;
	FString Digits = FString::Printf(TEXT("%.*f"), Decimals, Rounded).Replace(TEXT("."), TEXT(","));
	int32 Comma = INDEX_NONE;
	const int32 Whole = Digits.FindChar(TEXT(','), Comma) ? Comma : Digits.Len();
	// Thousands apart, with a space that never breaks.
	for (int32 At = Whole - 3; At > 0; At -= 3) Digits.InsertAt(At, TEXT("\u00a0"));
	return (Value < 0.0 && Rounded > 0.0 ? TEXT("-") : TEXT("")) + Digits;
}

void PlanetHudModel::Speed(double CmPerSecond, FString& OutNumber, FString& OutUnit)
{
	const double Kmh = CmPerSecond * 0.036;
	const bool bFast = Kmh >= 3600.0;
	OutNumber = bFast ? Number(Kmh / 3600.0, 1) : Number(Kmh);
	OutUnit = bFast ? TEXT("km/s") : TEXT("km/h");
}

FString PlanetHudModel::Height(double AltitudeCm, double DepthCm)
{
	const double Metres = (DepthCm > 0.0 ? DepthCm : AltitudeCm) / 100.0;
	const FString Text = FMath::Abs(Metres) < 9999.5 ? Number(Metres) + TEXT("\u00a0m") : Number(Metres / 1000.0, Metres < 99950.0 ? 1 : 0) + TEXT("\u00a0km");
	return DepthCm > 0.0 ? TEXT("profondeur ") + Text : Text;
}

FString PlanetHudModel::Climb(double UpCmPerSecond)
{
	const double Metres = UpCmPerSecond / 100.0;
	if (FMath::Abs(Metres) < 1.5) return FString();
	return (Metres > 0.0 ? TEXT("monte ") : TEXT("descend ")) + Number(FMath::Abs(Metres)) + TEXT("\u00a0m/s");
}

void PlanetHudModel::FGauge::Step(float InShare, bool bWanted, float LowUnder, float Dt)
{
	constexpr float Linger = 1.5f;
	Share = FMath::Clamp(InShare, 0.f, 1.f);
	bLow = Share < LowUnder;
	Left = bWanted ? Linger : FMath::Max(Left - Dt, 0.f);
	Opacity = FMath::FInterpConstantTo(Opacity, Left > 0.f ? 1.f : 0.f, Dt, Left > 0.f ? 5.f : 2.f);
}

double PlanetHudModel::RingShare(double Angle, double ViewDegrees, double Aspect)
{
	const double Half = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(ViewDegrees, 5.0, 170.0)) * 0.5) / FMath::Max(0.1, Aspect);
	const double Radius = Angle < 1.4 ? FMath::Tan(Angle) / Half * 0.5 : 10.0;
	return Radius > 0.45 ? 0.0 : FMath::Max(0.018, Radius * 1.12 + 0.006);
}

void PlanetHudModel::FMark::Step(int32 What, bool bSeen, float Wanted, float Dt)
{
	if (bSeen)
	{
		if (What != Held) Loose = 1.f;
		Held = What;
		Base = Wanted;
	}
	else if (Opacity <= 0.f) Held = INDEX_NONE;
	Loose = FMath::FInterpTo(Loose, 0.f, Dt, 9.f);
	Opacity = FMath::FInterpConstantTo(Opacity, bSeen ? 1.f : 0.f, Dt, bSeen ? 6.f : 3.f);
	Radius = Base + 0.05f * Loose;
}

void PlanetHudModel::FHelp::Step(uint64 Where, float Dt)
{
	if (Where != Last)
	{
		Last = Where;
		int32& Seen = Times.FindOrAdd(Where);
		// Twice in the same place is enough: after that the player knows, or asks.
		if (Seen < 2) Left = FMath::Max(Left, Seen == 0 ? FirstTime : Again);
		else Left = 0.f;
		++Seen;
	}
	Left = FMath::Max(Left - Dt, 0.f);
	Opacity = FMath::FInterpConstantTo(Opacity, bKept || Left > 0.f ? 1.f : 0.f, Dt, bKept || Left > 0.f ? 6.f : 2.f);
}

void PlanetHudModel::FHelp::Toggle()
{
	bKept = !(bKept || Left > 0.f);
	Left = 0.f;
}
