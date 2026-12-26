#include "PlanetScales.h"

#include "Async/ParallelFor.h"
#include "Misc/Crc.h"
#include "PlanetGalaxy.h"
#include "PlanetShape.h"
#include "PlanetSystem.h"

const TCHAR* PlanetScales::Name(EScale Scale)
{
	static const TCHAR* const Names[] = { TEXT("galaxie"), TEXT("système"), TEXT("corps"), TEXT("continent"), TEXT("région"), TEXT("terrain"), TEXT("sol"), TEXT("détail") };
	return Names[int32(Scale)];
}

double PlanetScales::Width(EScale Scale)
{
	return Scale < EScale::Continent ? 0.0 : 1.0e7 * FMath::Pow(10.0, double(int32(EScale::Continent) - int32(Scale)));
}

uint32 PlanetScales::FMap::Hash() const
{
	return FCrc::MemCrc32(Values.GetData(), Values.Num() * sizeof(double), uint32(Side));
}

FVector PlanetScales::Place(EScale Scale, const FPlanetShape& Shape, const FVector& Centre, int32 Side, int32 I, int32 J)
{
	// Odd sides keep the centre on a point, at every scale.
	const double U = double(I) / FMath::Max(1, Side - 1) - 0.5, V = double(J) / FMath::Max(1, Side - 1) - 0.5;
	if (Scale <= EScale::Body)
	{
		const double Long = U * 2.0 * UE_DOUBLE_PI, Lat = V * UE_DOUBLE_PI;
		return FVector(FMath::Cos(Lat) * FMath::Cos(Long), FMath::Cos(Lat) * FMath::Sin(Long), FMath::Sin(Lat));
	}
	FVector East, North;
	Centre.FindBestAxisVectors(East, North);
	return (Centre + (East * U + North * V) * (Width(Scale) / Shape.Radius)).GetSafeNormal();
}

PlanetScales::FMap PlanetScales::Make(EScale Scale, const FPlanetShape& Shape, const FVector& Centre, int32 Side)
{
	FMap Out;
	Out.Side = Side;
	Out.Values.SetNumUninitialized(Side * Side);
	const PlanetSystem::FSystem System = Scale == EScale::System ? PlanetSystem::FSystem::MakeHome(Shape.Seed, Shape.Radius) : PlanetSystem::FSystem();
	double Farthest = 1.0;
	TArray<FVector> Places;
	for (int32 i = 0; i < System.Bodies.Num(); ++i)
	{
		Places.Add(System.At(i, 0.0));
		Farthest = FMath::Max(Farthest, Places.Last().Size());
	}
	ParallelFor(Side, [&](int32 J)
	{
		for (int32 I = 0; I < Side; ++I)
		{
			double& Value = Out.Values[J * Side + I];
			const double U = 2.0 * I / FMath::Max(1, Side - 1) - 1.0, V = 2.0 * J / FMath::Max(1, Side - 1) - 1.0;
			if (Scale == EScale::Galaxy) Value = PlanetGalaxy::Density(Shape.Seed, FVector(U, V, 0.0) * PlanetGalaxy::Reach);
			else if (Scale == EScale::System)
			{
				// The distance to the star counted in powers of ten, four of them from the middle to the edge.
				const double Out4 = FMath::Sqrt(U * U + V * V);
				const FVector At = FVector(U, V, 0.0).GetSafeNormal() * (Farthest * 1.1 * FMath::Pow(10.0, 4.0 * (Out4 - 1.0)));
				Value = System.Strongest(At, 0.0);
			}
			else Value = Shape.Height(Place(Scale, Shape, Centre, Side, I, J));
		}
	});
	return Out;
}
