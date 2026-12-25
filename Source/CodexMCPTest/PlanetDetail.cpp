#include "PlanetDetail.h"
#include "PlanetShape.h"

bool PlanetDetail::IsBelowHorizon(const FVector& PatchDir, double PatchHalfAngle, const FVector& ViewerDir,
	double ViewerHeight, double MaxRelief, double Radius)
{
	// Sea level is the occluder: the eye sees to its own horizon, plus what rises above the far one.
	const double Reach = FMath::Acos(Radius / (Radius + FMath::Max(0.0, ViewerHeight)))
		+ FMath::Acos(Radius / (Radius + MaxRelief));
	const double Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(PatchDir, ViewerDir), -1.0, 1.0));
	return Angle - PatchHalfAngle > Reach;
}

double PlanetDetail::TileDistance(const FVector& View, const FVector& TileDir, double Radius, double LowestGround,
	double HighestGround, double TileSize)
{
	const double Altitude = View.Size() - Radius;
	const FVector Centre = TileDir * (Radius + FMath::Clamp(Altitude, LowestGround, HighestGround));
	return FMath::Max(0.0, FVector::Dist(View, Centre) - TileSize * 0.75);
}

FVector PlanetDetail::TextureOffset(const FVector& Centre)
{
	auto Wrap = [](double X) { return X - FMath::FloorToDouble(X / TexturePeriod) * TexturePeriod; };
	return FVector(Wrap(Centre.X), Wrap(Centre.Y), Wrap(Centre.Z));
}

int32 PlanetDetail::FinestLevel(double Radius, double MaxSpacing, int32 RootLevel)
{
	constexpr double QuadsPerSquare = 32.0;
	const double Squares = Radius * (PI / 2.0) / (QuadsPerSquare * MaxSpacing);
	return FMath::Max(RootLevel, FMath::CeilToInt32(FMath::Log2(Squares) - 1e-9));
}

int32 PlanetDetail::ScatterShift(double Radius)
{
	return FMath::Max(0, FMath::RoundToInt32(FMath::Log2(Radius / 300000.0)));
}

bool PlanetDetail::IsDeepInWoods(const FPlanetShape& Shape, const FVector& Dir, double Reach)
{
	FVector X, Y;
	Dir.FindBestAxisVectors(X, Y);
	for (int32 i = 0; i < 9; ++i)
	{
		const double Turn = i * UE_DOUBLE_TWO_PI / 8.0;
		const FVector At = i == 8 ? Dir : (Dir + (X * FMath::Cos(Turn) + Y * FMath::Sin(Turn)) * (Reach / Shape.Radius)).GetSafeNormal();
		const double H = Shape.Height(At);
		if (H < 40.0 || H < Shape.WaterLevel(At) + 40.0) return false;
		const EPlanetBiome Biome = Shape.Biome(At, H, Shape.Weights(At, H, 1.0));
		if (Biome != EPlanetBiome::Forest && Biome != EPlanetBiome::TropicalForest && Biome != EPlanetBiome::MountainForest) return false;
	}
	return true;
}

float PlanetDetail::FarTreeDensity(float Density, double Share)
{
	return Density * float(FMath::Clamp(Share, 0.0, 1.0));
}

bool PlanetDetail::LeftToFarTrees(float Thin, double Share)
{
	return Thin < Share;
}

bool PlanetDetail::Mows(double SpeedCms)
{
	return SpeedCms > 150.0;
}

bool PlanetDetail::Fells(double SpeedCms)
{
	return SpeedCms > 900.0;  // about 32 km/h
}

FVector PlanetDetail::Crushed(const FVector& Scale)
{
	return FVector(Scale.X * 1.15, Scale.Y * 1.15, Scale.Z * 0.2);
}

bool PlanetDetail::IsCrushed(const FVector& Scale)
{
	return Scale.Z < 0.5 * FMath::Max(Scale.X, Scale.Y);
}

bool PlanetDetail::Breaks(double SpeedCms, double RockSizeCm)
{
	// Boulders over 4 m across do not break under a car.
	return Fells(SpeedCms) && RockSizeCm < 400.0;
}

int32 PlanetDetail::FragmentCount(double RockSizeCm)
{
	return FMath::Clamp(FMath::RoundToInt32(RockSizeCm / 60.0), 3, 8);
}

