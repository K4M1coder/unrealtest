#include "Misc/AutomationTest.h"
#include "PlanetWaves.h"
#include "PlanetSurge.h"
#include "PlanetShape.h"
#include "PlanetDetail.h"
#include "PlanetGiants.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWavesTest, "UnrealMCPTest.Waves.Surface",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetWavesTest::RunTest(const FString&)
{
	double Highest = 0.0, Spread = 0.0;
	for (int32 i = 0; i < 2000; ++i)
	{
		const FVector P = FVector(10000000.0, i * 137.0, i * 71.0);
		const double H = PlanetWaves::Height(P, i * 0.37, 2000.0);
		Highest = FMath::Max(Highest, FMath::Abs(H));
		Spread = FMath::Max(Spread, FMath::Abs(H - PlanetWaves::Height(P, i * 0.37 + 1.5, 2000.0)));
		TestEqual(TEXT("flat at the shore"), PlanetWaves::Height(P, i * 0.37, 0.0), 0.0);
	}
	TestTrue(TEXT("visible swell"), Highest > 40.0);
	TestTrue(TEXT("bounded"), Highest <= PlanetWaves::MaxHeight);
	TestTrue(TEXT("it moves"), Spread > 20.0);
	for (double T = 0.0; T < 300.0; T += 7.0)
	{
		const FVector W = PlanetWaves::Wind(T);
		TestTrue(TEXT("wind stays a breeze along the ground"), W.Z == 0.0 && W.Size() > 20.0 && W.Size() < 400.0);
	}
	// The fronts of the longest swell are bent: four straight plane waves draw a lattice seen from a plane (T170).
	const FVector Direction = FVector(0.82, 0.33, 0.47).GetSafeNormal();
	const FVector Along = FVector::CrossProduct(Direction, FVector::UpVector).GetSafeNormal();
	double Least = 0.0, Most = 0.0;
	for (int32 i = 0; i < 100; ++i)
	{
		const FVector P = FVector(10000000.0, 0.0, 0.0) + Along * (i * 500.0);
		const double Phase = FVector::DotProduct(PlanetWaves::Bent(P), Direction);
		TestTrue(TEXT("bending stays local"), FVector::Dist(PlanetWaves::Bent(P), P) <= 2100.0);
		if (i == 0) Least = Most = Phase;
		Least = FMath::Min(Least, Phase);
		Most = FMath::Max(Most, Phase);
	}
	TestTrue(TEXT("a front strays by more than a quarter of the longest wave"), Most - Least > 1300.0);
	double Fastest = 0.0;
	for (int32 i = 0; i < 200; ++i)
	{
		const FVector P = FVector(FMath::Sin(i * 1.3), FMath::Cos(i * 0.7), FMath::Sin(i * 0.29 + 1.0)).GetSafeNormal() * 10000000.0;
		const FVector V = PlanetWaves::Current(P);
		TestTrue(TEXT("currents run along the sea"), FMath::Abs(FVector::DotProduct(V, P.GetSafeNormal())) < 0.01);
		TestTrue(TEXT("currents stay swimmable"), V.Size() <= PlanetWaves::MaxCurrent + 0.01);
		Fastest = FMath::Max(Fastest, V.Size());
	}
	TestTrue(TEXT("some water actually moves"), Fastest > 60.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwellExposureTest, "UnrealMCPTest.Waves.Exposure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetSwellExposureTest::RunTest(const FString&)
{
	// The swell grows with the exposure, in every way: size of the short waves, the long wave, the highest crest.
	double PreviousRms = 0.0, PreviousScale = 0.0, PreviousLong = 0.0;
	for (double E = 0.0; E <= 1.0001; E += 0.1)
	{
		double Sum = 0.0, Highest = 0.0;
		int32 N = 0;
		for (int32 i = 0; i < 3000; ++i, ++N)
		{
			const FVector P = FVector(10000000.0, i * 211.0, i * 97.0);
			const double H = PlanetWaves::Height(P, i * 0.41, 2000.0, E);
			Sum += H * H;
			Highest = FMath::Max(Highest, FMath::Abs(H));
		}
		const double Rms = FMath::Sqrt(Sum / N);
		TestTrue(TEXT("a more exposed sea is rougher"), Rms >= PreviousRms - 0.01);
		TestTrue(TEXT("the highest crest stays under MaxHeight"), Highest <= PlanetWaves::MaxHeight);
		TestTrue(TEXT("the scale never decreases"), PlanetWaves::ExposureScale(E) >= PreviousScale);
		TestTrue(TEXT("the long wave never decreases"), PlanetWaves::LongShare(E) >= PreviousLong);
		PreviousRms = Rms; PreviousScale = PlanetWaves::ExposureScale(E); PreviousLong = PlanetWaves::LongShare(E);
	}
	TestEqual(TEXT("no long wave on a sheltered sea"), PlanetWaves::LongShare(0.4), 0.0);
	TestEqual(TEXT("sheltered water keeps a third of the swell"), PlanetWaves::ExposureScale(0.0), PlanetWaves::Calm);
	TestEqual(TEXT("open water has all of it"), PlanetWaves::ExposureScale(1.0), 1.0);
	// A wave never rises above a share of the water under it, whatever the exposure.
	for (const double Depth : { 20.0, 50.0, 100.0, 200.0, 399.0 })
	{
		for (int32 i = 0; i < 400; ++i)
		{
			const double H = PlanetWaves::Height(FVector(10000000.0, i * 311.0, i * 53.0), i * 0.9, Depth, 1.0);
			TestTrue(TEXT("under 0.78 of the depth"), FMath::Abs(H) <= 0.78 * Depth);
		}
	}
	// Heights differ gently from one vertex to the next: no jump along a line from the beach out to sea.
	double Worst = 0.0;
	for (int32 i = 0; i < 400; ++i)
	{
		const double A = i / 400.0, B = (i + 1) / 400.0;
		const FVector P = FVector(10000000.0, 1000.0 + i * 25.0, 0.0);
		Worst = FMath::Max(Worst, FMath::Abs(PlanetWaves::Height(P, 5.0, 2000.0, A) - PlanetWaves::Height(P, 5.0, 2000.0, B)));
	}
	TestTrue(TEXT("a small change of exposure is a small change of height"), Worst < 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetExposureShapeTest, "UnrealMCPTest.Waves.ExposureOnPlanets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetExposureShapeTest::RunTest(const FString&)
{
	// On each planet the exposure follows the distance to the coast in metres and the depth: the share of open sea is
	// that of its size, never a function of the radius.
	for (const double Radius : { 1737000.0, 10000000.0, 100000000.0 })
	{
		double Mountains = 0, Depth = 0;
		PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
		FPlanetShape Shape;
		Shape.Init(1337, Radius, Mountains, Depth);
		int32 Sea = 0, Land = 0, Open = 0, Sheltered = 0, Bad = 0;
		double AbyssSum = 0, AbyssN = 0, ShoreSum = 0, ShoreN = 0, MaxSeen = 0;
		for (int32 i = 0; i < 6000; ++i)
		{
			const double Z = 1.0 - 2.0 * (i + 0.5) / 6000.0, R = FMath::Sqrt(1.0 - Z * Z), A = i * 2.399963;
			const FVector Dir(R * FMath::Cos(A), R * FMath::Sin(A), Z);
			const double Ground = Shape.Height(Dir);
			const double E = Shape.Exposure(Dir, Ground);
			if (E < 0.0 || E > 1.0 || FMath::IsNaN(E)) ++Bad;
			if (Ground >= 0.0)
			{
				++Land;
				if (E != 0.0) ++Bad;
				continue;
			}
			++Sea;
			MaxSeen = FMath::Max(MaxSeen, E);
			if (E > 0.5) ++Open;
			if (E < 0.2) ++Sheltered;
			if (Ground < -0.8 * Depth) { AbyssSum += E; ++AbyssN; }
			if (Ground > -0.1 * Depth) { ShoreSum += E; ++ShoreN; }
		}
		const FString Name = FString::Printf(TEXT("%.0f km"), Radius / 100000.0);
		AddInfo(FString::Printf(TEXT("%s: sea %d land %d, open (>0.5) %.2f, sheltered (<0.2) %.2f, abysses %.2f over %.0f, shores %.2f over %.0f, max %.2f"),
			*Name, Sea, Land, double(Open) / FMath::Max(1, Sea), double(Sheltered) / FMath::Max(1, Sea), AbyssN > 0 ? AbyssSum / AbyssN : -1.0, AbyssN, ShoreN > 0 ? ShoreSum / ShoreN : -1.0, ShoreN, MaxSeen));
		TestEqual(*(Name + ": exposure is a number from 0 to 1, and 0 on land"), Bad, 0);
		TestTrue(*(Name + ": some sea is open"), Open > 0);
		if (AbyssN > 5 && ShoreN > 5) TestTrue(*(Name + ": abysses are rougher than shores"), AbyssSum / AbyssN > ShoreSum / ShoreN + 0.2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSurfTest, "UnrealMCPTest.Waves.Surf",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetSurfTest::RunTest(const FString&)
{
	using namespace PlanetSurf;
	// Size by fetch, the numbers of the spec for a 7 m/s wind: 4 cm over 100 m, 16 cm over 2 km, 1.1 m over 100 km.
	TestTrue(TEXT("100 m: 4 cm"), FMath::IsNearlyEqual(FetchHeight(100.0, 7.0), 0.036, 0.004));
	TestTrue(TEXT("2 km: 16 cm"), FMath::IsNearlyEqual(FetchHeight(2000.0, 7.0), 0.16, 0.01));
	TestTrue(TEXT("100 km: 1.1 m"), FMath::IsNearlyEqual(FetchHeight(100000.0, 7.0), 1.13, 0.05));
	TestTrue(TEXT("a longer fetch makes longer, taller waves"), FetchHeight(5000.0, 7.0) > FetchHeight(500.0, 7.0) && FetchPeriod(5000.0, 7.0) > FetchPeriod(500.0, 7.0));
	TestTrue(TEXT("a stronger wind raises more sea"), FetchHeight(5000.0, 12.0) > FetchHeight(5000.0, 7.0));
	TestTrue(TEXT("period at 100 km is a few seconds"), FetchPeriod(100000.0, 7.0) > 4.0 && FetchPeriod(100000.0, 7.0) < 8.0);
	TestEqual(TEXT("no fetch, no wave"), FetchHeight(0.0, 7.0), 0.0);
	// Form by the Iribarren number.
	const double L = DeepLength(5.0), H = 1.0;
	TestEqual(TEXT("a flat beach spills"), BreakerKind(Iribarren(0.02, H, L)) == EBreaker::Spilling, true);
	TestEqual(TEXT("a medium slope plunges"), BreakerKind(Iribarren(0.1, H, L)) == EBreaker::Plunging, true);
	TestEqual(TEXT("a wall surges"), BreakerKind(Iribarren(1.0, H, L)) == EBreaker::Surging, true);
	TestEqual(TEXT("thresholds"), int32(BreakerKind(0.49)) + 10 * int32(BreakerKind(0.5)) + 100 * int32(BreakerKind(3.3)) + 1000 * int32(BreakerKind(3.31)), 0 + 10 + 100 + 2000);
	// The depth limits the height: it follows 0.78 of the depth from the break to the shore.
	for (const double D : { 0.1, 0.5, 1.0, 2.0, 4.0, 8.0, 14.0 })
	{
		TestTrue(TEXT("never above 0.78 of the depth"), HeightAtDepth(1.5, D) <= 0.78 * D + 1.0e-9);
	}
	TestEqual(TEXT("deep water keeps the offshore height"), HeightAtDepth(0.8, 40.0), 0.8);
	TestTrue(TEXT("it shoals before it breaks"), HeightAtDepth(0.8, 6.0) > HeightAtDepth(0.8, 15.0));
	TestEqual(TEXT("it dies on the shore"), HeightAtDepth(0.8, 0.0), 0.0);
	TestTrue(TEXT("it breaks in shallow water, not in deep"), IsBreaking(0.8, 0.8) && !IsBreaking(0.8, 12.0));
	// A lake of 200 m: no roller; a coast facing the open sea: at least 50 cm.
	double Lake = 0.0, Open = 0.0;
	const double LakeHs = FetchHeight(200.0, Wind) * 100.0, LakeT = FetchPeriod(200.0, Wind);
	const double OpenHs = FetchHeight(100000.0, Wind) * 100.0, OpenT = FetchPeriod(100000.0, Wind);
	for (double D = 20.0; D < 400.0; D += 5.0)
	{
		for (double T = 0.0; T < 20.0; T += 0.3)
		{
			Lake = FMath::Max(Lake, FMath::Abs(Height(D, 0.05, LakeHs, LakeT, T)));
			Open = FMath::Max(Open, 2.0 * FMath::Abs(Height(D, 0.05, OpenHs, OpenT, T)));
		}
	}
	TestEqual(TEXT("a small lake has no roller"), Lake, 0.0);
	TestTrue(TEXT("an open coast has rollers of 50 cm at least (crest to trough)"), Open >= 50.0);
	// The height obeys the depth: crest to trough never exceeds 0.78 of the depth.
	for (double D = 10.0; D < 900.0; D += 17.0)
	{
		for (double T = 0.0; T < 15.0; T += 0.37)
		{
			TestTrue(TEXT("crest within the limit"), FMath::Abs(Height(D, 0.05, OpenHs, OpenT, T)) <= 0.5 * 0.78 * D + 0.01);
		}
	}
	TestEqual(TEXT("nothing under the sea bed"), Height(0.0, 0.05, OpenHs, OpenT, 1.0), 0.0);
	TestEqual(TEXT("nothing in the open"), Height(1500.0, 0.05, OpenHs, OpenT, 1.0), 0.0);
	// A flat beach spills, a steeper coast does not: their profiles differ in the front of the crest.
	double FrontFlat = 0.0, FrontPlunging = 0.0;
	for (double P = 0.0; P < 6.2832; P += 0.01)
	{
		FrontFlat = FMath::Max(FrontFlat, FMath::Abs(Profile(P + 0.01, 0.2) - Profile(P, 0.2)));
		FrontPlunging = FMath::Max(FrontPlunging, FMath::Abs(Profile(P + 0.01, 1.5) - Profile(P, 1.5)));
	}
	TestTrue(TEXT("a plunging face is steeper than a spilling one"), FrontPlunging > FrontFlat);
	// Crests run to the shore: phase falls as the depth falls (it grows with depth) at a fixed time.
	TestTrue(TEXT("phase grows with depth"), Phase(300.0, 0.05, 5.0, 0.0) > Phase(100.0, 0.05, 5.0, 0.0));
	TestTrue(TEXT("and the crests move shoreward in time"), Phase(200.0, 0.05, 5.0, 1.0) > Phase(200.0, 0.05, 5.0, 0.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetOpenSeaTest, "UnrealMCPTest.Waves.OpenSea",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetOpenSeaTest::RunTest(const FString&)
{
	using namespace PlanetWaves;
	// JONSWAP over 300 km of water: about 3 m by a wind of 10 m/s, 7 m by one of 25.
	const double Coast = Significant(0.45, 1.0), Open = Significant(1.0, 1.0), Storm = Significant(1.0, 1.75);
	AddInfo(FString::Printf(TEXT("significant height: coast %.0f cm, open sea %.0f, storm %.0f"), Coast, Open, Storm));
	TestTrue(TEXT("the open sea is more than twice as high as the coast"), Open > 2.0 * Coast);
	TestTrue(TEXT("some 3 to 4 metres in ordinary weather"), Open > 300.0 && Open < 420.0);
	TestTrue(TEXT("and 8 to 11 in the worst storm"), Storm > 800.0 && Storm < 1150.0);
	// What floats sees the height that was announced, and never more than the bound even then.
	double Sum = 0.0, Most = 0.0;
	SetSeaState(2.0);
	for (int32 i = 0; i < 6000; ++i) Most = FMath::Max(Most, FMath::Abs(Height(FVector(10000000.0, i * 3711.0, i * 1977.0), i * 0.37, 6000.0)));
	SetSeaState(1.0);
	for (int32 i = 0; i < 6000; ++i) Sum += FMath::Square(Height(FVector(10000000.0, i * 3711.0, i * 1977.0), i * 0.37, 6000.0));
	TestTrue(TEXT("the sea that floats is the sea announced"), FMath::Abs(4.0 * FMath::Sqrt(Sum / 6000.0) / Open - 1.0) < 0.15);
	TestTrue(TEXT("bounded in the worst storm"), Most <= MaxHeight && Most > 800.0);
	// Between two squares the skirt hides the seam, without hanging as a wall under a fine mesh.
	TestTrue(TEXT("a fine mesh needs little"), Gap(200.0) < 60.0 && Gap(200.0) > 3.0);
	TestTrue(TEXT("a coarser one more, never beyond the waves"), Gap(1000.0) > Gap(200.0) && Gap(1.0e6) <= MaxHeight);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGiantsTest, "UnrealMCPTest.Waves.Giants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetGiantsTest::RunTest(const FString&)
{
	using namespace PlanetGiants;
	double Mountains = 0, Depth = 0;
	PlanetDetail::ReliefFromRadius(1.0e7, Mountains, Depth);
	FPlanetShape Shape;
	Shape.Init(1337, 1.0e7, Mountains, Depth);
	double Calm = 0.0, Dangerous = 0.0, AgainstMost = 0.0, ReliefMost = 0.0;
	int32 CalmCount = 0, DangerousCount = 0, Near = 0;
	int32 Came[2] = { 0, 0 }, Asked[2] = { 0, 0 };
	for (int32 i = 0; i < 3000; ++i)
	{
		const double Z = 1.0 - 2.0 * (i + 0.5) / 3000.0, R = FMath::Sqrt(1.0 - Z * Z), A = i * 2.399963;
		const FVector Dir(R * FMath::Cos(A), R * FMath::Sin(A), Z);
		const FDanger D = DangerAt(Shape, Dir);
		if (Shape.Height(Dir) > -200.0 && D.Sum() > 0.15) ++Near;
		if (D.Open < 0.5) continue;
		AgainstMost = FMath::Max(AgainstMost, D.Against), ReliefMost = FMath::Max(ReliefMost, D.Relief);
		const bool bHot = D.Sum() > 0.45;
		(bHot ? Dangerous : Calm) += D.Sum();
		++(bHot ? DangerousCount : CalmCount);
		const FPlan Plan = PlanFor(Shape, Dir, i, 1.0), Again = PlanFor(Shape, Dir, i, 1.0);
		TestTrue(TEXT("the same seed, place and hour bring the same wave"), Plan.Height == Again.Height && Plan.Dir == Again.Dir);
		++Asked[bHot];
		if (!Plan.IsSet()) continue;
		++Came[bHot];
		TestTrue(TEXT("at least twice the sea around it"), Plan.Height >= 1.99 * FMath::Min(1300.0, PlanetWaves::Significant(Shape.Exposure(Plan.Dir), 1.0)));
		TestTrue(TEXT("and near enough to be seen"), FVector::Dist(Plan.Dir, Dir) * Shape.Radius < 90000.0);
	}
	AddInfo(FString::Printf(TEXT("open sea: %d places calm (danger %.2f), %d dangerous (%.2f); waves %d of %d and %d of %d; current %.2f, relief %.2f"),
		CalmCount, Calm / FMath::Max(1, CalmCount), DangerousCount, Dangerous / FMath::Max(1, DangerousCount), Came[0], Asked[0], Came[1], Asked[1], AgainstMost, ReliefMost));
	TestEqual(TEXT("no danger by the shore"), Near, 0);
	TestTrue(TEXT("currents and relief both make dangerous seas"), AgainstMost > 0.6 && ReliefMost > 0.6 && DangerousCount > 20);
	TestTrue(TEXT("where giants come much more often"), Came[1] * FMath::Max(1, Asked[0]) > 3 * Came[0] * Asked[1]);
	TestTrue(TEXT("and in a storm more still"), Chance(0.3, 1.75) > 2.0 * Chance(0.3, 1.0));

	FPlan Plan;
	Plan.Dir = FVector(0.3, 0.5, 0.8).GetSafeNormal(), Plan.Way = WayAt(Plan.Dir);
	Plan.Peak = 100.0, Plan.Height = 1500.0, Plan.Length = 16500.0, Plan.Half = 18000.0, Plan.bRolls = true;
	TestEqual(TEXT("nothing before its time"), At(Plan, 1.0e7, 100.0 - PlanetGiants::Reach).Amp, 0.0);
	const FWave Top = At(Plan, 1.0e7, 100.0), Later = At(Plan, 1.0e7, 101.0);
	double High = -1.0e9, Low = 1.0e9, Last = 0.0;
	for (double X = -20000.0; X <= 20000.0; X += 50.0)
	{
		const double H = Lift(Top, Top.At + Top.Way * X);
		High = FMath::Max(High, H), Low = FMath::Min(Low, H);
		if (X > -20000.0 && !TestTrue(TEXT("no step in the surface"), FMath::Abs(H - Last) < 60.0)) break;
		Last = H;
	}
	TestTrue(TEXT("crest to hollow, the height announced"), FMath::Abs(High - Low - 1500.0) < 30.0);
	TestTrue(TEXT("it runs along its way, at the speed of its length"), FMath::Abs(((Later.At - Top.At) | Top.Way) / Speed(Plan.Length) - 1.0) < 0.02);
	double Before = 0.0;
	for (double T = 100.0 - PlanetGiants::Reach; T <= 100.0; T += 0.25)
	{
		const double Amp = At(Plan, 1.0e7, T).Amp;
		if (!TestTrue(TEXT("it rises without a jump"), Amp >= Before - 1.0e-6 && Amp - Before < 60.0)) break;
		Before = Amp;
	}
	TestTrue(TEXT("its lip leaves the crest before the top and has landed after"), At(Plan, 1.0e7, 96.0).Age < 0.0 && At(Plan, 1.0e7, 98.5).Age > 0.0 && At(Plan, 1.0e7, 98.5).Age < 1.0 && At(Plan, 1.0e7, 102.0).Age > 1.0);
	PlanetWaves::SetGiant(Top);
	const double With = PlanetWaves::Height(Top.At, 5.0, 6000.0), Without = PlanetWaves::Swell(Top.At, 5.0, 6000.0);
	PlanetWaves::SetGiant(FWave());
	TestTrue(TEXT("what floats is lifted by it"), FMath::Abs(With - Without - Top.Amp) < 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRideTest, "UnrealMCPTest.Waves.Ride", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetRideTest::RunTest(const FString&)
{
	// A boat over a sea of ten metres from trough to crest every ten seconds: the spring alone, then with the rise of the water.
	for (const double Dt : { 1.0 / 30.0, 1.0 / 90.0 })
	{
		double Worst[2] = { 0.0, 0.0 };
		for (int32 With = 0; With < 2; ++With)
		{
			PlanetWaves::FRide Ride;
			double At = 0.0, Speed = 0.0;
			for (double T = 0.0; T < 40.0; T += Dt)
			{
				const double Sea = 500.0 * FMath::Sin(UE_DOUBLE_TWO_PI * T / 10.0);
				const double Rise = Ride.Step(Sea, Dt);
				Speed = FMath::FInterpTo(Speed, (Sea - At) * 3.0 + (With ? Rise : 0.0), Dt, 6.0);
				At += Speed * Dt;
				if (T > 10.0) Worst[With] = FMath::Max(Worst[With], FMath::Abs(Sea - At));
			}
		}
		AddInfo(FString::Printf(TEXT("behind the water: %.0f cm with a spring, %.0f cm carried"), Worst[0], Worst[1]));
		TestTrue(TEXT("carried, the hull stays with the water"), Worst[1] < 35.0 && Worst[1] < 0.35 * Worst[0]);
	}
	PlanetWaves::FRide Ride;
	Ride.Step(0.0, 0.02);
	TestTrue(TEXT("set down elsewhere, no jolt"), FMath::Abs(Ride.Step(900.0, 0.02)) < 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSurgeTest, "UnrealMCPTest.Waves.Surge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetSurgeTest::RunTest(const FString&)
{
	using namespace PlanetSurge;
	FQuake Quake;
	Quake.Source = FVector(1.0e7, 0.0, 0.0);
	Quake.Height = 600.0;
	const FVector Coast(1.0e7, 2.0e6, 0.0);
	const double Reaches = FVector::Dist(Coast, Quake.Source) / Quake.Speed;
	double Low = 0.0, High = 0.0, LowAt = 0.0, HighAt = 0.0, Inland = 0.0, Offshore = 0.0, Last = 0.0, LastLand = 0.0;
	for (double T = 0.0; T < Over + 30.0; T += 0.5)
	{
		const double L = Level(Quake, Coast, Reaches + T, 0.0, 0.0, 1.0);
		if (L < Low) Low = L, LowAt = T;
		if (L > High) High = L, HighAt = T;
		Inland = FMath::Max(Inland, Level(Quake, Coast, Reaches + T, -300.0, 0.0, 1.0, 200.0));
		Offshore = FMath::Max(Offshore, Level(Quake, Coast, Reaches + T, 1.0e5, 1.0, 1.0));
		Last = L;
	}
	AddInfo(FString::Printf(TEXT("at the coast %.0f cm at %.0f s, then %.0f cm at %.0f s; %.0f cm half a kilometre inland, %.0f cm offshore"), Low, LowAt, High, HighAt, Inland, Offshore));
	TestTrue(TEXT("the sea draws back before it comes"), Low < -150.0 && LowAt < HighAt);
	TestTrue(TEXT("it comes to its height"), High > 0.95 * Quake.Height && High < 1.45 * Quake.Height);
	TestTrue(TEXT("it goes back to its level"), FMath::Abs(Last) < 1.0);
	TestTrue(TEXT("it loses height inland"), Inland > 0.0 && Inland < High - 190.0);
	TestTrue(TEXT("a ship at sea hardly feels it"), Offshore < 0.2 * High);
	TestTrue(TEXT("nothing before the quake"), Level(Quake, Coast, Reaches - 1.0, 0.0, 0.0, 1.0) == 0.0);
	TestTrue(TEXT("in, then out"), Flow(Quake, Coast, Reaches + Arrival + 1.5, 0.0, 0.0) > 300.0 && Flow(Quake, Coast, Reaches + 130.0, 0.0, 0.0) < -20.0);
	TestTrue(TEXT("a storm lifts the coast, not the open sea"), Level(FQuake(), Coast, 0.0, 0.0, 0.0, 1.75) > 80.0 && Level(FQuake(), Coast, 0.0, 1.0e5, 1.0, 1.75) < 1.0
		&& Level(FQuake(), Coast, 0.0, 0.0, 0.0, 1.0) == 0.0);

	TestTrue(TEXT("a puddle leaves a car on its wheels, half a metre takes it, and it sinks once full"), Lift(20.0, 0.0) < 0.5 && Lift(50.0, 0.0) > 1.0 && Lift(200.0, 200.0) < 0.9);

	double Mountains = 0, Deep = 0;
	PlanetDetail::ReliefFromRadius(1.0e7, Mountains, Deep);
	FPlanetShape Shape;
	Shape.Init(1337, 1.0e7, Mountains, Deep);
	const FVector Home = FVector(0.3, -0.5, 0.8).GetSafeNormal();
	int32 Many = 0, Large = 0;
	constexpr int32 Hours = 400;
	for (int32 i = 1; i <= Hours; ++i)
	{
		const FQuake E = EventFor(Shape, Home, i), Same = EventFor(Shape, Home, i);
		TestTrue(TEXT("the same seed, the same sea"), E.Height == Same.Height && E.Start == Same.Start);
		if (!E.IsSet()) continue;
		++Many;
		Large += E.Height >= 450.0;
		TestTrue(TEXT("born in deep water, in its own hour"), Shape.Height(E.Source.GetSafeNormal()) < -0.5 * Shape.OceanDepth && E.Start >= i * Slot && E.Start < (i + 1) * Slot);
	}
	AddInfo(FString::Printf(TEXT("%d tsunamis in %d slots of %.0f min, %d of them large"), Many, Hours, Slot / 60.0, Large));
	TestTrue(TEXT("rare, the large ones rarer"), Many < 0.32 * Hours && Large < 0.3 * Many + 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetShorewardTest, "UnrealMCPTest.Waves.Shoreward", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetShorewardTest::RunTest(const FString&)
{
	// R153: every crest goes to the shore, and the water that slides back carries none.
	for (const double Slope : { 0.02, 0.06, 0.15 })
		for (const double Period : { 4.0, 7.0 })
			for (double Depth = 20.0; Depth < 900.0; Depth *= 1.3)
			{
				// Following one phase, half a second later it stands in shallower water.
				const double Was = PlanetSurf::Phase(Depth, Slope, Period, 10.0);
				TestTrue(TEXT("a crest goes to shallower water"), PlanetSurf::Phase(Depth, Slope, Period, 10.5) > Was && PlanetSurf::Phase(Depth * 0.98, Slope, Period, 10.0) < Was);
			}
	int32 Crests = 0, Up = 0, Down = 0;
	double Most = 0.0, Least = 0.0, Before = 0.0;
	const FVector At(1.0e7, 0.0, 0.0);
	for (double T = 0.0; T < 60.0; T += 0.05)
	{
		const double Sheet = PlanetSurge::Swash(At, 0.0, 90.0, 0.07, 6.0, T);
		Most = FMath::Max(Most, Sheet), Least = FMath::Min(Least, Sheet);
		(Sheet > Before ? Up : Down) += 1;
		Before = Sheet;
		// Out from the sand the sheet only thins out: one level, no crest of its own.
		double Last = 1.0e9;
		for (double D = -40.0; D <= 130.0; D += 5.0)
		{
			const double H = PlanetSurge::Swash(At, D, 90.0, 0.07, 6.0, T);
			Crests += H > Last + 1.0e-6;
			Last = H;
		}
	}
	AddInfo(FString::Printf(TEXT("the sheet climbs %.0f cm; %.0f %% of the time it goes up"), Most, 100.0 * Up / (Up + Down)));
	TestTrue(TEXT("a sheet of some decimetres, never below the sea"), Most > 15.0 && Most < 80.0 && Least >= 0.0);
	TestTrue(TEXT("fast up, slow down"), Up < 0.45 * (Up + Down));
	TestTrue(TEXT("no roller in the water that goes back"), Crests == 0);
	return true;
}

#endif
