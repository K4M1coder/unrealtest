#include "PlanetMotes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMotesTest, "UnrealMCPTest.Motes.DriftAroundTheViewer", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetMotesTest::RunTest(const FString&)
{
	using namespace PlanetMotes;
	TestTrue(TEXT("pollen in the grass"), KindFor(EPlanetBiome::Grassland) == EKind::Pollen);
	TestTrue(TEXT("snow on snow"), KindFor(EPlanetBiome::Snow) == EKind::Snow);
	TestTrue(TEXT("nothing over the sea"), KindFor(EPlanetBiome::Underwater) == EKind::None);

	const FVector Eye(12345.0, -6789.0, 300000.0), Wind(130.0, 0.0, 0.0);
	int32 Fell = 0, Stayed = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector A = Position(EKind::Snow, i, 10.0, Eye, Wind * 10.0);
		const FVector Offset = A - Eye;
		if (!TestTrue(TEXT("inside the box around the eye"), FMath::Abs(Offset.X) <= HalfWidth + 0.1
			&& FMath::Abs(Offset.Y) <= HalfWidth + 0.1 && FMath::Abs(Offset.Z) <= HalfHeight + 0.1)) return false;
		const FVector Later = Position(EKind::Snow, i, 10.1, Eye, Wind * 10.1);
		Fell += Later.Z < A.Z ? 1 : 0;
		// A step of the viewer leaves the motes where they are in the world.
		Stayed += Position(EKind::Snow, i, 10.0, Eye + FVector(50.0, 0.0, 0.0), Wind * 10.0).Equals(A, 0.1) ? 1 : 0;
	}
	TestTrue(TEXT("snow falls"), Fell > Count * 0.9);
	TestTrue(TEXT("motes belong to the world, not to the camera"), Stayed > Count * 0.9);
	// Hours into the game a gust changes the pace of the flakes, not the whole way they came (T272).
	double Quickest = 0.0;
	FVector Carried = Wind * 7200.0;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		const FVector Next = Carried + Wind * ((1.0 + 0.5 * FMath::Sin(Frame * 0.2)) / 60.0);
		for (int32 i = 0; i < 200; ++i)
		{
			const double Step = FVector::Dist(Position(EKind::Snow, i, 7200.0 + Frame / 60.0, Eye, Carried), Position(EKind::Snow, i, 7200.0 + (Frame + 1) / 60.0, Eye, Next));
			if (Step < HalfHeight) Quickest = FMath::Max(Quickest, Step * 60.0);   // more: it came round the box
		}
		Carried = Next;
	}
	TestTrue(FString::Printf(TEXT("flakes two hours into the game: %.0f cm/s at most"), Quickest), Quickest > 100.0 && Quickest < 400.0);
	// The debris of the sea hangs: a hand's breadth in a second at the most, never the pace of rain.
	double Fastest = 0.0;
	for (int32 i = 0; i < 200; ++i)
	{
		const FVector A = Position(EKind::Marine, i, 5.0, Eye, Wind * 0.15), B = Position(EKind::Marine, i, 6.0, Eye, Wind * 0.18);
		TestTrue(TEXT("the debris of the sea stays close to the eye"), FVector::Dist(A, Eye) < 1.75 * HalfWidth * MarineReach);
		if (FVector::Dist(A, B) < HalfHeight * MarineReach) Fastest = FMath::Max(Fastest, FVector::Dist(A, B));
	}
	TestTrue(FString::Printf(TEXT("the debris of the sea drifts slowly (%.0f cm/s)"), Fastest), Fastest > 0.5 && Fastest < 30.0);
	return true;
}

// Flakes fall anywhere, not in curtains: seen from above, from the front and from the side they fill as many squares as chance does.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMotesSpreadTest, "UnrealMCPTest.Planet.MotesFallAnywhere", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetMotesSpreadTest::RunTest(const FString&)
{
	using namespace PlanetMotes;
	constexpr int32 Side = 42;
	const double Chance = Side * Side * (1.0 - FMath::Exp(-double(Count) / (Side * Side)));
	for (int32 Hidden = 0; Hidden < 3; ++Hidden)
	{
		TSet<int32> Squares;
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector P = Position(EKind::Rain, i, 0.0, FVector::ZeroVector, FVector::ZeroVector);
			const FVector Share(P.X / (2.0 * HalfWidth) + 0.5, P.Y / (2.0 * HalfWidth) + 0.5, P.Z / (2.0 * HalfHeight) + 0.5);
			const int32 A = FMath::Clamp(int32(Share[(Hidden + 1) % 3] * Side), 0, Side - 1), B = FMath::Clamp(int32(Share[(Hidden + 2) % 3] * Side), 0, Side - 1);
			Squares.Add(A * Side + B);
		}
		TestTrue(FString::Printf(TEXT("view %d: %d squares hit, %.0f by chance"), Hidden, Squares.Num(), Chance), FMath::Abs(Squares.Num() - Chance) < 0.08 * Chance);
	}
	return true;
}

// Rain stops at the hill, the rock or the roof above: never in a cave (T255).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMotesRoofTest, "UnrealMCPTest.Planet.RainStopsAtTheRoof", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetMotesRoofTest::RunTest(const FString&)
{
	using namespace PlanetMotes;
	// Open ground at 0 on one side, a hill 30 m high on the other, the eye in a cave under it, 5 m from the edge.
	auto Hill = [](const FVector& At) { return At.X < 0.0 ? 0.0 : 3000.0; };
	FVector Eye(500.0, 0.0, 200.0);
	FSkyline Sky;
	TestTrue(TEXT("nothing falls before the first look"), Sky.Over(Eye) > 1.0e9);
	for (int32 Frame = 0; Frame < 40; ++Frame)
	{
		Eye.X -= 20.0;   // walking out
		int32 Looks = 0;
		Sky.Refresh(Eye, [&](const FVector& At) { ++Looks; return Hill(At); });
		if (Frame > 0) TestTrue(TEXT("few looks a frame"), Looks <= FSkyline::PerFrame);
		int32 Through = 0, Outside = 0;
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector Drop = Position(EKind::Rain, i, Frame / 60.0, Eye, FVector(300.0, 0.0, 0.0));
			if (Drop.Z < Sky.Over(Drop)) continue;
			Drop.X < 0.0 ? ++Outside : ++Through;
		}
		TestEqual(TEXT("no drop under the hill"), Through, 0);
		if (Eye.X < -100.0) TestTrue(TEXT("it rains outside"), Outside > Count / 4);
	}
	return true;
}

#endif
