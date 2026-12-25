#include "PlanetRipples.h"

bool FPlanetRipples::Touch(uint32 Source, const FVector& Local, double Rise, double Size, double Along, double Down, double Time)
{
	if (Bodies.Num() > 64) Bodies.Empty();
	FBody& Body = Bodies.FindOrAdd(Source);
	const bool bCrossing = FMath::Abs(Rise) < Size;
	const bool bBroke = bCrossing && !Body.bCrossing;
	Body.bCrossing = bCrossing;
	if (!bCrossing) return false;

	// Big or fast bodies leave their rings further apart.
	const double Spacing = FMath::Max3(45.0, Size * 0.5, Along * 0.28);
	const double Wait = Time - Body.Time;
	const bool bMoved = FVector::DistSquared(Local, Body.Last) > Spacing * Spacing && Wait > 0.12;
	if (!bBroke && !bMoved && Wait < 1.3) return false;

	const double Bulk = FMath::Clamp(Size / 90.0, 0.4, 2.5);
	const double Strength = bBroke ? 1.5 + FMath::Abs(Down) / 110.0 : bMoved ? 1.0 + Along / 160.0 : 0.6;
	FRing& Ring = Rings[Next];
	Next = (Next + 1) % Count;
	Ring.Local = Local;
	Ring.Born = Time;
	Ring.Strength = float(FMath::Clamp(Strength * Bulk, 0.5, 8.0));
	Body.Last = Local;
	Body.Time = Time;
	return true;
}

float FPlanetRipples::Pack(const FRing& Ring, double Time)
{
	const double Age = Time - Ring.Born;
	if (Age < 0.0 || Age >= Life || Ring.Strength <= 0.f) return 0.f;
	return float(FMath::RoundToDouble(Ring.Strength * 2.0) * 10.0 + Age);
}

void FPlanetWake::Step(const FVector& Stern, double InSpeed, double Time)
{
	if (InSpeed < 100.0)
	{
		Leave();
		return;
	}
	Speed = InSpeed;
	const FPoint Now{ Stern, Time, float(0.15 + 0.85 * FMath::Clamp((InSpeed - 100.0) / 1100.0, 0.0, 1.0)), bOn };
	// The first point follows the stern; it stays behind once far enough from the one before.
	const double Spacing = FMath::Max(120.0, InSpeed * Life / (Count - 2));
	if (!bOn || Points.Num() < 2 || !Points[0].bJoined || FVector::Dist(Points[0].Local, Points[1].Local) > Spacing)
	{
		if (Points.Num() == Count) Points.Pop(EAllowShrinking::No);
		Points.Insert(Now, 0);
	}
	else Points[0] = Now;
	bOn = true;
}

void FPlanetWake::Age(double Time)
{
	while (Points.Num() && Time - Points.Last().Born > Life) Points.Pop(EAllowShrinking::No);
	if (Points.Num()) Points.Last().bJoined = false;
	if (Points.IsEmpty()) bOn = false;
}

float FPlanetWake::Pack(const FPoint& Point, double Time)
{
	const float W = float(FMath::Max(1.0, FMath::RoundToDouble(Point.Power * 100.0)) * 100.0 + FMath::Clamp(Time - Point.Born, 0.0, 99.0));
	return Point.bJoined ? W : -W;
}

double FPlanetWake::Opening() const
{
	const double Froude = Speed / FMath::Sqrt(980.0 * 2.0 * FMath::Max(HalfLength, 50.0));
	return 0.354 * FMath::Clamp(0.9 / FMath::Max(Froude, 0.01), 0.45, 1.0);
}
