#include "PlanetShape.h"

namespace
{
	double Noise(const FVector& P) { return FMath::PerlinNoise3D(P); }

	double Fbm(FVector P, int32 Octaves)
	{
		double Sum = 0.0, Amp = 0.5;
		for (int32 i = 0; i < Octaves; ++i)
		{
			Sum += Amp * Noise(P);
			P = P * 2.03 + FVector(17.1, 9.2, 31.7);
			Amp *= 0.5;
		}
		return Sum;
	}

	/** Sharp crests: 0..1. */
	double Ridged(FVector P, int32 Octaves)
	{
		double Sum = 0.0, Amp = 0.55, Prev = 1.0;
		for (int32 i = 0; i < Octaves; ++i)
		{
			double N = 1.0 - FMath::Abs(Noise(P));
			N = N * N * N;
			Sum += N * Amp * Prev;
			Prev = FMath::Clamp(N * 1.6, 0.0, 1.0);
			P = P * 2.11 + FVector(5.3, 11.9, 2.7);
			Amp *= 0.5;
		}
		return FMath::Clamp(Sum, 0.0, 1.0);
	}

	double Smooth(double A, double B, double X) { return FMath::SmoothStep(A, B, X); }

	/** Room left under the relief limits for hills and small detail, cm. */
	constexpr double DetailReserve = 450.0;
	constexpr double HillReserve = 4200.0;

	constexpr double RiverDepth = 250.0;
}

