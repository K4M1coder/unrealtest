// Acceptance tests of docs/specs/planete.md
#include "Misc/AutomationTest.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto PlanetTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FPlanetShape MakeShape(int32 Seed)
	{
		FPlanetShape Shape;
		Shape.Init(Seed, 10000000.0, 150000.0, 45000.0);
		return Shape;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDeterminismTest, "UnrealMCPTest.Planet.Determinism", PlanetTestFlags)
bool FPlanetDeterminismTest::RunTest(const FString&)
{
	const FPlanetShape A = MakeShape(1337), B = MakeShape(1337), Other = MakeShape(7);
	FRandomStream Rng(1);
	int32 Differences = 0;
	for (int32 i = 0; i < 500; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		if (!TestEqual(TEXT("same seed, same height"), A.Height(Dir), B.Height(Dir))) return false;
		Differences += FMath::IsNearlyEqual(A.Height(Dir), Other.Height(Dir), 1.0) ? 0 : 1;
	}
	TestTrue(TEXT("another seed gives another relief"), Differences > 400);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBoundsTest, "UnrealMCPTest.Planet.Bounds", PlanetTestFlags)
bool FPlanetBoundsTest::RunTest(const FString&)
{
	const FPlanetShape Shape = MakeShape(1337);
	FRandomStream Rng(2);
	for (int32 i = 0; i < 5000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const double Height = Shape.Height(Dir);
		if (!TestTrue(TEXT("height within bounds"), Height >= -Shape.OceanDepth && Height <= Shape.MountainHeight)) return false;
		const FLinearColor W = Shape.Weights(Dir, Height, FVector::DotProduct(Shape.Normal(Dir, 200.0), Dir));
		for (const float Value : { W.R, W.G, W.B, W.A })
		{
			if (!TestTrue(TEXT("weight within 0..1"), Value >= 0.f && Value <= 1.f)) return false;
		}
		if (Height < 0.0 && !TestTrue(TEXT("below sea level is underwater"),
			Shape.Biome(Dir, Height, W) == EPlanetBiome::Underwater || Shape.Biome(Dir, Height, W) == EPlanetBiome::Trench)) return false;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSpawnTest, "UnrealMCPTest.Planet.SpawnIsDry", PlanetTestFlags)
bool FPlanetSpawnTest::RunTest(const FString&)
{
	for (const int32 Seed : { 1, 7, 42, 1337, 999999 })
	{
		const FPlanetShape Shape = MakeShape(Seed);
		const FVector Dir = Shape.FindSpawnDirection();
		const double Height = Shape.Height(Dir);
		TestTrue(FString::Printf(TEXT("seed %d spawns above the sea"), Seed), Height > 0.0);
		const FLinearColor W = Shape.Weights(Dir, Height, FVector::DotProduct(Shape.Normal(Dir, 300.0), Dir));
		TestTrue(FString::Printf(TEXT("seed %d spawns away from snow (%.2f)"), Seed, W.A), W.A < 0.05f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSnowTest, "UnrealMCPTest.Planet.SnowStaysAtPolesAndPeaks", PlanetTestFlags)
bool FPlanetSnowTest::RunTest(const FString&)
{
	for (const int32 Seed : { 1, 42, 1337 })
	{
		const FPlanetShape Shape = MakeShape(Seed);
		FRandomStream Rng(3);
		int32 Land = 0, Snowy = 0;
		for (int32 i = 0; i < 4000; ++i)
		{
			const FVector Dir = Rng.GetUnitVector();
			const double Height = Shape.Height(Dir);
			if (Height <= 0.0) continue;
			++Land;
			Snowy += Shape.Weights(Dir, Height, 1.0).A > 0.5f ? 1 : 0;
		}
		const float Share = float(Snowy) / FMath::Max(1, Land);
		TestTrue(FString::Printf(TEXT("seed %d: snow covers %.0f %% of the land, expected 2 to 20"), Seed, Share * 100.f),
			Share > 0.02f && Share < 0.20f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBiomeTest, "UnrealMCPTest.Planet.EveryBiomeExistsWhereItShould", PlanetTestFlags)
bool FPlanetBiomeTest::RunTest(const FString&)
{
	constexpr int32 Count = int32(EPlanetBiome::Count);
	for (const int32 Seed : { 1, 42, 1337 })
	{
		const FPlanetShape Shape = MakeShape(Seed);
		// Four per ShapeUnit squared up to MostVolcanoes; the last ones may find no room 4 cones away from the others.
		TestTrue(FString::Printf(TEXT("seed %d: scores of volcanoes (%d)"), Seed, Shape.VolcanoCount),
			Shape.VolcanoCount > FPlanetShape::MostVolcanoes / 2 && Shape.VolcanoCount <= FPlanetShape::MostVolcanoes);

		int32 Found[Count] = { 0 };
		double Heat[Count] = { 0.0 }, Latitude[Count] = { 0.0 };
		constexpr int32 Samples = 60000;
		FRandomStream Rng(11);
		for (int32 i = 0; i < Samples; ++i)
		{
			const FVector Dir = Rng.GetUnitVector();
			const double H = Shape.Height(Dir);
			const double Slope = FVector::DotProduct(Shape.Normal(Dir, 300.0), Dir);
			const int32 B = int32(Shape.Biome(Dir, H, Shape.Weights(Dir, H, Slope), Slope));
			++Found[B];
			Heat[B] += Shape.Climate(Dir, H).TemperatureC;
			Latitude[B] += FMath::Abs(Dir.Z);
		}
		for (int32 b = 0; b < Count; ++b)
		{
			const double Share = 100.0 * Found[b] / Samples;
			AddInfo(FString::Printf(TEXT("seed %d: %-14s %.2f %%"), Seed, FPlanetShape::BiomeName(EPlanetBiome(b)), Share));
			TestTrue(FString::Printf(TEXT("seed %d: %s exists (%.2f %%)"), Seed, FPlanetShape::BiomeName(EPlanetBiome(b)), Share), Share > 0.1);
			if (Found[b] > 0) { Heat[b] /= Found[b]; Latitude[b] /= Found[b]; }
		}
		auto At = [](EPlanetBiome B) { return int32(B); };
		TestTrue(TEXT("deserts are hot"), Heat[At(EPlanetBiome::Desert)] > Heat[At(EPlanetBiome::Forest)]);
		TestTrue(TEXT("tropical forest hugs the equator"), Latitude[At(EPlanetBiome::TropicalForest)] < Latitude[At(EPlanetBiome::Forest)]);
		TestTrue(TEXT("glaciers are freezing"), Heat[At(EPlanetBiome::Glacier)] < 2.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRiverTest, "UnrealMCPTest.Planet.RiversCutTheLowlands", PlanetTestFlags)
bool FPlanetRiverTest::RunTest(const FString&)
{
	for (const int32 Seed : { 1, 42, 1337 })
	{
		const FPlanetShape Shape = MakeShape(Seed);
		FPlanetShape Dry = Shape;
		Dry.bRivers = false;
		FRandomStream Rng(5);
		int32 Land = 0, Flooded = 0, Raised = 0, Inland = 0;
		for (int32 i = 0; i < 8000; ++i)
		{
			const FVector Dir = Rng.GetUnitVector();
			const double Before = Dry.Height(Dir);
			if (Before <= 100.0) continue;
			++Land;
			const double After = Shape.Height(Dir);
			Flooded += After < 0.0 ? 1 : 0;
			Raised += After > Before + 100.0 ? 1 : 0;
			Inland += After < 0.0 && Shape.Continent(Dir) > 0.06 ? 1 : 0;
		}
		const float Share = float(Flooded) / FMath::Max(1, Land);
		TestTrue(FString::Printf(TEXT("seed %d: tidal channels flood %.2f %% of the land, expected 0.1 to 5"), Seed, Share * 100.f),
			Share > 0.001f && Share < 0.05f);
		TestEqual(FString::Printf(TEXT("seed %d: no channel of sea water inland"), Seed), Inland, 0);
		TestEqual(FString::Printf(TEXT("seed %d: a river never raises the ground"), Seed), Raised, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGrassTest, "UnrealMCPTest.Planet.GrassIsShortInPlaces", PlanetTestFlags)
bool FPlanetGrassTest::RunTest(const FString&)
{
	for (const int32 Seed : { 1, 42, 1337 })
	{
		const FPlanetShape Shape = MakeShape(Seed);
		FRandomStream Rng(6);
		int32 Short = 0, Tall = 0;
		constexpr int32 Count = 4000;
		for (int32 i = 0; i < Count; ++i)
		{
			const double Growth = Shape.GrassGrowth(Rng.GetUnitVector());
			if (!TestTrue(TEXT("growth within 0..1"), Growth >= 0.0 && Growth <= 1.0)) return false;
			Short += Growth < 0.05 ? 1 : 0;
			Tall += Growth > 0.95 ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("seed %d: %d %% short, expected 15 to 45"), Seed, Short * 100 / Count), Short > Count * 0.15 && Short < Count * 0.45);
		TestTrue(FString::Printf(TEXT("seed %d: %d %% tall, expected 20 to 60"), Seed, Tall * 100 / Count), Tall > Count * 0.20 && Tall < Count * 0.60);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCliffTest, "UnrealMCPTest.Planet.HasCliffsToClimb", PlanetTestFlags)
bool FPlanetCliffTest::RunTest(const FString&)
{
	// Some of the land must be too steep to walk (beyond 52 degrees) over a couple of metres.
	const FPlanetShape Shape = MakeShape(1337);
	FRandomStream Rng(4);
	int32 Land = 0, Steep = 0;
	for (int32 i = 0; i < 20000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		if (Shape.Height(Dir) <= 100.0) continue;
		++Land;
		Steep += FVector::DotProduct(Shape.Normal(Dir, 230.0), Dir) < 0.62 ? 1 : 0;
	}
	const float Share = float(Steep) / FMath::Max(1, Land);
	TestTrue(FString::Printf(TEXT("cliffs cover %.2f %% of the land, expected at least 1"), Share * 100.f), Share > 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetEdgesTest, "UnrealMCPTest.Planet.LayerEdges", PlanetTestFlags)
bool FPlanetEdgesTest::RunTest(const FString&)
{
	const FPlanetShape Shape = MakeShape(1337);
	for (const TCHAR* Layer : { TEXT("sand"), TEXT("rock"), TEXT("snow"), TEXT("forest") })
	{
		TestTrue(FString::Printf(TEXT("somewhere %s gives way to grass"), Layer), Shape.FindEdgeDirection(Layer).IsNormalized());
	}
	TestTrue(TEXT("an unknown layer has no edge"), Shape.FindEdgeDirection(TEXT("cheese")).IsZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetStonesTest, "UnrealMCPTest.Planet.StoneFields", PlanetTestFlags)
bool FPlanetStonesTest::RunTest(const FString&)
{
	const FPlanetShape Shape = MakeShape(1337);
	FRandomStream Rng(5);
	int32 Bare = 0, Full = 0;
	for (int32 i = 0; i < 4000; ++i)
	{
		const double Share = Shape.StoneField(Rng.GetUnitVector());
		if (!TestTrue(TEXT("a share"), Share >= 0.05 && Share <= 1.0)) return false;
		Bare += Share < 0.1;
		Full += Share > 0.8;
	}
	TestTrue(FString::Printf(TEXT("open ground (%d) and fields of stones (%d)"), Bare, Full), Bare > 1200 && Full > 200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCoastStepTest, "UnrealMCPTest.Planet.NoStepAtTheCoast", PlanetTestFlags)
bool FPlanetCoastStepTest::RunTest(const FString&)
{
	// Rivers, lakes and marshes belong to the land: where the sea begins they fade, they are not cut along the coastline.
	const FPlanetShape Shape = MakeShape(1337);
	FRandomStream Rng(9);
	double Worst = 0.0;
	int32 Crossed = 0;
	for (int32 i = 0; i < 60000 && Crossed < 1500; ++i)
	{
		FVector Sea = Rng.GetUnitVector(), Land = (Sea + Rng.GetUnitVector() * 0.02).GetSafeNormal();
		if (Shape.Continent(Sea) > Shape.Continent(Land)) Swap(Sea, Land);
		if (Shape.Continent(Sea) >= 0.0 || Shape.Continent(Land) < 0.0) continue;
		while (FVector::Dist(Sea, Land) * Shape.Radius > 0.5)
		{
			const FVector Half = (Sea + Land).GetSafeNormal();
			(Shape.Continent(Half) < 0.0 ? Sea : Land) = Half;
		}
		++Crossed;
		Worst = FMath::Max(Worst, FMath::Abs(Shape.RawHeight(Land) - Shape.RawHeight(Sea)));
	}
	TestTrue(TEXT("coasts found"), Crossed > 300);
	TestTrue(FString::Printf(TEXT("the ground steps by %.0f cm at most over half a centimetre of coast"), Worst), Worst < 5.0);
	return true;
}

#endif
