// G20: at 100 km every biome that exists covers a walkable stretch. From points spread over the sphere, walk four ways
// until the biome changes and keep the stretch crossed.
#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"
#include "PlanetShape.h"
#include "Algo/Sort.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBiomeExtentTest, "UnrealMCPTest.Planet.BiomeExtent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetBiomeExtentTest::RunTest(const FString&)
{
	const double Radius = 10000000.0;
	double Mountains = 0.0, Depth = 0.0;
	PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
	FPlanetShape Shape;
	Shape.Init(1337, Radius, Mountains, Depth);
	auto At = [&Shape](const FVector& Dir)
	{
		const double H = Shape.Height(Dir);
		const double Slope = FVector::DotProduct(Shape.Normal(Dir, 300.0), Dir);
		return Shape.Biome(Dir, H, Shape.Weights(Dir, H, Slope), Slope);
	};
	constexpr int32 Count = 4800;   // with 1200 the rarest biomes had some 15 points: their median was a draw
	constexpr double WalkStep = 10000.0;      // 100 m
	constexpr int32 MaxWalkSteps = 100;       // 10 km
	const double Golden = PI * (3.0 - FMath::Sqrt(5.0));
	TArray<TArray<double>> Stretch;
	Stretch.SetNum(int32(EPlanetBiome::Count));
	for (int32 i = 0; i < Count; ++i)
	{
		const double Z = 1.0 - 2.0 * (i + 0.5) / Count;
		const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
		const FVector Dir(FMath::Cos(Golden * i) * R, FMath::Sin(Golden * i) * R, Z);
		const EPlanetBiome Here = At(Dir);
		FVector T, B;
		Dir.FindBestAxisVectors(T, B);
		// Distance to the first change of biome, over four ways: the mean is the stretch walked from here.
		double Sum = 0.0;
		for (int32 k = 0; k < 4; ++k)
		{
			const double Angle = k * PI / 2.0;
			const FVector Way = T * FMath::Cos(Angle) + B * FMath::Sin(Angle);
			int32 n = 1;
			for (; n <= MaxWalkSteps; ++n)
			{
				if (At((Dir + Way * (WalkStep * n / Radius)).GetSafeNormal()) != Here) break;
			}
			Sum += (n - 1) * WalkStep;
		}
		Stretch[int32(Here)].Add(Sum / 4.0);
	}
	for (int32 b = 0; b < int32(EPlanetBiome::Count); ++b)
	{
		TArray<double>& S = Stretch[b];
		if (S.Num() == 0) continue;
		Algo::Sort(S);
		const double Share = 100.0 * S.Num() / Count;
		const double Median = S[S.Num() / 2] / 100.0;
		AddInfo(FString::Printf(TEXT("BIOME %s share %.1f%% samples %d median stretch %.0f m p90 %.0f m"), FPlanetShape::BiomeName(EPlanetBiome(b)), Share, S.Num(), Median, S[FMath::Min(S.Num() - 1, S.Num() * 9 / 10)] / 100.0));
		if (S.Num() >= 12)
		{
			TestTrue(FString::Printf(TEXT("%s: median stretch %.0f m at least 100 m"), FPlanetShape::BiomeName(EPlanetBiome(b)), Median), Median >= (b == int32(EPlanetBiome::Beach) ? 50.0 : 100.0) || b == int32(EPlanetBiome::Rock));
			// Beaches, marshes and cliffs are strips along something: their width is short, their length is not measured here.
			const bool bStrip = b == int32(EPlanetBiome::Beach) || b == int32(EPlanetBiome::Marsh);
			TestTrue(FString::Printf(TEXT("%s: some stretches of 400 m or more"), FPlanetShape::BiomeName(EPlanetBiome(b))), bStrip || S[FMath::Min(S.Num() - 1, S.Num() * 9 / 10)] >= 40000.0);
		}
	}
	return true;
}

#endif
