#include "PlanetGalaxy.h"
#include "PlanetSystem.h"

namespace PlanetGalaxy
{
	uint32 Mix(uint32 H)
	{
		H ^= H >> 16; H *= 0x7feb352du;
		H ^= H >> 15; H *= 0x846ca68bu;
		return H ^ (H >> 16);
	}

	uint32 CellHash(int32 Galaxy, const FIntVector& Cell)
	{
		return Mix(Mix(Mix(uint32(Cell.X) * 73856093u + uint32(Galaxy)) ^ uint32(Cell.Y) * 19349663u) ^ uint32(Cell.Z) * 83492791u);
	}
}

double PlanetGalaxy::Density(int32 Galaxy, const FVector& Place)
{
	const double R = Place.Size2D() / Reach, Z = FMath::Abs(Place.Z) / Reach;
	if (R > 1.0 || Z > 0.3) return 0.0;
	const double Bulge = FMath::Exp(-(R * R + Z * Z * 2.5) / (0.11 * 0.11));
	// Two arms that wind as they go out, over a thin disc.
	const double Turn = double(uint32(Galaxy) % 628u) / 100.0;
	const double Angle = FMath::Atan2(Place.Y, Place.X) + Turn;
	const double Arm = 0.5 + 0.5 * FMath::Cos(2.0 * (Angle - 3.4 * FMath::Loge(FMath::Max(R, 0.02))));
	const double Disc = (0.25 + 0.75 * Arm * Arm) * FMath::Exp(-R * 1.6) * FMath::Exp(-Z / 0.022) * FMath::SmoothStep(0.0, 0.15, 1.0 - R);
	return FMath::Clamp(Bulge + 0.9 * Disc, 0.0, 1.0);
}

FIntVector PlanetGalaxy::HomeCell(int32 Galaxy)
{
	const double Angle = double(Mix(uint32(Galaxy) ^ 0x5bd1e995u) % 6283u) / 1000.0;
	return FIntVector(FMath::RoundToInt32(FMath::Cos(Angle) * Reach * 0.52), FMath::RoundToInt32(FMath::Sin(Angle) * Reach * 0.52), 2);
}

bool PlanetGalaxy::StarAt(int32 Galaxy, const FIntVector& Cell, FStar& Out)
{
	uint32 H = CellHash(Galaxy, Cell);
	auto Next = [&H]() { H = Mix(H + 0x9e3779b9u); return double(H) / 4294967296.0; };
	const double Luck = Next();
	const bool bHome = Cell == HomeCell(Galaxy);
	if (!bHome && Luck >= Density(Galaxy, FVector(Cell) + FVector(0.5))) return false;
	Out.Cell = Cell;
	Out.Offset = FVector(0.1 + 0.8 * Next(), 0.1 + 0.8 * Next(), 0.1 + 0.8 * Next());
	Out.Seed = int32(H & 0x7fffffffu) | 1;
	Out.Mass = bHome ? 1.0 : PlanetSystem::StarMass(Out.Seed);
	Out.Colour = PlanetSystem::StarColour(Out.Mass);
	return true;
}

TArray<PlanetGalaxy::FStar> PlanetGalaxy::Sky(int32 Galaxy, const FIntVector& From, int32 Range, int32 Most)
{
	FStar Here;
	const bool bStar = StarAt(Galaxy, From, Here);
	const FVector Eye = bStar ? Here.Place() : FVector(From) + FVector(0.5);
	struct FSeen { double Bright; FStar Star; };
	TArray<FSeen> Seen;
	for (int32 x = -Range; x <= Range; ++x)
	{
		for (int32 y = -Range; y <= Range; ++y)
		{
			for (int32 z = -Range; z <= Range; ++z)
			{
				if (x * x + y * y + z * z > Range * Range || (x == 0 && y == 0 && z == 0)) continue;
				FStar Star;
				if (StarAt(Galaxy, From + FIntVector(x, y, z), Star)) Seen.Add({ Star.Light() / FVector::DistSquared(Star.Place(), Eye), Star });
			}
		}
	}
	Seen.Sort([](const FSeen& A, const FSeen& B) { return A.Bright != B.Bright ? A.Bright > B.Bright : A.Star.Seed < B.Star.Seed; });
	TArray<FStar> Out;
	for (int32 i = 0; i < FMath::Min(Most, Seen.Num()); ++i) Out.Add(Seen[i].Star);
	return Out;
}

TArray<FVector> PlanetGalaxy::Haze(int32 Galaxy, const FIntVector& From, int32 Count)
{
	// Along rays in every direction, the stars met on the way: many towards the disc, few out of it.
	TArray<FVector> Out;
	FRandomStream Rng(Galaxy ^ 0x6a09e667);
	const FVector Eye = FVector(From);
	for (int32 Try = 0; Try < Count * 400 && Out.Num() < Count; ++Try)
	{
		FVector Dir = Rng.VRand();
		const double Far = 15.0 + 900.0 * Rng.FRand();
		if (Rng.FRand() < Density(Galaxy, Eye + Dir * Far)) Out.Add(Dir);
	}
	return Out;
}

double PlanetGalaxy::Glow(int32 Galaxy, const FIntVector& From, const FVector& Dir)
{
	constexpr int32 Steps = 40;
	double Sum = 0.0;
	for (int32 i = 0; i < Steps; ++i) Sum += Density(Galaxy, FVector(From) + Dir * (10.0 + (i + 0.5) * 1000.0 / Steps));
	const FVector Where(double(uint32(Galaxy) % 977u), 13.5, 71.25);
	const double Cloud = FMath::PerlinNoise3D(Dir * 5.0 + Where) + 0.5 * FMath::PerlinNoise3D(Dir * 12.0 + Where) + 0.3 * FMath::PerlinNoise3D(Dir * 27.0 - Where);
	// The dust lies in the very plane of the disc: it hides the light behind it in long torn lanes.
	const double Torn = FMath::PerlinNoise3D(Dir * 9.0 - Where) * 0.05;
	const double Lane = FMath::SmoothStep(-0.25, 0.35, Cloud) * FMath::Exp(-FMath::Square((Dir.Z + Torn) / 0.07));
	return FMath::Clamp(Sum / Steps * 2.5 * (1.0 + 0.5 * Cloud) * (1.0 - 0.75 * Lane), 0.0, 1.0);
}

double PlanetGalaxy::Distance(const FStar& A, const FStar& B)
{
	return (FVector(A.Cell - B.Cell) + (A.Offset - B.Offset)).Size() * CellSize;
}

const TCHAR* PlanetGalaxy::Sort(double Mass)
{
	return Mass < 0.45 ? TEXT("naine rouge") : Mass < 0.8 ? TEXT("naine orange") : Mass < 1.1 ? TEXT("naine jaune") : Mass < 2.1 ? TEXT("étoile blanche") : TEXT("étoile bleutée");
}
