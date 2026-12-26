#include "PlanetParting.h"

namespace
{
	/** What a car flattens gets up slower than what a walker brushes aside. */
	double PartingSlowness(double Radius) { return FMath::GetMappedRangeValueClamped(FVector2D(100.0, 320.0), FVector2D(1.0, 2.5), Radius); }
	constexpr double PartingLife = 3.5;
}

double FPlanetParting::Press(double Age, double Radius)
{
	if (Age <= 0.0) return 1.0;
	const double T = Age / PartingSlowness(Radius);
	if (T >= PartingLife) return 0.0;
	// A damped spring let go at rest: starts gently, swings a tenth past upright after 1.2 s.
	return FMath::Exp(-1.8 * T) * (FMath::Cos(2.6 * T) + 1.8 / 2.6 * FMath::Sin(2.6 * T));
}

void FPlanetParting::Touch(uint32 Owner, const FVector& Local, double Radius, double Time)
{
	FPatch* Mine = nullptr;
	for (FPatch& Patch : Patches)
	{
		if (Patch.bHeld && Patch.Owner == Owner) { Mine = &Patch; break; }
	}
	if (Mine)
	{
		const double Gone = FVector::Dist(Mine->From, Local);
		if (Gone < Radius * 1.4)
		{
			Mine->Local = Local;
			Mine->Radius = Radius;
			Mine->bSeen = true;
			return;
		}
		// Left where it last was: a body that jumped away leaves nothing in between.
		Mine->bHeld = false;
		Mine->Left = Time;
	}
	// A free patch, or the one that shows least among those let go. Held ones are never taken.
	FPatch* Best = nullptr;
	double Least = 2.0;
	for (FPatch& Patch : Patches)
	{
		if (Patch.bHeld) continue;
		const double Shown = Patch.Radius > 0.0 ? FMath::Max(1.0 - (Time - Patch.Left) / (PartingLife * PartingSlowness(Patch.Radius)), 0.0) : -1.0;
		if (Shown < Least) { Least = Shown; Best = &Patch; }
	}
	if (!Best) return;
	Best->Local = Best->From = Local;
	Best->Radius = Radius;
	Best->Owner = Owner;
	Best->bHeld = Best->bSeen = true;
}

void FPlanetParting::Step(double Time)
{
	for (FPatch& Patch : Patches)
	{
		if (Patch.bHeld && !Patch.bSeen)
		{
			Patch.bHeld = false;
			Patch.Left = Time;
		}
		Patch.bSeen = false;
		if (!Patch.bHeld && Patch.Radius > 0.0 && Time - Patch.Left > PartingLife * PartingSlowness(Patch.Radius)) Patch.Radius = 0.0;
	}
}

float FPlanetParting::Pack(const FPatch& Patch, double Time)
{
	if (Patch.Radius <= 0.0) return 0.f;
	const double Down = Patch.bHeld ? 1.0 : Press(Time - Patch.Left, Patch.Radius);
	return float(FMath::FloorToDouble(Patch.Radius) + 0.5 + 0.45 * FMath::Clamp(Down, -1.0, 1.0));
}

FVector2D FPlanetParting::Unpack(float W)
{
	return W <= 0.f ? FVector2D::ZeroVector : FVector2D(FMath::FloorToDouble(W), (FMath::Frac(double(W)) - 0.5) / 0.45);
}
