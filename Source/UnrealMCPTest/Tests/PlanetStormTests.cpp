#include "PlanetStorm.h"
#include "PlanetAmbience.h"
#include "PlanetWaves.h"
#include "PlanetWeather.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// G28: gusts that come and go, a storm that blows, and no jump from one picture to the next.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGustTest, "UnrealMCPTest.Planet.Gusts", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetGustTest::RunTest(const FString&)
{
	using namespace PlanetStorm;
	double Calm = 0.0, Most = 0.0, Storm = 0.0, StormMost = 0.0, Jump = 0.0;
	int32 Gusts = 0;
	bool bUp = false;
	const int32 Steps = 60 * 600;
	FVector Was = Wind(0.0, 1.0);
	for (int32 i = 1; i <= Steps; ++i)
	{
		const double T = i / 60.0;
		const double Fair = Wind(T, 0.0).Size();
		const FVector Now = Wind(T, 1.0);
		Calm += Fair / Steps; Most = FMath::Max(Most, Fair);
		Storm += Now.Size() / Steps; StormMost = FMath::Max(StormMost, Now.Size());
		Jump = FMath::Max(Jump, (Now - Was).Size());
		Was = Now;
		const double G = Gust(T);
		if (!bUp && G > 0.7) { bUp = true; ++Gusts; }
		if (G < 0.3) bUp = false;
	}
	AddInfo(FString::Printf(TEXT("fair %.1f m/s, gusts %.1f; storm %.1f, gusts %.1f; %d gusts in ten minutes, most change in a picture %.0f cm/s"), Calm / 100.0, Most / 100.0, Storm / 100.0, StormMost / 100.0, Gusts, Jump));
	TestTrue(TEXT("a breeze"), Calm > 100.0 && Calm < 500.0 && Most < 1000.0);
	TestTrue(TEXT("a gale"), Storm > 1000.0 && StormMost > 1900.0 && StormMost < 3600.0);
	TestTrue(TEXT("several gusts, not all the time"), Gusts >= 10 && Gusts <= 80);
	TestTrue(TEXT("no jump"), Jump < 60.0);
	return true;
}

