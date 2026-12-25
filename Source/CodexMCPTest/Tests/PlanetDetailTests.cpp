// Acceptance tests of docs/specs/niveaux-de-detail.md
#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"
#include "PlanetShape.h"
#include "PlanetQuality.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto DetailTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FVector AtDegrees(double Degrees)
	{
		return FVector(FMath::Sin(FMath::DegreesToRadians(Degrees)), 0.0, FMath::Cos(FMath::DegreesToRadians(Degrees)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHorizonTest, "CodexMCPTest.Detail.Horizon", DetailTestFlags)
bool FPlanetHorizonTest::RunTest(const FString&)
{
	// Eyes 2 m up on a 100 km planet with 1.5 km mountains: nothing farther than about 11 degrees shows.
	auto Hidden = [](double Degrees, double Height)
	{
		return PlanetDetail::IsBelowHorizon(AtDegrees(Degrees), 0.02, FVector::UpVector, Height, 150000.0, 10000000.0);
	};
	TestFalse(TEXT("the ground underfoot"), Hidden(0.0, 200.0));
	TestFalse(TEXT("a mountain 8 degrees away"), Hidden(8.0, 200.0));
	TestTrue(TEXT("30 degrees away"), Hidden(30.0, 200.0));
	TestTrue(TEXT("the other side"), Hidden(180.0, 200.0));
	TestFalse(TEXT("30 degrees seen from 20 km up"), Hidden(30.0, 2000000.0));
	TestFalse(TEXT("a wide patch that reaches into view"),
		PlanetDetail::IsBelowHorizon(AtDegrees(40.0), 0.6, FVector::UpVector, 200.0, 150000.0, 10000000.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetTileDistanceTest, "CodexMCPTest.Detail.TileDistance", DetailTestFlags)
bool FPlanetTileDistanceTest::RunTest(const FString&)
{
	constexpr double Radius = 10000000.0, Size = 1000.0;
	const FVector Up = FVector::UpVector;

	// Over the sea nothing changes: the square lies at sea level.
	const FVector Over(0.0, 0.0, Radius + 5000.0);
	TestTrue(TEXT("flat sea is the old distance"),
		FMath::IsNearlyEqual(PlanetDetail::TileDistance(Over, Up, Radius, 0.0, 0.0, Size), 5000.0 - Size * 0.75, 0.01));

	// On a summit of 200 m, eyes 2 m up: the square under the feet is at hand, and so should split.
	const FVector Summit(0.0, 0.0, Radius + 20200.0);
	const double Old = FMath::Max(0.0, 20200.0 - Size * 0.75);
	TestTrue(TEXT("the old rule left the summit coarse"), Old > Size * 1.4);
	TestEqual(TEXT("standing on the ground, the square is at hand"),
		PlanetDetail::TileDistance(Summit, Up, Radius, 19000.0, 20100.0, Size), 0.0);
	TestTrue(TEXT("splits at every detail factor"), PlanetDetail::TileDistance(Summit, Up, Radius, 19000.0, 20100.0, Size) < Size * 1.4 * PlanetDetail::FGovernor::MinFactor);

	// Above the highest ground of the square, the gap to it counts; below the lowest too.
	TestTrue(TEXT("above"), FMath::IsNearlyEqual(PlanetDetail::TileDistance(Over, Up, Radius, 0.0, 1000.0, Size), 4000.0 - Size * 0.75, 0.01));
	const FVector Under(0.0, 0.0, Radius - 3000.0);
	TestTrue(TEXT("below"), FMath::IsNearlyEqual(PlanetDetail::TileDistance(Under, Up, Radius, -500.0, 0.0, Size), 2500.0 - Size * 0.75, 0.01));

	// Sideways it is the ordinary distance.
	const FVector Aside = FVector(FMath::Sin(0.1), 0.0, FMath::Cos(0.1)) * (Radius + 100.0);
	const double Lateral = FVector::Dist(Aside, Up * (Radius + 100.0)) - Size * 0.75;
	TestTrue(TEXT("beside a square at the viewer's height"),
		FMath::IsNearlyEqual(PlanetDetail::TileDistance(Aside, Up, Radius, 0.0, 200.0, Size), Lateral, 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetTextureOffsetTest, "CodexMCPTest.Detail.TextureOffset", DetailTestFlags)
bool FPlanetTextureOffsetTest::RunTest(const FString&)
{
	for (const double Scale : { 150.0, 220.0, 600.0, 900.0 })
	{
		TestEqual(*FString::Printf(TEXT("the period holds whole textures of %.0f cm"), Scale), FMath::Fmod(PlanetDetail::TexturePeriod, Scale), 0.0);
	}
	const FVector Far(9876543.21, -5300000.5, 2234567.89), Near(123.0, -45.5, 6.0);
	const FVector Offset = PlanetDetail::TextureOffset(Far);
	for (const double Axis : { Offset.X, Offset.Y, Offset.Z })
	{
		TestTrue(TEXT("within one period"), Axis >= 0.0 && Axis < PlanetDetail::TexturePeriod);
	}
	// The square stays where it is: only whole periods are dropped.
	for (const double Gone : { Far.X - Offset.X, Far.Y - Offset.Y, Far.Z - Offset.Z })
	{
		TestTrue(TEXT("a whole number of periods"), FMath::Abs(Gone / PlanetDetail::TexturePeriod - FMath::RoundToDouble(Gone / PlanetDetail::TexturePeriod)) < 1e-9);
	}
	TestTrue(TEXT("a small centre is moved by a period at most"), PlanetDetail::TextureOffset(Near).Equals(FVector(123.0, PlanetDetail::TexturePeriod - 45.5, 6.0), 1e-9));
	// What the shader gets, in 32 bits: the sum with a point 50 m off keeps a hundredth of a centimetre; the plain
	// centre in 32 bits lost almost a centimetre.
	const double Local = 5000.0;
	const double Reduced = double(float(Offset.X)) + double(float(Local));
	TestTrue(TEXT("fine digits kept"), FMath::Abs(double(float(Reduced)) - (Offset.X + Local)) < 0.01);
	TestTrue(TEXT("the plain 32-bit sum could not"), FMath::Abs(double(float(double(float(Far.X)) + double(float(Local)))) - (Far.X + Local)) > 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFinestLevelTest, "CodexMCPTest.Detail.FinestLevel", DetailTestFlags)
bool FPlanetFinestLevelTest::RunTest(const FString&)
{
	TestEqual(TEXT("the Moon, 17.4 km"), PlanetDetail::FinestLevel(1737000.0), 9);
	TestEqual(TEXT("100 km"), PlanetDetail::FinestLevel(10000000.0), 11);
	TestEqual(TEXT("a small world is never coarser than its roots"), PlanetDetail::FinestLevel(20000.0), 3);
	int32 Previous = 0;
	for (double Radius = 100000.0; Radius < 2e7; Radius *= 1.3)
	{
		const int32 Level = PlanetDetail::FinestLevel(Radius);
		TestTrue(TEXT("never decreases with the radius"), Level >= Previous);
		const double Spacing = Radius * (PI / 2.0) / double(1 << Level) / 32.0;
		TestTrue(TEXT("vertices at most 2.4 m apart (above the root level)"), Spacing <= 240.0 || Level == 3);
		Previous = Level;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScatterShiftTest, "CodexMCPTest.Detail.ScatterShift", DetailTestFlags)
bool FPlanetScatterShiftTest::RunTest(const FString&)
{
	TestEqual(TEXT("the Moon, 17.4 km"), PlanetDetail::ScatterShift(1737000.0), 3);
	TestEqual(TEXT("100 km"), PlanetDetail::ScatterShift(10000000.0), 5);
	TestEqual(TEXT("an asteroid is not coarser"), PlanetDetail::ScatterShift(100000.0), 0);
	// A cell keeps about its size in metres (a quarter of the circumference, over two to the level), whatever the radius.
	for (const double Radius : { 1737000.0, 10000000.0, 20000000.0, 100000000.0 })
	{
		const double Cell = Radius / double(1 << PlanetDetail::ScatterShift(Radius));
		TestTrue(TEXT("the cell keeps its size in metres within 1.5"), Cell > 300000.0 / 1.5 && Cell < 300000.0 * 1.5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetReliefTest, "CodexMCPTest.Detail.Relief", DetailTestFlags)
bool FPlanetReliefTest::RunTest(const FString&)
{
	double Mountain = 0, Depth = 0;
	PlanetDetail::ReliefFromRadius(1737000.0, Mountain, Depth);
	TestTrue(TEXT("the Moon: 261 m"), FMath::IsNearlyEqual(Mountain, 26055.0, 1.0));
	PlanetDetail::ReliefFromRadius(10000000.0, Mountain, Depth);
	TestTrue(TEXT("100 km: 1.5 km"), FMath::IsNearlyEqual(Mountain, 150000.0, 1.0));
	TestTrue(TEXT("100 km: abyss 450 m"), FMath::IsNearlyEqual(Depth, 45000.0, 1.0));
	double Previous = 0.0;
	for (const double Radius : { 50000.0, 1737000.0, 1.0e7, 1.0e8, 6.4e8, 6.4e9 })
	{
		PlanetDetail::ReliefFromRadius(Radius, Mountain, Depth);
		TestTrue(TEXT("never decreasing"), Mountain >= Previous);
		TestTrue(TEXT("plausible summit"), Mountain >= 20000.0 && Mountain <= 885000.0);
		TestTrue(TEXT("plausible abyss"), Depth >= 6000.0 && Depth <= 1100000.0 && Depth < Mountain);
		TestTrue(TEXT("a summit stays a small share of the radius"), Radius < 1737000.0 || Mountain < 0.07 * Radius);
		Previous = Mountain;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWeighedFrameTest, "CodexMCPTest.Detail.WeighedFrame", DetailTestFlags)
bool FPlanetWeighedFrameTest::RunTest(const FString&)
{
	using G = PlanetDetail::FGovernor;
	// Held to the screen's 60 images a second, the frame is not slow: the render thread and the card only waited (T192).
	TestTrue(TEXT("at the screen's pace with a light game thread: room to rise"), G::WeighedFrameMs(16.7, 10.8) < G::BudgetMs * 0.9);
	TestTrue(TEXT("a heavy game thread still counts"), G::WeighedFrameMs(16.7, 19.0) > G::BudgetMs);
	TestTrue(TEXT("frames longer than the screen's are slow"), G::WeighedFrameMs(20.0, 10.0) > G::BudgetMs);
	TestTrue(TEXT("free of the screen, a fast frame is fast"), G::WeighedFrameMs(11.0, 9.0) < G::BudgetMs * 0.9);
	// Fed what a capped screen shows, the governor climbs off its floor.
	G Governor;
	Governor.Factor = G::MinFactor;
	for (int32 i = 0; i < 600; ++i) Governor.Update(G::WeighedFrameMs(16.7, 10.8), 1.0 / 60.0);
	TestTrue(TEXT("rises off the floor at the screen's pace"), Governor.Factor > G::MinFactor);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGovernorResolutionTest, "CodexMCPTest.Detail.GovernorResolution", DetailTestFlags)
bool FPlanetGovernorResolutionTest::RunTest(const FString&)
{
	using G = PlanetDetail::FGovernor;
	G Governor;
	for (int32 i = 0; i < 60 * 2; ++i) Governor.Update(19.0, 1.0 / 60.0);
	TestEqual(TEXT("the relief goes first, the picture keeps its size"), Governor.Resolution, 1.0);
	for (int32 i = 0; i < 60 * 20; ++i) Governor.Update(19.0, 1.0 / 60.0);
	TestEqual(TEXT("then the relief is at its floor"), Governor.Factor, G::MinFactor);
	TestTrue(TEXT("and the picture shrinks"), Governor.Resolution < 1.0);
	TestTrue(TEXT("but not below its floor"), Governor.Resolution >= G::MinResolution);
	for (int32 i = 0; i < 60 * 30; ++i) Governor.Update(12.0, 1.0 / 60.0);
	TestEqual(TEXT("fast frames give the picture back first"), Governor.Resolution, 1.0);
	TestTrue(TEXT("before the relief"), Governor.Factor < 1.0);
	G Full;
	for (int32 i = 0; i < 60 * 20; ++i) Full.Update(10.0, 1.0 / 60.0, 0, G::TileBudget + 50);
	TestTrue(TEXT("too many squares on fast frames cost relief, never the picture"), Full.Factor == G::MinFactor && Full.Resolution == 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGovernorTest, "CodexMCPTest.Detail.Governor", DetailTestFlags)
bool FPlanetGovernorTest::RunTest(const FString&)
{
	PlanetDetail::FGovernor Governor;
	for (int32 i = 0; i < 44; ++i) Governor.Update(25.0, 0.025);
	TestTrue(TEXT("one step down after 1 s of slow frames"), FMath::IsNearlyEqual(Governor.Factor, 0.85, 0.001));
	for (int32 i = 0; i < 520; ++i) Governor.Update(12.0, 0.012);
	TestTrue(TEXT("back up after 5 s of fast frames"), FMath::IsNearlyEqual(Governor.Factor, 1.0, 0.001));
	for (int32 i = 0; i < 2000; ++i) Governor.Update(12.0, 0.012);
	TestEqual(TEXT("never above one"), Governor.Factor, 1.0);
	for (int32 i = 0; i < 2000; ++i) Governor.Update(40.0, 0.04);
	TestTrue(TEXT("never below the floor"), FMath::IsNearlyEqual(Governor.Factor, PlanetDetail::FGovernor::MinFactor, 0.001));
	for (int32 i = 0; i < 1000; ++i) Governor.Update(15.5, 0.0155);
	TestTrue(TEXT("15.5 ms is too close to the budget to raise"), FMath::IsNearlyEqual(Governor.Factor, PlanetDetail::FGovernor::MinFactor, 0.001));
	// One frame in ten longer than the others does not hold it down.
	PlanetDetail::FGovernor Uneven;
	Uneven.Factor = PlanetDetail::FGovernor::MinFactor;
	for (int32 i = 0; i < 6000; ++i) Uneven.Update(i % 10 ? 12.5 : 18.0, 0.0167);
	TestEqual(TEXT("uneven frames with room to spare climb back"), Uneven.Factor, 1.0);
	// A place that is fast at one detail and slow at the next: it tries less and less often.
	PlanetDetail::FGovernor Edge;
	Edge.Factor = 0.7;
	int32 Changes = 0;
	for (int32 i = 0; i < 18000; ++i)
	{
		const double Was = Edge.Factor;
		Edge.Update(Edge.Factor > 0.75 ? 18.0 : 13.0, 0.0167);
		if (Edge.Factor != Was) ++Changes;
	}
	TestTrue(FString::Printf(TEXT("it settles (%d changes in five minutes)"), Changes), Changes > 0 && Changes <= 16);
	// Too many plants lower the detail even when the frames are fast.
	PlanetDetail::FGovernor Crowded;
	for (int32 i = 0; i < 80; ++i) Crowded.Update(8.0, 0.025, 90000);
	TestTrue(TEXT("a crowd trims the plants at fast frames"), Crowded.Crowd < 0.9);
	TestEqual(TEXT("and leaves the terrain alone"), Crowded.Factor, 1.0);
	const double Lowered = Crowded.Crowd;
	for (int32 i = 0; i < 1000; ++i) Crowded.Update(8.0, 0.025, 58000);
	TestEqual(TEXT("close to the budget it does not come back"), Crowded.Crowd, Lowered);
	for (int32 i = 0; i < 4000; ++i) Crowded.Update(8.0, 0.025, 90000);
	TestEqual(TEXT("the trim has a floor"), Crowded.Crowd, PlanetDetail::FGovernor::MinCrowd);
	for (int32 i = 0; i < 8000; ++i) Crowded.Update(8.0, 0.025, 30000);
	TestEqual(TEXT("under the budget it comes back"), Crowded.Crowd, 1.0);
	return true;
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetParentShapeTest, "CodexMCPTest.Detail.ParentShape", DetailTestFlags)
bool FPlanetParentShapeTest::RunTest(const FString&)
{
	// A 2 x 2 grid (one parent quad) with a bump in every vertex but the corners, then its 4 skirts of 3 points.
	constexpr int32 Quads = 2, N = Quads + 1;
	TArray<FVector> V;
	for (int32 j = 0; j < N; ++j)
		for (int32 i = 0; i < N; ++i)
			V.Add(FVector(i * 100.0, j * 100.0, (i % 2 || j % 2) ? 50.0 : i * 10.0 + j * 20.0));
	const int32 Grid = V.Num();
	for (int32 Edge = 0; Edge < 4; ++Edge)
		for (int32 k = 0; k < N; ++k) V.Add(FVector(0.0, 0.0, -1000.0 - Edge * 10 - k));
	const TArray<FVector> From = PlanetDetail::ParentShape(V, Quads);
	TestEqual(TEXT("one start point per vertex"), From.Num(), V.Num());
	if (From.Num() != V.Num()) return false;
	TestEqual(TEXT("corners stay"), From[0], V[0]);
	TestEqual(TEXT("corners stay (far)"), From[8], V[8]);
	TestEqual(TEXT("edge middle on the parent edge"), From[1], (V[0] + V[2]) * 0.5);
	TestEqual(TEXT("left edge middle"), From[3], (V[0] + V[6]) * 0.5);
	// The parent cut its quad along (1,0)-(0,1) in its own units: (2,0)-(0,2) here.
	TestEqual(TEXT("centre on the parent's diagonal"), From[4], (V[2] + V[6]) * 0.5);
	// Skirt edge 0 hangs under row 0: its middle point moves with grid vertex 1.
	TestEqual(TEXT("skirt follows its vertex"), From[Grid + 1], V[Grid + 1] + (From[1] - V[1]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGovernorBudgetsTest, "CodexMCPTest.Detail.GovernorBudgets", DetailTestFlags)
bool FPlanetGovernorBudgetsTest::RunTest(const FString&)
{
	using G = PlanetDetail::FGovernor;
	// Too many tiles lower the terrain detail even when the frames are fast.
	G Tiled;
	for (int32 i = 0; i < 44; ++i) Tiled.Update(8.0, 0.025, 0, G::TileBudget + 100, 0.0);
	TestTrue(TEXT("tiles over budget shed detail"), Tiled.Factor < 1.0);
	const double Shed = Tiled.Factor;
	for (int32 i = 0; i < 400; ++i) Tiled.Update(8.0, 0.025, 0, int32(G::TileBudget * 0.9), 0.0);
	TestEqual(TEXT("close to the tile budget it does not come back"), Tiled.Factor, Shed);
	for (int32 i = 0; i < 400; ++i) Tiled.Update(8.0, 0.025, 0, G::TileBudget / 2, 0.0);
	TestEqual(TEXT("well under it comes back"), Tiled.Factor, 1.0);

	// Too much memory sheds both the terrain and the plants.
	G Heavy;
	for (int32 i = 0; i < 80; ++i) Heavy.Update(8.0, 0.025, 1000, 100, G::MemoryBudgetMB + 500.0);
	TestTrue(TEXT("memory over budget sheds terrain"), Heavy.Factor < 1.0);
	TestTrue(TEXT("and plants"), Heavy.Crowd < 0.9);

	// Everything inside its budget: nothing moves.
	G Calm;
	for (int32 i = 0; i < 400; ++i) Calm.Update(8.0, 0.025, 1000, 100, 2000.0);
	TestEqual(TEXT("calm factor"), Calm.Factor, 1.0);
	TestEqual(TEXT("calm crowd"), Calm.Crowd, 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDeepWoodsTest, "CodexMCPTest.Detail.DeepWoods", DetailTestFlags)
bool FPlanetDeepWoodsTest::RunTest(const FString&)
{
	// T307: leaves lose their outline only where trees hide one another.
	FPlanetShape Shape;
	Shape.Init(1337, 1.0e7, 150000.0, 300000.0);
	FRandomStream Rng(307);
	FVector Wood = FVector::ZeroVector;
	int32 Woods = 0, Deep = 0;
	for (int32 i = 0; i < 6000; ++i)
	{
		const FVector Dir = Rng.VRand();
		if (!PlanetDetail::IsDeepInWoods(Shape, Dir, 0.0)) continue;
		++Woods;
		if (!PlanetDetail::IsDeepInWoods(Shape, Dir, 10000.0)) continue;
		++Deep;
		Wood = Dir;
	}
	TestTrue(FString::Printf(TEXT("most of the woods are deep: %d of %d"), Deep, Woods), Woods > 50 && Deep > Woods / 2);
	TestFalse(TEXT("not in the savanna"), PlanetDetail::IsDeepInWoods(Shape, Shape.FindBiomeDirection(EPlanetBiome::Savanna), 0.0));
	TestFalse(TEXT("no wood goes round the planet"), PlanetDetail::IsDeepInWoods(Shape, Wood, 5.0e6));
	TestTrue(TEXT("walking is under the crowns, flying is not"), PlanetQuality::IsUnderCrowns(false, 200.0) && !PlanetQuality::IsUnderCrowns(true, 4500.0));
	TestTrue(TEXT("between the two, as before"), PlanetQuality::IsUnderCrowns(true, 1000.0) && !PlanetQuality::IsUnderCrowns(false, 1000.0));
	const PlanetQuality::ELevel Before = PlanetQuality::Current();
	TestEqual(TEXT("a lone broad-leaved tree keeps its leaves"), PlanetQuality::WholeLeaves(false, false), 0.f);
	TestTrue(TEXT("deep woods do not, unless the best picture is asked for"), Before == PlanetQuality::ELevel::Best || PlanetQuality::WholeLeaves(true, false) > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFarTreesTest, "CodexMCPTest.Detail.FarTrees", DetailTestFlags)
bool FPlanetFarTreesTest::RunTest(const FString&)
{
	// The far cells carry a share of every tree; the near cells leave exactly that share to them.
	constexpr double Share = 0.06;
	constexpr int32 Draws = 100000;
	int32 KeptNear = 0;
	for (int32 i = 0; i < Draws; ++i)
	{
		if (!PlanetDetail::LeftToFarTrees((i + 0.5f) / Draws, Share)) ++KeptNear;
	}
	const double Near = double(KeptNear) / Draws;
	const double Far = PlanetDetail::FarTreeDensity(1.0, Share);
	TestEqual(TEXT("near keeps the rest"), Near, 1.0 - Share, 0.001);
	TestEqual(TEXT("near and far make the whole forest"), Near + Far, 1.0, 0.001);
	TestEqual(TEXT("no far trees when the share is 0"), PlanetDetail::FarTreeDensity(0.35f, 0.0), 0.f);
	TestFalse(TEXT("a share of 0 leaves every tree near"), PlanetDetail::LeftToFarTrees(0.0f, 0.0));
	return true;
}

#if WITH_DEV_AUTOMATION_TESTS
// G5: a vehicle crushes the plants under it and fells the trees it hits hard enough.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDamageTest, "CodexMCPTest.Detail.VehicleDamage", DetailTestFlags)
bool FPlanetDamageTest::RunTest(const FString&)
{
	TestFalse(TEXT("walking pace leaves the grass"), PlanetDetail::Mows(100.0));
	TestTrue(TEXT("a moving car flattens it"), PlanetDetail::Mows(400.0));
	TestFalse(TEXT("a slow bump leaves the tree"), PlanetDetail::Fells(500.0));
	TestTrue(TEXT("a fast car fells it"), PlanetDetail::Fells(1500.0));

	const FVector Scale(1.0, 1.0, 1.2);
	TestFalse(TEXT("standing plant"), PlanetDetail::IsCrushed(Scale));
	const FVector Flat = PlanetDetail::Crushed(Scale);
	TestTrue(TEXT("crushed plant"), PlanetDetail::IsCrushed(Flat));
	TestTrue(TEXT("lower"), Flat.Z < Scale.Z * 0.5);
	TestTrue(TEXT("spread a little"), Flat.X >= Scale.X);
	return true;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
// G6: a rock of moderate size breaks when a vehicle hits it fast; big boulders and slow bumps leave it whole.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRockBreakTest, "CodexMCPTest.Detail.RockBreak", DetailTestFlags)
bool FPlanetRockBreakTest::RunTest(const FString&)
{
	TestTrue(TEXT("a fast car breaks a 1.5 m rock"), PlanetDetail::Breaks(1500.0, 150.0));
	TestFalse(TEXT("a slow bump does not"), PlanetDetail::Breaks(400.0, 150.0));
	TestFalse(TEXT("a 6 m boulder stays whole"), PlanetDetail::Breaks(3000.0, 600.0));
	TestTrue(TEXT("at least three pieces"), PlanetDetail::FragmentCount(50.0) >= 3);
	TestTrue(TEXT("bigger rocks give more pieces"), PlanetDetail::FragmentCount(300.0) > PlanetDetail::FragmentCount(100.0));
	TestTrue(TEXT("never a heap"), PlanetDetail::FragmentCount(10000.0) <= 8);
	return true;
}
#endif