void FPlanetShape::Init(int32 InSeed, double InRadius, double InMountainHeight, double InOceanDepth)
{
	Seed = InSeed;
	Radius = InRadius;
	MountainHeight = InMountainHeight;
	OceanDepth = InOceanDepth;
	FRandomStream Rng(InSeed);
	for (FVector& O : Offset)
	{
		O = FVector(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	}
}

double FPlanetShape::Height(const FVector& Dir) const
{
	// Domain warp so coastlines are ragged rather than blobby.
	const FVector Warp(
		Fbm(Dir * 2.6 + Offset[0], 3),
		Fbm(Dir * 2.6 + Offset[1], 3),
		Fbm(Dir * 2.6 + Offset[2], 3));
	const FVector P = Dir + Warp * 0.35;

	const double Continent = Fbm(P * 1.9 + Offset[3], 6) + 0.03;
	const double Land = Smooth(0.0, 0.16, Continent);

	double H;
	if (Continent < 0.0)
	{
		H = -(OceanDepth - DetailReserve) * Smooth(0.0, 0.22, -Continent);
	}
	else
	{
		const double Plains = 1200.0 * Smooth(0.0, 0.05, Continent);
		const double Hills = FMath::Max(0.0, Fbm(P * 13.0 + Offset[4], 4) + 0.12) * 4500.0 * Land;
		const double Belt = Smooth(-0.02, 0.28, Noise(P * 2.7 + Offset[5])) * Smooth(0.02, 0.18, Continent);
		const double Mountains = Belt > 0.0 ? Ridged(P * 7.5 + Offset[6], 5) * Belt * (MountainHeight - HillReserve - DetailReserve) : 0.0;
		H = Plains + Hills + Mountains;

		const double Cliffs = Smooth(0.10, 0.30, Noise(P * 9.0 + Offset[1])) * Smooth(0.03, 0.10, Continent);
		if (Cliffs > 0.0 && H > 600.0)
		{
			constexpr double Step = 1100.0;
			const double Level = H / Step;
			const double Terrace = (FMath::FloorToDouble(Level) + Smooth(0.42, 0.58, FMath::Frac(Level))) * Step;
			H = FMath::Lerp(H, Terrace, Cliffs);
		}

		if (bRivers)
		{
			// Highlands stay dry: a channel there would be a deep gorge holding sea water.
			const double Lowland = 1.0 - Smooth(1400.0, 3200.0, H);
			if (Lowland > 0.0) H = FMath::Lerp(H, -RiverDepth, River(Dir) * Lowland);
		}
	}

	// Small relief, faded out near the shore to keep beaches walkable.
	const double Shore = 0.3 + 0.7 * Smooth(0.0, 600.0, FMath::Abs(H));
	H += (Fbm(Dir * 90.0 + Offset[7], 3) * 420.0 + Noise(Dir * 420.0 + Offset[0]) * 22.0) * Shore;
	return FMath::Clamp(H, -OceanDepth, MountainHeight);
}

double FPlanetShape::River(const FVector& Dir) const
{
	// The channels follow the zero line of a noise field, bent by a second one so they meander.
	const FVector Bend(Noise(Dir * 14.0 + Offset[2]), Noise(Dir * 14.0 + Offset[3]), Noise(Dir * 14.0 + Offset[4]));
	const double Distance = FMath::Abs(Noise(Dir * 7.0 + Bend * 0.25 + Offset[6]));
	return 1.0 - Smooth(0.022, 0.085, Distance);
}

double FPlanetShape::GrassGrowth(const FVector& Dir) const
{
	// Broad patches with ragged edges.
	const double Patch = Noise(Dir * 80.0 + Offset[5]) + 0.35 * Noise(Dir * 260.0 + Offset[7]);
	return Smooth(-0.12, 0.22, Patch);
}

FVector FPlanetShape::Normal(const FVector& Dir, double StepCm) const
{
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	const double E = StepCm / Radius;
	const FVector A0 = Surface((Dir - T * E).GetSafeNormal());
	const FVector A1 = Surface((Dir + T * E).GetSafeNormal());
	const FVector B0 = Surface((Dir - B * E).GetSafeNormal());
	const FVector B1 = Surface((Dir + B * E).GetSafeNormal());
	const FVector N = FVector::CrossProduct(A1 - A0, B1 - B0).GetSafeNormal();
	return FVector::DotProduct(N, Dir) < 0.0 ? -N : N;
}

FLinearColor FPlanetShape::Weights(const FVector& Dir, double HeightCm, double SlopeCos) const
{
	const double Alt = HeightCm / FMath::Max(1.0, MountainHeight);
	const double Jitter = Fbm(Dir * 38.0 + Offset[2], 3);
	const double Latitude = FMath::Abs(Dir.Z);
	const double Temperature = 1.05 - Latitude * 0.95 - FMath::Max(0.0, Alt) * 0.75 + Jitter * 0.18
		+ Noise(Dir * 3.3 + Offset[1]) * 0.18;
	const double Moisture = 0.5 + Fbm(Dir * 3.1 + Offset[4], 4) * 1.5 + Jitter * 0.25;

	const double Snow = 1.0 - Smooth(0.10, 0.20, Temperature);
	const double Rock = FMath::Max(1.0 - Smooth(0.74, 0.86, SlopeCos + Jitter * 0.06), Smooth(0.55, 0.75, Alt + Jitter * 0.2));
	const double Beach = 1.0 - Smooth(90.0, 260.0, HeightCm + Jitter * 160.0);
	const double Desert = Smooth(0.60, 0.75, Temperature) * (1.0 - Smooth(0.30, 0.45, Moisture));
	const double Lush = Smooth(0.42, 0.66, Moisture);

	return FLinearColor(
		float(FMath::Clamp(Rock, 0.0, 1.0)),
		float(FMath::Clamp(Lush, 0.0, 1.0)),
		float(FMath::Clamp(FMath::Max(Beach, Desert), 0.0, 1.0)),
		float(FMath::Clamp(Snow, 0.0, 1.0)));
}

EPlanetBiome FPlanetShape::Biome(const FLinearColor& W, double HeightCm)
{
	if (HeightCm < 30.0) return EPlanetBiome::Underwater;
	if (W.A > 0.5f) return EPlanetBiome::Snow;
	if (W.R > 0.5f) return EPlanetBiome::Rock;
	if (W.B > 0.5f) return HeightCm < 300.0 ? EPlanetBiome::Beach : EPlanetBiome::Desert;
	return W.G > 0.5f ? EPlanetBiome::Forest : EPlanetBiome::Grassland;
}

FVector FPlanetShape::FindSpawnDirection() const
{
	const double Golden = PI * (3.0 - FMath::Sqrt(5.0));
	const int32 Count = 6000;
	for (int32 i = 0; i < Count; ++i)
	{
		const double Z = 1.0 - 1.6 * i / Count;
		const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
		const FVector Dir(FMath::Cos(Golden * i) * R, FMath::Sin(Golden * i) * R, Z);
		const double H = Height(Dir);
		if (H < 350.0 || H > 1800.0) continue;
		const double Slope = FVector::DotProduct(Normal(Dir, 300.0), Dir);
		if (Slope < 0.97) continue;
		const FLinearColor W = Weights(Dir, H, Slope);
		if (W.A > 0.01f) continue;
		const EPlanetBiome B = Biome(W, H);
		if (B == EPlanetBiome::Grassland || B == EPlanetBiome::Forest)
		{
			return Dir;
		}
	}
	return FVector::UpVector;
}
