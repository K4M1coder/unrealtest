#include "PlanetShape.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Each kind of world has its own ground: seas or none, craters, dunes, ice, lava, and a flat place to land.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWorldsTest, "UnrealMCPTest.System.Worlds", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetWorldsTest::RunTest(const FString&)
{
	using namespace PlanetSystem;
	TArray<FVector> Dirs;
	FRandomStream Rng(5);
	for (int32 i = 0; i < 3000; ++i) Dirs.Add(Rng.VRand());
	TArray<FLinearColor> Looks;
	double TemperateLand = 0.0;
	const EKind Kinds[] = { EKind::Temperate, EKind::Ocean, EKind::Rocky, EKind::Desert, EKind::Ice, EKind::Volcanic, EKind::Dense, EKind::Dwarf, EKind::Moon };
	for (const EKind Kind : Kinds)
	{
		PlanetSystem::FBody B;
		B.Kind = Kind;
		B.Seed = 4242;
		B.Radius = (RealRadiusKm(Kind).X + RealRadiusKm(Kind).Y) * 0.5 * SizeShare * KmToCm;
		B.Air = Kind == EKind::Rocky || Kind == EKind::Dwarf || Kind == EKind::Moon ? 0.0 : 1.0;
		B.TemperatureC = Kind == EKind::Ice ? -50.0 : Kind == EKind::Desert ? 35.0 : 15.0;
		const FPlanetShape W = FPlanetShape::Of(B);
		const FString What = KindName(Kind);
		TestEqual(What + TEXT(": radius"), W.Radius, B.Radius);
		TestTrue(What + TEXT(": seed"), W.Seed == 4242 && W.Nature == Kind);

		double Low = UE_BIG_NUMBER, High = -UE_BIG_NUMBER, Land = 0.0;
		int32 Count[int32(EPlanetBiome::Count)] = {};
		FLinearColor Mean(0, 0, 0, 0);
		const double Start = FPlatformTime::Seconds();
		for (const FVector& D : Dirs) { const double H = W.Height(D); Low = FMath::Min(Low, H); High = FMath::Max(High, H); Land += H > 0.0; }
		const double Micros = (FPlatformTime::Seconds() - Start) * 1.0e6 / Dirs.Num();
		TestTrue(FString::Printf(TEXT("%s: a height in %.1f us"), *What, Micros), Micros < 40.0);
		for (const FVector& D : Dirs)
		{
			const double H = W.Height(D), Slope = FVector::DotProduct(W.Normal(D, 300.0), D);
			const EPlanetBiome Biome = W.Biome(D, H, W.Weights(D, H, Slope), Slope);
			++Count[int32(Biome)];
			Mean += W.Tint(Biome, D) / 202.f;
			if (&D - Dirs.GetData() > 200) break;
		}
		Looks.Add(Mean);
		TestTrue(FString::Printf(TEXT("%s: relief of %.0f m"), *What, (High - Low) / 100.0), High - Low > 8000.0);
		if (W.IsDry())
		{
			TestTrue(FString::Printf(TEXT("%s: no sea (lowest %.0f cm)"), *What, Low), Low >= 60.0);
			TestTrue(What + TEXT(": no river"), !W.Hydrology && W.WaterLevel(Dirs[0]) <= 0.0);
			TestTrue(What + TEXT(": nothing grows"), Count[int32(EPlanetBiome::Grassland)] + Count[int32(EPlanetBiome::Forest)] + Count[int32(EPlanetBiome::TropicalForest)] + Count[int32(EPlanetBiome::Marsh)] + Count[int32(EPlanetBiome::Savanna)] == 0);
		}
		if (Kind == EKind::Temperate) TemperateLand = Land / Dirs.Num();
		if (Kind == EKind::Ocean) TestTrue(FString::Printf(TEXT("ocean: %.0f %% of islands"), Land * 100.0 / Dirs.Num()), Land > 0.0 && Land / Dirs.Num() < 0.2 && Land / Dirs.Num() < TemperateLand * 0.6);
		for (int32 Seed = 1; Kind == EKind::Ocean && Seed <= 6; ++Seed)
		{
			// One lands on a shore, dry, the sea within a stone's throw.
			B.Seed = Seed * 7919;
			const FPlanetShape O = FPlanetShape::Of(B);
			const FVector Site = O.FindSpawnDirection();
			double Shore = UE_BIG_NUMBER;
			FVector T, U;
			Site.FindBestAxisVectors(T, U);
			for (int32 k = 0; k < 112; ++k)
			{
				const double Turn = 2.0 * PI * k / 16.0, Far = 5000.0 * (1 + k / 16);
				if (O.Continent((Site + (T * FMath::Cos(Turn) + U * FMath::Sin(Turn)) * (Far / O.Radius)).GetSafeNormal()) < 0.0) Shore = FMath::Min(Shore, Far);
			}
			TestTrue(FString::Printf(TEXT("ocean %d: stands at %.0f cm, sea at %.0f m"), Seed, O.Height(Site), Shore / 100.0), O.Height(Site) > 100.0 && Shore < 40000.0);
		}
		if (Kind == EKind::Ice) TestTrue(TEXT("ice: snow and glaciers"), Count[int32(EPlanetBiome::Snow)] + Count[int32(EPlanetBiome::Glacier)] > 120);
		if (Kind == EKind::Desert) TestTrue(TEXT("desert: sand"), Count[int32(EPlanetBiome::Desert)] > 100);
		if (Kind == EKind::Volcanic) TestTrue(TEXT("volcanic: cones and lava"), W.VolcanoCount >= 4 && Count[int32(EPlanetBiome::Volcanic)] > 60);
		if (Kind == EKind::Moon || Kind == EKind::Rocky || Kind == EKind::Dwarf)
		{
			double Bowl = 0.0, Rim = 0.0;
			int32 Hit = 0;
			for (const FVector& D : Dirs) { const double C = W.Craters(D); Bowl = FMath::Min(Bowl, C); Rim = FMath::Max(Rim, C); Hit += C < -100.0; }
			TestTrue(FString::Printf(TEXT("%s: craters %.0f m deep with rims of %.0f m over %d %%"), *What, -Bowl / 100.0, Rim / 100.0, Hit * 100 / Dirs.Num()), Bowl < -3000.0 && Rim > 500.0 && Hit > Dirs.Num() / 20);
		}
		if (Kind == EKind::Desert) TestTrue(TEXT("no crater under the sand"), W.Craters(Dirs[7]) == 0.0);

		const FVector Spot = W.FindSpawnDirection();
		const double Slope = FVector::DotProduct(W.Normal(Spot, 300.0), Spot);
		if (Kind != EKind::Ocean) TestTrue(FString::Printf(TEXT("%s: a flat dry place to land (slope %.3f, %.0f m)"), *What, Slope, W.Height(Spot) / 100.0), Slope > 0.97 && W.Height(Spot) > 60.0);
		TestTrue(What + TEXT(": its ground does not jump"), FMath::Abs(W.Height(Spot) - W.Height((Spot + FVector(1.0, 0.0, 0.0) * (10.0 / W.Radius)).GetSafeNormal())) < 30.0);
	}
	for (int32 i = 2; i < Looks.Num(); ++i)
	{
		for (int32 j = i + 1; j < Looks.Num(); ++j)
		{
			const FLinearColor D = Looks[i] - Looks[j];
			const bool bKin = Kinds[i] != EKind::Desert && Kinds[i] != EKind::Ice && Kinds[i] != EKind::Volcanic && Kinds[i] != EKind::Dense;
			TestTrue(FString::Printf(TEXT("%s and %s do not look the same"), KindName(Kinds[i]), KindName(Kinds[j])), FMath::Abs(D.R) + FMath::Abs(D.G) + FMath::Abs(D.B) > (bKin ? 0.04f : 0.12f));
		}
	}
	return true;
}

#endif
