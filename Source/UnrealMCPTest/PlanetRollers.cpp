#include "PlanetRollers.h"
#include "PlanetShape.h"
#include "PlanetWaves.h"
#include "ProceduralPlanet.h"

namespace
{
	constexpr double LongestFetch = 2.0e7;   // the wind does not blow over more, cm
	constexpr double ShoreReach = 300000.0;  // a node this far inland still knows the sea
	constexpr double NodeSpacing = 150000.0; // at most, cm

	/** Two axes along the ground that turn smoothly with the place, the same whichever face of the cube asks. */
	void Axes(const FVector& Dir, FVector& East, FVector& North)
	{
		East = FVector::CrossProduct(FMath::Abs(Dir.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector, Dir).GetSafeNormal();
		North = FVector::CrossProduct(Dir, East);
	}
}

double PlanetRollers::Period(const FPlanetShape& Shape)
{
	return PlanetSurf::FetchPeriod(FMath::Min(PI * Shape.Radius, LongestFetch) / 100.0, PlanetSurf::Wind);
}

double PlanetRollers::Fetch(const FPlanetShape& Shape, const FVector& Dir)
{
	FVector East, North;
	Axes(Dir, East, North);
	const double Far = FMath::Min(PI * Shape.Radius, LongestFetch);
	double Longest = 0.0;
	for (int32 Way = 0; Way < 8 && Longest < Far * 0.99; ++Way)
	{
		const FVector Along = East * FMath::Cos(Way * UE_PI / 4.0) + North * FMath::Sin(Way * UE_PI / 4.0);
		double Start = Shape.Height(Dir) < 0.0 ? 0.0 : -1.0, End = Far;
		for (double S = 10000.0; S < Far; S *= 1.4)
		{
			const double A = S / Shape.Radius;
			const bool bWater = Shape.Height((Dir * FMath::Cos(A) + Along * FMath::Sin(A)).GetSafeNormal()) < 0.0;
			if (bWater && Start < 0.0) Start = S;
			if (!bWater && Start >= 0.0) { End = S; break; }
			if (Start < 0.0 && S > ShoreReach) break;
		}
		if (Start >= 0.0) Longest = FMath::Max(Longest, End - Start);
	}
	return Longest;
}

PlanetRollers::FSea PlanetRollers::NodeAt(const FPlanetShape& Shape, const FVector& Dir)
{
	FSea Sea;
	Sea.Hs = float(PlanetSurf::FetchHeight(Fetch(Shape, Dir) / 100.0, PlanetSurf::Wind) * 100.0);
	FVector East, North;
	Axes(Dir, East, North);
	double Sum = 0.0;
	int32 Count = 0;
	for (const double Ring : { 20000.0, 50000.0, 90000.0 })
	{
		for (int32 Way = 0; Way < 8; ++Way)
		{
			const FVector Along = East * FMath::Cos(Way * UE_PI / 4.0) + North * FMath::Sin(Way * UE_PI / 4.0);
			const FVector Near = (Dir + Along * (Ring / Shape.Radius)).GetSafeNormal();
			const double H = Shape.Height(Near);
			if (H >= 0.0 || H <= -PlanetSurf::FadeDepth) continue;
			const double Up = FMath::Clamp(FVector::DotProduct(Shape.Normal(Near, 400.0), Near), 0.5, 1.0);
			Sum += FMath::Sqrt(1.0 - Up * Up) / Up;
			++Count;
		}
	}
	if (Count > 0) Sea.Slope = float(FMath::Clamp(Sum / Count, 0.005, 1.0));
	return Sea;
}

double PlanetRollers::Apart(double DepthCm, double Slope, double Steepest, double Turn)
{
	// The gradient of the phase over that of an even bed: 1 there.
	const double Crowd = Steepest / Slope + 2.0 * FMath::Max(DepthCm, 0.0) * Turn / FMath::Square(Slope);
	return 1.0 - FMath::SmoothStep(1.4, 2.4, Crowd);
}

PlanetRollers::FField::FField(const FPlanetShape& InShape, const FPlanetKey& Key) : Shape(InShape)
{
	// Finer squares read the lattice cell they lie in; coarser ones, seen from afar, their own corners.
	const int32 Lattice = FMath::Max(0, FMath::CeilToInt32(FMath::Log2(Shape.Radius * (PI / 2.0) / NodeSpacing)));
	const int32 Finer = FMath::Max(0, int32(Key.Level) - Lattice);
	const FPlanetKey Cell{ Key.Face, uint8(Key.Level - Finer), Key.X >> Finer, Key.Y >> Finer };
	Share = 1.0 / double(1 << Finer);
	FromS = (Key.X - (Cell.X << Finer)) * Share;
	FromT = (Key.Y - (Cell.Y << Finer)) * Share;
	for (int32 i = 0; i < 4; ++i) Nodes[i] = NodeAt(Shape, PlanetKeyDirection(Cell, double(i & 1), double(i >> 1)));
}

PlanetRollers::FSea PlanetRollers::FField::At(double S, double T, const FVector& Dir) const
{
	const float X = float(FromS + S * Share), Y = float(FromT + T * Share);
	auto Blend = [&](float FSea::* Of) { return FMath::BiLerp(Nodes[0].*Of, Nodes[1].*Of, Nodes[2].*Of, Nodes[3].*Of, X, Y); };
	FSea Sea;
	Sea.Slope = Blend(&FSea::Slope);
	// A pond behind the beach lies under the level of the sea but has no swell of its own.
	Sea.Hs = Blend(&FSea::Hs) * float(1.0 - FMath::SmoothStep(5000.0, 20000.0, Shape.Continent(Dir) * Shape.Radius / 2.2));
	return Sea;
}
