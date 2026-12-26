// The planet is 100 km or more (R93, lot L0): adjustable from 100 to 1000 km at least, its relief proportional, its detail
// levels and its landing site valid at each size.
#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetLargeSizesTest, "UnrealMCPTest.Planet.LargeSizes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetLargeSizesTest::RunTest(const FString&)
{
	double Last = 0.0;
	for (const double Km : { 100.0, 300.0, 1000.0 })
	{
		const double Radius = Km * 100000.0;
		double Mountains = 0.0, Depth = 0.0;
		PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
		// Proportional until the height of Everest, the abysses at 0.3 times the summits.
		const double Expected = FMath::Min(Radius * 0.015, 885000.0);
		TestTrue(FString::Printf(TEXT("%.0f km: summit proportional (%.0f m)"), Km, Mountains / 100.0), FMath::IsNearlyEqual(Mountains, Expected, 1.0));
		TestTrue(FString::Printf(TEXT("%.0f km: abysses 0.3 of the summit, at most 11 km"), Km), FMath::IsNearlyEqual(Depth, FMath::Min(Mountains * 0.3, 1100000.0), 1.0));
		TestTrue(TEXT("a bigger planet has higher summits or as high"), Mountains >= Last);
		Last = Mountains;

		// Detail: vertices at most 2.4 m apart down to the finest level, which the tiles can carry.
		const int32 Level = PlanetDetail::FinestLevel(Radius);
		const double Spacing = Radius * (PI / 2.0) / (32.0 * double(1 << Level));
		TestTrue(FString::Printf(TEXT("%.0f km: finest level %d, spacing %.2f m"), Km, Level, Spacing / 100.0), Level <= 20 && Spacing <= 240.0);

		// The heights stay inside the relief, whatever the seed.
		for (const int32 Seed : { 1337, 7, 42 })
		{
			FPlanetShape Shape;
			Shape.bHydrology = false;
			Shape.Init(Seed, Radius, Mountains, Depth);
			FRandomStream Rng(Seed);
			double High = -1e30, Low = 1e30;
			for (int32 i = 0; i < 4000; ++i)
			{
				const double H = Shape.Height(Rng.GetUnitVector());
				High = FMath::Max(High, H);
				Low = FMath::Min(Low, H);
			}
			TestTrue(FString::Printf(TEXT("%.0f km seed %d: heights %.0f to %.0f m within the relief"), Km, Seed, Low / 100.0, High / 100.0),
				High <= Mountains * 1.15 && Low >= -Depth * 1.15 && High > Mountains * 0.2 && Low < -Depth * 0.2);

			// The landing site: emerged, temperate (grass or forest), flat, not on a pole fallback.
			const FVector Spawn = Shape.FindSpawnDirection();
			const double H = Shape.Height(Spawn);
			TestTrue(FString::Printf(TEXT("%.0f km seed %d: landing site is dry land (%.1f m)"), Km, Seed, H / 100.0), H > 0.0);
			const double Slope = FVector::DotProduct(Shape.Normal(Spawn, 300.0), Spawn);
			const FLinearColor W = Shape.Weights(Spawn, H, Slope);
			const EPlanetBiome B = Shape.Biome(Spawn, H, W, Slope);
			TestTrue(FString::Printf(TEXT("%.0f km seed %d: at least 2 km from the sea (%.1f km)"), Km, Seed, Shape.Continent(Spawn) * Radius / 2.2 / 100000.0),
				Shape.Continent(Spawn) * Radius / 2.2 >= 200000.0);
			TestTrue(FString::Printf(TEXT("%.0f km seed %d: temperate biome"), Km, Seed), B == EPlanetBiome::Grassland || B == EPlanetBiome::Forest);
			// T045: mild, well above the 0 C where the snow starts to settle.
			const double Mild = Shape.Climate(Spawn, H).TemperatureC;
			TestTrue(FString::Printf(TEXT("%.0f km seed %d: mild climate (%.1f C)"), Km, Seed, Mild), Mild > 5.0 && Mild < 30.0);
		}
	}
	return true;
}

#endif
