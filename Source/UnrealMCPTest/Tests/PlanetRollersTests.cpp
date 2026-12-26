#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"
#include "PlanetRollers.h"
#include "PlanetWetness.h"
#include "ProceduralPlanet.h"

#if WITH_DEV_AUTOMATION_TESTS

// Two squares of sea agree on the rollers along their common edge: the foam was cut off straight there (T248).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRollersEdgeTest, "UnrealMCPTest.Waves.RollersAcrossSquares",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetRollersEdgeTest::RunTest(const FString&)
{
	double Mountains = 0, Depth = 0;
	PlanetDetail::ReliefFromRadius(10000000.0, Mountains, Depth);
	FPlanetShape Shape;
	Shape.Init(1337, 10000000.0, Mountains, Depth);
	const int32 Level = PlanetDetail::FinestLevel(Shape.Radius);
	const int32 Side = 33;
	int32 Pairs = 0;
	double Worst = 0.0, Foam = 0.0, Tallest = 0.0, Seconds = 0.0;
	FRandomStream Rng(11);
	for (int32 Try = 0; Try < 60000 && Pairs < 12; ++Try)
	{
		const FPlanetKey Left{ uint8(Rng.RandRange(0, 5)), uint8(Level), Rng.RandRange(0, (1 << Level) - 2), Rng.RandRange(0, (1 << Level) - 1) };
		const FPlanetKey Right{ Left.Face, Left.Level, Left.X + 1, Left.Y };
		// An edge that runs through the rollers of an open coast.
		const double At = Shape.Height(PlanetKeyDirection(Left, 1.0, 0.5));
		if (At > -100.0 || At < -400.0 || Shape.Continent(PlanetKeyDirection(Left, 1.0, 0.5)) > 0.0) continue;
		++Pairs;
		const double Start = FPlatformTime::Seconds();
		PlanetRollers::FField Timed(Shape, Left);
		Seconds += FPlatformTime::Seconds() - Start;
		const TSharedPtr<FPlanetChunkData> A = BuildPlanetChunk(Shape, Left), B = BuildPlanetChunk(Shape, Right);
		if (!TestTrue(TEXT("both carry the sea state"), A->Water.Surf.Num() == Side * Side && B->Water.Surf.Num() == Side * Side)) return false;
		TestEqual(TEXT("the flaps too"), A->WaterSkirt.Surf.Num(), A->WaterSkirt.Vertices.Num());
		TestEqual(TEXT("one period for the world"), A->SurfPeriod, B->SurfPeriod);
		for (int32 j = 0; j < Side; ++j)
		{
			const FVector2D L = A->Water.Surf[j * Side + Side - 1], R = B->Water.Surf[j * Side];
			Worst = FMath::Max3(Worst, FMath::Abs(L.X - R.X) / 100.0, FMath::Abs(L.Y - R.Y));
			Foam = FMath::Max(Foam, FMath::Abs(A->Water.Crest[j * Side + Side - 1].X - B->Water.Crest[j * Side].X));
			Tallest = FMath::Max(Tallest, L.X);
		}
	}
	AddInfo(FString::Printf(TEXT("%d edges, worst difference %.5f, rollers up to %.0f cm, %.2f ms per square"), Pairs, Worst, Tallest, Seconds * 1000.0 / FMath::Max(1, Pairs)));
	TestTrue(TEXT("enough coasts were found"), Pairs >= 6);
	// The open sea, without rollers, tells its bed as well, or the foam goes out in every trough (T312).
	for (int32 Try = 0; Try < 2000; ++Try)
	{
		const FPlanetKey Key{ uint8(Rng.RandRange(0, 5)), uint8(Level), Rng.RandRange(0, (1 << Level) - 1), Rng.RandRange(0, (1 << Level) - 1) };
		if (Shape.Height(PlanetKeyDirection(Key, 0.5, 0.5)) > -5000.0) continue;
		const TSharedPtr<FPlanetChunkData> Open = BuildPlanetChunk(Shape, Key);
		TestEqual(TEXT("open sea: a bed for every point"), Open->Water.Crest.Num(), Open->Water.Vertices.Num());
		TestTrue(TEXT("open sea: far down"), Open->Water.Crest.Num() > 0 && Open->Water.Crest[0].Y < -1000.0);
		break;
	}
	TestTrue(TEXT("no step at the edge"), Worst < 1.0e-3);
	// The slope of the bed is read along a grid that bends a little at the edge.
	TestTrue(FString::Printf(TEXT("the foam goes on across it (%.4f)"), Foam), Foam < 0.05);
	TestTrue(TEXT("an even bed keeps its foam"), PlanetRollers::Apart(100.0, 0.05, 0.05, 0.0) > 0.99);
	TestTrue(TEXT("a bank steeper than the crests follow carries none"), PlanetRollers::Apart(50.0, 0.05, 0.15, 0.0) < 0.01);
	TestTrue(TEXT("nor does a bed whose slope turns quickly"), PlanetRollers::Apart(200.0, 0.03, 0.03, 1.0e-5) < 0.01);
	TestTrue(TEXT("an open coast has rollers of half a metre"), Tallest > 50.0);
	return true;
}

