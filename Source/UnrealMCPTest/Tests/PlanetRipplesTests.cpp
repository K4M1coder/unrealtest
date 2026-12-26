#include "Misc/AutomationTest.h"
#include "PlanetRipples.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRipplesTest, "UnrealMCPTest.Water.Ripples",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetRipplesTest::RunTest(const FString&)
{
	FPlanetRipples R;
	const FVector Here(1.0e7, 0.0, 0.0);
	TestFalse(TEXT("above the water: nothing"), R.Touch(1, Here, 200.0, 90.0, 0.0, 500.0, 1.0));
	TestTrue(TEXT("breaking the surface splashes"), R.Touch(1, Here, 40.0, 90.0, 0.0, 600.0, 1.1));
	const float Splash = R.Rings[0].Strength;
	TestFalse(TEXT("still: not at once again"), R.Touch(1, Here, 20.0, 90.0, 0.0, 0.0, 1.2));
	TestTrue(TEXT("still: a small one now and then"), R.Touch(1, Here, 20.0, 90.0, 0.0, 0.0, 3.0));
	TestTrue(TEXT("a dive makes a bigger ring than floating"), Splash > R.Rings[1].Strength * 2.f);
	TestTrue(TEXT("moving leaves a ring behind"), R.Touch(1, Here + FVector(0.0, 120.0, 0.0), 20.0, 90.0, 250.0, 0.0, 3.4));
	TestFalse(TEXT("deep under: nothing"), R.Touch(1, Here + FVector(0.0, 500.0, 0.0), -400.0, 90.0, 250.0, 0.0, 5.0));

	// The material gets both numbers back out of one.
	const float W = FPlanetRipples::Pack(R.Rings[2], 5.4);
	const float Strength = FMath::FloorToFloat(W / 10.f) * 0.5f;
	TestEqual(TEXT("strength"), Strength, FMath::RoundToFloat(R.Rings[2].Strength * 2.f) * 0.5f);
	TestEqual(TEXT("age"), W - FMath::FloorToFloat(W / 10.f) * 10.f, 2.f, 0.01f);
	TestEqual(TEXT("dead rings are not drawn"), FPlanetRipples::Pack(R.Rings[0], 60.0), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWakeTest, "UnrealMCPTest.Water.Wake",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetWakeTest::RunTest(const FString&)
{
	FPlanetWake W;
	auto At = [](double X) { return FVector(1.0e7, X, 0.0); };
	W.Step(At(0.0), 50.0, 0.0);
	TestEqual(TEXT("drifting: nothing"), W.Points.Num(), 0);
	// Twenty seconds at 13 m/s, 60 images per second.
	double Time = 0.0;
	for (int32 i = 0; i < 1200; ++i)
	{
		Time = i / 60.0;
		W.Step(At(1300.0 * Time), 1300.0, Time);
		W.Age(Time);
	}
	TestEqual(TEXT("it starts at the stern"), W.Points[0].Local.Y, 1300.0 * Time, 0.01);
	const double Long = W.Points[0].Local.Y - W.Points.Last().Local.Y;
	TestTrue(TEXT("as long as it lives, no more"), Long > 1300.0 * 9.0 && Long < 1300.0 * 11.5);
	TestTrue(TEXT("one line, open at its end"), W.Points[W.Points.Num() - 2].bJoined && !W.Points.Last().bJoined);
	W.Leave();
	W.Step(At(50000.0), 1300.0, Time + 0.1);
	W.Step(At(50020.0), 1300.0, Time + 0.2);
	const int32 Old = W.Points.IndexOfByPredicate([](const FPlanetWake::FPoint& P) { return P.Local.Y < 40000.0; });
	TestTrue(TEXT("out of the water and back: two lines"), Old > 0 && !W.Points[Old - 1].bJoined);

	const float Told = FPlanetWake::Pack({ At(0.0), 1.0, 0.5f, true }, 3.5);
	TestEqual(TEXT("power"), FMath::FloorToFloat(Told / 100.f), 50.f);
	TestEqual(TEXT("age"), Told - 5000.f, 2.5f, 0.01f);
	TestTrue(TEXT("an open end is negative"), FPlanetWake::Pack({ At(0.0), 1.0, 0.5f, false }, 3.5) < 0.f);

	W.HalfLength = 200.0;
	W.Speed = 250.0;
	TestEqual(TEXT("slow: Kelvin's angle"), FMath::RadiansToDegrees(FMath::Atan(W.Opening())), 19.5, 0.1);
	W.Speed = 1300.0;
	TestTrue(TEXT("fast: narrower"), W.Opening() < 0.2);
	W.Age(Time + 60.0);
	TestEqual(TEXT("then nothing"), W.Points.Num(), 0);
	return true;
}

#endif