double PlanetDetail::FGovernor::WeighedFrameMs(double FrameMs, double GameThreadMs)
{
	// On time to the screen (within 4 %): the render thread and the card measured their wait for it, which says nothing of
	// their cost (2026-12-20: render 17.9 ms, card 16.6 ms, game thread 10.8 ms, governor stuck at its floor). The game
	// thread and a share of the frame stand in for the cost; a rise that makes frames late is taken back by Update.
	if (FrameMs <= BudgetMs * 1.04) return FMath::Max(GameThreadMs, FrameMs * 0.85);
	return FrameMs;
}

void PlanetDetail::FGovernor::Update(double FrameMs, double Dt, int32 Instances, int32 Tiles, double MemoryMB)
{
	// Too many squares or too much memory weigh like slow frames; memory also trims the plants.
	const bool bHeavy = MemoryMB > MemoryBudgetMB;
	const bool bRoomy = Tiles < TileBudget * 0.8 && MemoryMB < MemoryBudgetMB * 0.9;
	// Between the two thresholds nothing accumulates, which prevents oscillation.
	Smooth = Smooth <= 0.0 ? FrameMs : FMath::Lerp(FMath::Min(FrameMs, 100.0), Smooth, FMath::Exp(-Dt / 0.5));
	SinceRise += Dt;
	Over = Smooth > BudgetMs || Tiles > TileBudget || bHeavy ? Over + Dt : 0.0;
	Under = Smooth < BudgetMs * 0.9 && bRoomy ? Under + Dt : 0.0;
	// Plants are counted apart: too many of them are trimmed at once (a quarter of the range a second) whatever the frames.
	if (Instances > InstanceBudget || bHeavy) Crowd = FMath::Max(MinCrowd, Crowd * (1.0 - 0.25 * FMath::Min(Dt, 1.0)));
	else if (Instances < InstanceBudget * 0.8 && MemoryMB < MemoryBudgetMB * 0.9) Crowd = FMath::Min(1.0, Crowd + 0.02 * Dt);
	if (Over >= 1.0)
	{
		// The relief first; once at its floor, the size of the picture (the card was still late in Balanced, 2026-12-20).
		if (Factor > MinFactor) Factor = FMath::Max(MinFactor, Factor - Step);
		// A smaller picture frees neither squares nor memory: it only answers slow frames.
		else if (Smooth > BudgetMs) Resolution = FMath::Max(MinResolution, Resolution - 0.1);
		Patience = SinceRise < 20.0 ? FMath::Min(Patience * 2.0, 160.0) : 5.0;
		Over = 0.0;
	}
	else if (Under >= Patience)
	{
		if (Factor < 1.0 || Resolution < 1.0) SinceRise = 0.0;
		// The picture's size comes back before the relief: it is what a player sees first.
		if (Resolution < 1.0) Resolution = FMath::Min(1.0, Resolution + 0.1);
		else Factor = FMath::Min(1.0, Factor + Step);
		Under = 0.0;
	}
}

void PlanetDetail::ReliefFromRadius(double Radius, double& MountainHeight, double& OceanDepth)
{
	MountainHeight = FMath::Clamp(0.015 * Radius, 20000.0, 885000.0);
	OceanDepth = FMath::Clamp(0.3 * MountainHeight, 6000.0, 1100000.0);
}

TArray<FVector> PlanetDetail::ParentShape(const TArray<FVector>& V, int32 Quads)
{
	const int32 N = Quads + 1;
	TArray<FVector> From = V;
	if (V.Num() < N * N) return From;
	auto At = [&V, N](int32 i, int32 j) { return V[j * N + i]; };
	for (int32 j = 0; j < N; ++j)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const bool bOddI = (i & 1) != 0, bOddJ = (j & 1) != 0;
			FVector& P = From[j * N + i];
			if (bOddI && bOddJ) P = (At(i + 1, j - 1) + At(i - 1, j + 1)) * 0.5;   // the parent quad's diagonal
			else if (bOddI) P = (At(i - 1, j) + At(i + 1, j)) * 0.5;
			else if (bOddJ) P = (At(i, j - 1) + At(i, j + 1)) * 0.5;
		}
	}
	// The skirts: one edge after the other, as BuildGrid lays them.
	for (int32 Edge = 0, First = N * N; Edge < 4 && First + N <= V.Num(); ++Edge, First += N)
	{
		for (int32 k = 0; k < N; ++k)
		{
			const int32 Src = Edge == 0 ? k : Edge == 1 ? Quads * N + k : Edge == 2 ? k * N : k * N + Quads;
			From[First + k] = V[First + k] + (From[Src] - V[Src]);
		}
	}
	return From;
}