// Low ground is a soaked bank beside a sea, and plain dry ground on a world that has none (T249).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDryBankTest, "UnrealMCPTest.Wetness.NoBankWithoutSea",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetDryBankTest::RunTest(const FString&)
{
	const FPlanetClimate Hot{ 30.0, 0.1 };
	FPlanetShape Shape;
	TestTrue(TEXT("the bank of a sea is soaked"), PlanetWetness::Level(Shape.GroundWater(Hot, EPlanetBiome::Desert, 10.0), false) == PlanetWetness::ELevel::Soaked);
	for (const PlanetSystem::EKind Kind : { PlanetSystem::EKind::Desert, PlanetSystem::EKind::Volcanic, PlanetSystem::EKind::Moon })
	{
		Shape.Nature = Kind;
		TestTrue(TEXT("the lowest ground of a dry world is parched"), PlanetWetness::Level(Shape.GroundWater(Hot, EPlanetBiome::Desert, 10.0), false) == PlanetWetness::ELevel::Parched);
	}
	return true;
}

// A machine is left on ground or water that suits it, or nowhere: never on the landing site (T250).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetParkingTest, "UnrealMCPTest.Planet.ParkingClearOfLanding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetParkingTest::RunTest(const FString&)
{
	double Mountains = 0, Depth = 0;
	PlanetDetail::ReliefFromRadius(10000000.0, Mountains, Depth);
	for (const int32 Seed : { 1337, 7, 4242 })
	{
		FPlanetShape Shape;
		Shape.Init(Seed, 10000000.0, Mountains, Depth);
		const FVector Home = Shape.FindSpawnDirection();
		const TArray<FVector> Taken = { Home };
		const double Start = FPlatformTime::Seconds();
		for (const double Deep : { 250.0, 2500.0 })
		{
			const FVector Site = Shape.FindSiteNear(Home, 600.0, true, Taken, Deep);
			const double Far = FVector::Dist(Site, Home) * Shape.Radius / 100.0;
			const double Water = FMath::Max(0.0, Shape.WaterLevel(Site)) - Shape.Height(Site);
			AddInfo(FString::Printf(TEXT("seed %d: %.1f m of water, asked %.1f, %.0f m away"), Seed, Water / 100.0, Deep / 100.0, Far));
			TestTrue(TEXT("a boat floats clear of the landing site, or is not there"), Site.IsZero() || (Water > Deep && Far > 11.0));
		}
		const FVector Car = Shape.FindSiteNear(Home, 500.0, false, Taken);
		TestTrue(TEXT("a car stands on dry ground"), Car.IsZero() || (Shape.Height(Car) > Shape.WaterLevel(Car) && FVector::Dist(Car, Home) * Shape.Radius > 1100.0));
		AddInfo(FString::Printf(TEXT("found in %.0f ms"), (FPlatformTime::Seconds() - Start) * 1000.0));
	}
	FPlanetShape Dry;
	Dry.Nature = PlanetSystem::EKind::Desert;
	TestTrue(TEXT("no boat on a world without a sea"), Dry.FindSiteNear(FVector::UpVector, 600.0, true, {}).IsZero());
	return true;
}

#endif
