#include "Misc/AutomationTest.h"
#include "PlanetHydrology.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWaterLookTest, "UnrealMCPTest.Water.CloudsByPlace",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetWaterLookTest::RunTest(const FString&)
{
	TestTrue(TEXT("the open sea is clear"), FPlanetShape::WaterVisibility({ 0.f, 0.f }) > 8.0);
	TestTrue(TEXT("a marsh hides its bed within a metre"), FPlanetShape::WaterVisibility({ 1.f, 0.3f }) < 1.0);
	TestTrue(TEXT("brown water is thicker than green"),
		FPlanetShape::WaterVisibility({ 0.3f, 1.f }) < FPlanetShape::WaterVisibility({ 0.3f, 0.f }));

	FPlanetShape Shape;
	Shape.Init(1337, 10000000.0, 150000.0, 45000.0);
	const FVector Marsh = Shape.FindBiomeDirection(EPlanetBiome::Marsh);
	TestTrue(TEXT("marsh water is murky"), Shape.WaterLook(Marsh).X > 0.7f);

	// The colour fades from a marsh into the lake next to it: a step would draw a line across the water. A quick change
	// over 5 m is halved down to a centimetre: a slope vanishes, a step stays.
	double Jump = 0.0;
	const FVector Eastward = FVector::CrossProduct(FVector::UpVector, Marsh).GetSafeNormal(), Northward = FVector::CrossProduct(Marsh, Eastward);
	for (int32 Heading = 0; Heading < 8; ++Heading)
	{
		const FVector Way = Eastward * FMath::Cos(Heading * UE_PI / 4.0) + Northward * FMath::Sin(Heading * UE_PI / 4.0);
		auto At = [&](double Along) { return (Marsh + Way * (Along / Shape.Radius)).GetSafeNormal(FPlanetHydrology::Tiny); };
		// A course above the sea has its own surface, and its own colour.
		auto Low = [&](double Along) { FPlanetHydrology::FWaterAt Course; return !(Shape.Hydrology && Shape.Hydrology->Water(At(Along), Course)); };
		auto Change = [&](double From, double To) { return double((Shape.WaterLook(At(To)) - Shape.WaterLook(At(From))).GetAbsMax()); };
		for (double Along = 0.0; Along < 1000000.0; Along += 500.0)
		{
			double From = Along, To = Along + 500.0;
			if (!Low(From) || !Low(To) || Change(From, To) < 0.1) continue;
			while (To - From > 1.0)
			{
				const double Half = (From + To) * 0.5;
				if (Change(From, Half) > Change(Half, To)) To = Half; else From = Half;
			}
			if (Low(From) && Low(To)) Jump = FMath::Max(Jump, Change(From, To));
		}
	}
	TestTrue(FString::Printf(TEXT("the water changes by %.3f at most within a centimetre"), Jump), Jump < 0.02);

	int32 Sea = 0, ClearSea = 0, River = 0, MuddyRiver = 0;
	FRandomStream Rng(3);
	for (int32 i = 0; i < 40000 && Sea < 100; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const double Height = Shape.Height(Dir);
		if (Height >= -20.0 || Shape.MarshMask(Dir) > 0.0) continue;
		if (Height < -3000.0)
		{
			++Sea;
			ClearSea += FPlanetShape::WaterVisibility(Shape.WaterLook(Dir)) > 8.0 ? 1 : 0;
		}
	}
	for (const FPlanetCourse& Course : Shape.Hydrology->Courses)
	{
		for (int32 i = 0; i < Course.Nodes.Num(); i += 50)
		{
			if (Course.Nodes[i].Level < 150.0) continue;
			++River;
			const double Seen = FPlanetShape::WaterVisibility(Shape.WaterLook(Course.Nodes[i].Dir));
			MuddyRiver += Seen > 1.5 && Seen < 5.0 ? 1 : 0;
		}
	}
	// What is painted of a marsh fades in: all or nothing at each vertex drew plates cut along the triangles (T246).
	{
		const FVector Heart = Shape.FindBiomeDirection(EPlanetBiome::Marsh);
		const FVector East = FVector::CrossProduct(FVector::UpVector, Heart).GetSafeNormal(), North = FVector::CrossProduct(Heart, East);
		const FLinearColor Meadow(0.f, 0.5f, 0.f, 0.f);
		double Step = 0.0, Least = 1.0, Most = 0.0;
		for (int32 Way = 0; Way < 8; ++Way)
		{
			const FVector Along = East * FMath::Cos(Way * PI / 4.0) + North * FMath::Sin(Way * PI / 4.0);
			double Was = -1.0;
			for (int32 k = 0; k < 400; ++k)
			{
				const double Share = Shape.MarshShare((Heart + Along * (k * 1000.0 / Shape.Radius)).GetSafeNormal(FPlanetHydrology::Tiny), 100.0, Meadow);
				if (Was >= 0.0) Step = FMath::Max(Step, FMath::Abs(Share - Was));
				Was = Share;
				Least = FMath::Min(Least, Share);
				Most = FMath::Max(Most, Share);
			}
		}
		TestTrue(FString::Printf(TEXT("a marsh fades from %.2f to %.2f, by %.3f at most over 10 m, four quads (all or nothing: 1)"), Most, Least, Step), Most > 0.8 && Least < 0.05 && Step < 0.5);
		TestTrue(TEXT("no marsh on the rock, in the snow nor up a hill"), Shape.MarshShare(Heart, 100.0, FLinearColor(1.f, 0.f, 0.f, 0.f)) == 0.0
			&& Shape.MarshShare(Heart, 100.0, FLinearColor(0.f, 0.f, 0.f, 1.f)) == 0.0 && Shape.MarshShare(Heart, 800.0, Meadow) == 0.0);
	}
	// Seen from the air, a marsh out at sea is a green stain (T241).
	int32 Open = 0, Boggy = 0, Stained = 0;
	for (int32 i = 0; i < 40000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		if (Shape.Continent(Dir) > -0.005) continue;
		++Open;
		Boggy += Shape.MarshMask(Dir) > 0.1;
		Stained += Shape.WaterLook(Dir).X > 0.001f;
	}
	TestTrue(FString::Printf(TEXT("%d of %d places at sea are stained, %d lie under the mask of the marshes"), Stained, Open, Boggy), Open > 5000 && Boggy > 20 && Stained == 0);
	TestTrue(TEXT("deep sea found and clear"), Sea > 0 && ClearSea > Sea * 0.9);
	TestTrue(TEXT("rivers found and clouded"), River > 0 && MuddyRiver > River * 0.9);

	for (const int32 Seed : { 1, 42, 1337 })
	{
		FPlanetShape World;
		World.Init(Seed, 10000000.0, 150000.0, 45000.0);
		for (const TCHAR* Kind : { TEXT("sea"), TEXT("river"), TEXT("lake"), TEXT("marsh") })
		{
			const FVector Spot = World.FindWaterDirection(Kind);
			TestTrue(FString::Printf(TEXT("seed %d has a %s"), Seed, Kind), !Spot.IsNearlyZero() && World.Height(Spot) < World.WaterLevel(Spot));
		}
		int32 Land = 0, Lakes = 0;
		for (int32 i = 0; i < 40000; ++i)
		{
			const FVector Dir = Rng.GetUnitVector();
			if (World.Continent(Dir) < 0.1) continue;
			++Land;
			Lakes += World.Height(Dir) < 0.0 && World.LakeMask(Dir) > 0.9 ? 1 : 0;
		}
		const float Share = float(Lakes) / FMath::Max(1, Land);
		TestTrue(FString::Printf(TEXT("seed %d: lakes cover %.2f %% of the inland, expected 0.3 to 10"), Seed, Share * 100.f),
			Share > 0.003f && Share < 0.1f);
	}
	TestFalse(TEXT("no pine on the rocks of a desert"), FPlanetShape::TreesHoldOnRock({ 30.0, 0.1 }) || FPlanetShape::TreesHoldOnRock({ 15.0, 0.1 }));
	TestTrue(TEXT("pines on the crags of a cool country"), FPlanetShape::TreesHoldOnRock({ 8.0, 0.6 }));
	// Far from the sea the ground just above the water is not a beach.
	{
		int32 Low = 0, Sandy = 0;
		for (int32 i = 0; i < 60000 && Low < 300; ++i)
		{
			const FVector Dir = Rng.GetUnitVector();
			if (Shape.Continent(Dir) * Shape.Radius / 2.2 < 60000.0) continue;
			const double H = Shape.Height(Dir);
			if (H < 80.0 || H > 200.0 || Shape.WaterLevel(Dir) > 0.0 || Shape.Climate(Dir, H).TemperatureC > 14.0) continue;
			++Low;
			Sandy += Shape.Weights(Dir, H, 1.0).B > 0.5f;
		}
		TestTrue(FString::Printf(TEXT("%d of %d inland banks are sand"), Sandy, Low), Low > 50 && Sandy * 10 < Low);
	}
	// From above, ponds all alike look like confetti: the largest tenth is several times wider than the usual one, and
	// they gather in some regions.
	{
		FPlanetShape World;
		World.Init(1337, 10000000.0, 150000.0, 45000.0);
		TArray<double> Widths;
		int32 Regions = 0, Bare = 0;
		constexpr double Step = 2000.0, Walk = 1000000.0;
		for (int32 i = 0; i < 1500; ++i)
		{
			const FVector Dir = Rng.GetUnitVector();
			if (World.Continent(Dir) < 0.2) continue;
			FVector East, North;
			Dir.FindBestAxisVectors(East, North);
			double Run = 0.0;
			bool bAny = false;
			for (double D = 0.0; D < Walk; D += Step)
			{
				if (World.LakeMask((Dir + East * (D / World.Radius)).GetSafeNormal()) > 0.5) { Run += Step; bAny = true; }
				else if (Run > 0.0) { Widths.Add(Run); Run = 0.0; }
			}
			++Regions;
			Bare += !bAny;
		}
		Widths.Sort();
		if (!TestTrue(TEXT("lakes crossed"), Widths.Num() > 50)) return false;
		const double Usual = Widths[Widths.Num() / 2], Large = Widths[Widths.Num() * 9 / 10], Most = Widths.Last();
		const double Empty = 100.0 * Bare / Regions;
		AddInfo(FString::Printf(TEXT("%d lakes crossed: usual %.0f m, large %.0f m, widest %.0f m, %.0f %% of 10 km walks meet none"),
			Widths.Num(), Usual / 100.0, Large / 100.0, Most / 100.0, Empty));
		TestTrue(TEXT("lakes of all sizes"), Large > 3.0 * Usual && Most > 80000.0);
		TestTrue(TEXT("gathered in regions"), Empty > 25.0);
	}
	// One table for the eye and for the distance one sees.
	const PlanetWater::FWater Clear = FPlanetShape::WaterCoefficients({ 0.f, 0.f });
	TestTrue(TEXT("red dies first, then green"), Clear.Absorption.X > Clear.Absorption.Y && Clear.Absorption.Y > Clear.Absorption.Z);
	const PlanetWater::FWater Muddy = FPlanetShape::WaterCoefficients({ 1.f, 1.f });
	TestTrue(TEXT("a muddy river eats blue faster than red"), Muddy.Absorption.Z > Muddy.Absorption.X);
	TestTrue(TEXT("visibility comes from the same table"), FMath::IsNearlyEqual(
		FPlanetShape::WaterVisibility({ 1.f, 1.f }), 0.01 / double(Muddy.Absorption.Y + Muddy.Scattering.Y), 1.e-4));
	return true;
}

#endif