// R150: never more than three flashes in any second, over an hour in the thick of the storm; thunder follows by the distance.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetLightningTest, "UnrealMCPTest.Planet.Lightning", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetLightningTest::RunTest(const FString&)
{
	using namespace PlanetStorm;
	FClock Clock(3);
	FLimiter Limiter;
	TArray<double> Pulses;
	int32 Count = 0, Ground = 0, Close = 0;
	FFlash F;
	for (double T = 0.0; T < 3600.0; T += 1.0 / 60.0)
	{
		// Something else flashes at the same time, as an explosion would.
		if (FMath::Fmod(T, 5.0) < 1.0 / 60.0) for (int32 i = Limiter.Grant(T, 3, 0.39); i > 0; --i) Pulses.Add(T + (i - 1) * StrokeGap);
		if (!Clock.Step(T, 1.0, F)) continue;
		++Count; Ground += F.bGround; Close += F.Off.Size() < 30000.0;
		TestTrue(TEXT("never on the player"), F.Off.Size() > 4000.0);
		for (int32 i = Limiter.Grant(T, F.Strokes, F.Strokes * StrokeGap); i > 0; --i) Pulses.Add(T + (i - 1) * StrokeGap);
	}
	Pulses.Sort();
	int32 Worst = 0;
	for (int32 i = 0; i < Pulses.Num(); ++i)
	{
		int32 In = 0;
		for (int32 j = i; j < Pulses.Num() && Pulses[j] < Pulses[i] + 1.0; ++j) ++In;
		Worst = FMath::Max(Worst, In);
	}
	AddInfo(FString::Printf(TEXT("%d flashes an hour, %d to the ground, %d within 300 m; at most %d in a second"), Count, Ground, Close, Worst));
	TestTrue(TEXT("a storm"), Count > 300 && Count < 800);
	TestTrue(TEXT("some strike the ground, a few near"), Ground > Count / 4 && Ground < Count * 6 / 10 && Close > 5);
	TestTrue(TEXT("three in a second at most"), Worst <= 3);
	FClock Fair(3);
	bool bAny = false;
	for (double T = 0.0; T < 600.0; T += 0.1) bAny |= Fair.Step(T, 0.1, F);
	TestFalse(TEXT("no lightning from a plain shower"), bAny);

	TestTrue(TEXT("a kilometre is three seconds"), FMath::IsNearlyEqual(ThunderAfter(100000.0), 2.9, 0.05));
	TestTrue(TEXT("louder when near"), Nearness(5000.0) > 0.8 && Nearness(5000.0) > 2.0 * Nearness(100000.0) && Nearness(500000.0) > 0.02 && Nearness(1.3e6) == 0.0);
	TestTrue(TEXT("dark again within a second"), Light(0.0, 3) > 0.9 && Light(0.9, 3) == 0.0);

	TArray<FSegment> Parts;
	Bolt(11, FVector(9000.0, 0.0, 66000.0), FVector::ZeroVector, Parts);
	bool bFoot = false;
	int32 Thin = 0;
	for (const FSegment& S : Parts) { bFoot |= S.B.IsNearlyZero(1.0); Thin += S.Width < 0.5f; }
	TestTrue(FString::Printf(TEXT("it reaches the ground with branches: %d parts, %d of them thin"), Parts.Num(), Thin), bFoot && Thin > 15 && Parts.Num() < 2500);

	// The sound: silent until it comes, then the near one cracks and the far one only rumbles.
	auto Hear = [](float Near, double After, TArray<float>& Out)
	{
		PlanetAmbience::FDsp Dsp;
		Dsp.Clap(float(After), Near);
		Out.SetNumZeroed(48000 * 6);
		Dsp.Generate(Out.GetData(), Out.Num());
	};
	auto Loud = [](const TArray<float>& S, double A, double B) { double Sum = 0.0; int32 N = 0; for (int32 i = int32(A * 48000); i < int32(B * 48000); ++i, ++N) Sum += double(S[i]) * S[i]; return FMath::Sqrt(Sum / N); };
	TArray<float> NearBy, FarOff;
	Hear(1.f, 0.5, NearBy);
	Hear(0.1f, 2.0, FarOff);
	AddInfo(FString::Printf(TEXT("near: %.4f before, %.3f as it cracks, %.3f three seconds later; far: %.4f before, %.3f after"), Loud(NearBy, 0.1, 0.45), Loud(NearBy, 0.5, 0.8), Loud(NearBy, 3.5, 4.0), Loud(FarOff, 0.5, 1.9), Loud(FarOff, 2.5, 4.0)));
	TestTrue(TEXT("not before its time"), Loud(NearBy, 0.1, 0.45) < 0.01 && Loud(FarOff, 0.5, 1.9) < 0.01);
	TestTrue(TEXT("the near one cracks"), Loud(NearBy, 0.5, 0.8) > 0.25 && Loud(NearBy, 0.5, 0.8) > 1.5 * Loud(NearBy, 3.5, 4.0));
	TestTrue(TEXT("the far one rumbles"), Loud(FarOff, 2.5, 4.0) > 0.01 && Loud(FarOff, 2.5, 4.0) < 0.5 * Loud(NearBy, 0.5, 0.8));
	return true;
}

// Storms come with the heavy fronts, not with every shower, and never out of a clear sky.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetStormWeatherTest, "UnrealMCPTest.Planet.StormWeather", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetStormWeatherTest::RunTest(const FString&)
{
	FPlanetClimate Mild;
	Mild.TemperatureC = 17.f;
	Mild.Moisture = 0.65f;
	int32 Rainy = 0, Stormy = 0, Dry = 0, All = 0;
	for (int32 i = 0; i < 4000; ++i)
	{
		const FVector Dir = FVector(FMath::Sin(i * 1.7), FMath::Cos(i * 2.3), FMath::Sin(i * 0.37)).GetSafeNormal();
		const PlanetWeather::FState S = PlanetWeather::At(4, i * 13.0, Dir, Mild, EPlanetBiome::Grassland);
		++All; Rainy += S.Rain > 0.3f; Stormy += S.Storm > 0.3f; Dry += S.Storm > 0.05f && S.Rain < 0.2f;
	}
	AddInfo(FString::Printf(TEXT("rain %.0f %% of the time, storm %.1f %%"), 100.0 * Rainy / All, 100.0 * Stormy / All));
	TestTrue(TEXT("storms now and then"), Stormy > All / 100 && Stormy < Rainy * 6 / 10);
	TestEqual(TEXT("none without rain"), Dry, 0);
	return true;
}

#endif
