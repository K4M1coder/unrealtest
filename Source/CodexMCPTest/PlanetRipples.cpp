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
