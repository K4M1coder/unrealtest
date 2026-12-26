#include "Misc/AutomationTest.h"
#include "PlanetCurl.h"
#include "PlanetDash.h"
#include "PlanetWaves.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCurlSectionTest, "UnrealMCPTest.Waves.CurlSection", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCurlSectionTest::RunTest(const FString&)
{
	using namespace PlanetCurl;
	FVector2D At[Lip + Face];
	float White[Lip + Face];
	FWave Wave;
	auto Cut = [&](double Age) { Wave.Age = Age; Section(Wave, At, White); };
	const double H = Wave.Crest - Wave.Trough;

	Cut(-3.0);
	bool bUp = true, bDown = true, bDry = true;
	for (int32 i = 1; i < Lip + Face; ++i) bUp &= At[i].X >= At[i - 1].X, bDown &= At[i].Y <= At[i - 1].Y, bDry &= White[i] <= 0.f;
	TestTrue(TEXT("before it breaks: one slope from the crest to the foot, clear"), bUp && bDown && bDry);
	TestEqual(TEXT("as long as the plain roller"), At[Lip + Face - 1].X, Wave.Front, 1.0);

	Cut(0.6);
	const FVector2D Tip = At[Lip - 1];
	double Deepest = UE_BIG_NUMBER;
	for (int32 i = Lip; i < Lip + Face; ++i) Deepest = FMath::Min(Deepest, At[i].X);
	TestTrue(TEXT("the lip hangs ahead of the face, over air"), Tip.X - Deepest > 0.4 * H && Tip.Y > Wave.Trough + 0.3 * H);
	TestTrue(TEXT("its edge is torn white"), White[Lip - 1] > 0.6f && White[Lip + Face - 1] < 0.1f);

	Cut(1.0);
	TestEqual(TEXT("it lands on the trough"), At[Lip - 1].Y, Wave.Trough, 1.0);

	Cut(3.0);
	bool bWhite = true;
	for (const float W : White) bWhite &= W > 0.5f;
	TestTrue(TEXT("then all is froth"), bWhite);

	// Where the skin gives way to the ocean, in a hand of water: no roll nor lip left standing.
	Wave.Whole = 0.0;
	Cut(3.0);
	bool bPlain = true;
	for (int32 i = 1; i < Lip + Face; ++i) bPlain &= At[i].X >= At[i - 1].X && At[i].Y <= At[i - 1].Y && White[i] <= 0.f;
	TestTrue(TEXT("a skin that ends is a plain wave"), bPlain);
	TestEqual(TEXT("as long as that of the ocean"), At[Lip + Face - 1].X, Wave.Front, 1.0);
	Wave.Whole = 1.0;

	// No jump from one moment to the next.
	double Most = 0.0;
	TArray<FVector2D> Before;
	for (double Age = -3.0; Age < 3.0; Age += 0.01)
	{
		Cut(Age);
		if (!Before.IsEmpty()) for (int32 i = 0; i < Lip + Face; ++i) Most = FMath::Max(Most, FVector2D::Distance(Before[i], At[i]));
		Before = TArray<FVector2D>(At, Lip + Face);
	}
	TestTrue(FString::Printf(TEXT("it moves without a jump (%.1f cm in a hundredth of a fall)"), Most), Most < 0.06 * H);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCurlTravelTest, "UnrealMCPTest.Waves.CurlTravel", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCurlTravelTest::RunTest(const FString&)
{
	// A beach whose edge wanders by some metres, holes in its bed, and a pool behind the sand.
	constexpr int32 Rows = 41, Steps = 60;
	TArray<float> Depth, Phase, Keep;
	Depth.SetNumZeroed(Rows * Steps), Phase.SetNumZeroed(Rows * Steps), Keep.SetNumZeroed(Rows * Steps);
	for (int32 r = 0; r < Rows; ++r)
		for (int32 s = 0; s < Steps; ++s)
		{
			const double Edge = 20.0 + 3.0 * FMath::Sin(r * 0.5);
			Depth[r * Steps + s] = float(FMath::Max(0.0, (s - Edge) * 8.0 * (1.0 + 0.4 * FMath::Sin(r * 1.7 + s * 0.9))));
			if (s < 10) Depth[r * Steps + s] = 25.f;
		}
	PlanetCurl::Travel(Depth, Rows, Steps, 100.0, 6.0, Phase, Keep);
	bool bOut = true, bWhole = true;
	double Bent = 0.0;
	for (int32 r = 0; r < Rows; ++r)
	{
		for (int32 s = 25; s < Steps; ++s)
		{
			bOut &= Phase[r * Steps + s] > Phase[r * Steps + s - 1];
			bWhole &= Keep[r * Steps + s] == 1.f;
			if (r > 0) Bent = FMath::Max(Bent, double(FMath::Abs(Phase[r * Steps + s] - Phase[(r - 1) * Steps + s])));
		}
		TestEqual(TEXT("the pool behind has none"), Keep[r * Steps + 5], 0.f);
	}
	TestTrue(TEXT("later further in, everywhere"), bOut);
	TestTrue(TEXT("the whole sea has rollers"), bWhole);
	TestTrue(FString::Printf(TEXT("the crests stay whole along the coast (%.2f rad from a row to the next)"), Bent), Bent < 0.4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCurlPlaceTest, "UnrealMCPTest.Waves.CurlPlace", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCurlPlaceTest::RunTest(const FString&)
{
	using namespace PlanetCurl;
	for (const double Xi : { 0.2, 0.6, 1.5, 4.0 })
	{
		const double Crest = CrestPhase(Skew(Xi)), Top = PlanetSurf::Profile(Crest, Xi);
		TestTrue(TEXT("the skin stands on the crest of the roller"), Top > 0.9999 && PlanetSurf::Profile(-Crest, Xi) < -0.9999);
		TestEqual(TEXT("the sea makes full room there"), Room(0.0, Crest), 1.0);
		TestEqual(TEXT("down to the trough"), Room(-1.99 * Crest, Crest), 1.0);
		TestEqual(TEXT("and none behind the skin"), Room(RoomEnd * UE_DOUBLE_TWO_PI + 0.01, Crest), 0.0);
	}
	const double Broken = BreakDepth(110.0);
	TestTrue(TEXT("the same breaking as the rollers"), PlanetSurf::IsBreaking(1.1, Broken / 100.0 - 0.01) && !PlanetSurf::IsBreaking(1.1, Broken / 100.0 + 0.01));
	TestEqual(TEXT("a lake has none"), Share(20.0, 16.0, 0.6), 0.0);
	bool bSlots = true;
	for (int32 N = -20; N < 20; ++N) bSlots &= Slot(N, 6) >= 0 && Slot(N, 6) < 6 && Slot(N + 6, 6) == Slot(N, 6) && Slot(N + 1, 6) != Slot(N, 6);
	TestTrue(TEXT("the waves before the first have a skin of their own too"), bSlots);
	TestEqual(TEXT("deep water neither"), Share(500.0, 110.0, 0.6), 0.0);
	TestEqual(TEXT("a wave that only surges neither"), Share(100.0, 110.0, 5.0), 0.0);
	TestTrue(TEXT("a breaking one does"), Share(0.9 * Broken, 110.0, 0.6) > 0.99);
	TestTrue(TEXT("older as it runs in"), Age(1.05 * Broken, 0.08, 110.0, 130.0) < 0.0 && Age(0.7 * Broken, 0.08, 110.0, 130.0) > 1.0);
	TestTrue(TEXT("thrown further by a steeper bed"), Throw(1.0) > 2.0 * Throw(0.2));

	const PlanetDash::FCabin Open = PlanetDash::Open(FVector(-5.0, -38.0, 80.0));
	TestTrue(TEXT("the open car has its dials and its wheel before the driver"), Open.Panels.Num() == 1 && Open.Hoops.Num() == 4 && Open.Panels[0].Place.Y == -38.0);
	return true;
}

#endif
