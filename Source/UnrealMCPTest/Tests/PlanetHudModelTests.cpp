// What the HUD shows and when (docs/specs/affichage.md).
#include "PlanetHudModel.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHudFiguresTest, "UnrealMCPTest.Hud.Figures", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHudFiguresTest::RunTest(const FString&)
{
	using namespace PlanetHudModel;
	const TCHAR* Gap = TEXT("\u00a0");
	TestEqual(TEXT("thousands"), Number(1234567.0), FString::Printf(TEXT("1%s234%s567"), Gap, Gap));
	TestEqual(TEXT("comma"), Number(3.44, 1), FString(TEXT("3,4")));
	TestEqual(TEXT("no minus zero"), Number(-0.2), FString(TEXT("0")));
	TestEqual(TEXT("below the sea level"), Number(-1500.0), FString::Printf(TEXT("-1%s500"), Gap));
	FString Figure, Unit;
	Speed(1000.0, Figure, Unit);
	TestEqual(TEXT("10 m/s"), Figure + Unit, FString(TEXT("36km/h")));
	Speed(250000.0, Figure, Unit);
	TestEqual(TEXT("2.5 km/s"), Figure + Unit, FString(TEXT("2,5km/s")));
	TestEqual(TEXT("height"), Height(41200.0, 0.0), FString::Printf(TEXT("412%sm"), Gap));
	TestEqual(TEXT("high"), Height(1240000.0, 0.0), FString::Printf(TEXT("12,4%skm"), Gap));
	TestEqual(TEXT("depth"), Height(-700.0, 700.0), FString::Printf(TEXT("profondeur 7%sm"), Gap));
	TestTrue(TEXT("level: nothing said"), Climb(100.0).IsEmpty());
	TestEqual(TEXT("falling"), Climb(-2500.0), FString::Printf(TEXT("descend 25%sm/s"), Gap));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHudFadeTest, "UnrealMCPTest.Hud.Fade", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHudFadeTest::RunTest(const FString&)
{
	using namespace PlanetHudModel;
	constexpr float Dt = 1.f / 60.f;
	FGauge Air;
	auto Run = [&](float Share, bool bWanted, float Seconds) { for (float T = 0.f; T < Seconds; T += Dt) Air.Step(Share, bWanted, 0.25f, Dt); };
	Run(1.f, false, 1.f);
	TestEqual(TEXT("not there when full"), Air.Opacity, 0.f);
	Run(0.8f, true, 0.5f);
	TestTrue(TEXT("there at once under water"), Air.Opacity == 1.f && !Air.bLow);
	Run(0.2f, true, 0.1f);
	TestTrue(TEXT("warns when low"), Air.bLow);
	Run(1.f, false, 1.f);
	TestEqual(TEXT("lingers"), Air.Opacity, 1.f);
	Run(1.f, false, 1.5f);
	TestEqual(TEXT("then goes"), Air.Opacity, 0.f);

	FHelp Help;
	auto Wait = [&](uint64 Where, float Seconds) { for (float T = 0.f; T < Seconds; T += Dt) Help.Step(Where, Dt); };
	for (int32 Frame = 0; Frame < 2000; ++Frame) Help.Step(1, 0.f);
	TestEqual(TEXT("waits while the menu is open"), Help.Opacity, 0.f);
	Wait(1, 2.f);
	TestEqual(TEXT("shown on arrival"), Help.Opacity, 1.f);
	Wait(1, 20.f);
	TestEqual(TEXT("gone by itself"), Help.Opacity, 0.f);
	Wait(2, 1.f);
	TestEqual(TEXT("another place: shown"), Help.Opacity, 1.f);
	Wait(1, 30.f);
	Wait(2, 30.f);
	Wait(1, 1.f);
	TestEqual(TEXT("a place known by now: not again"), Help.Opacity, 0.f);
	Help.Toggle();
	Wait(1, 60.f);
	TestEqual(TEXT("asked for: stays"), Help.Opacity, 1.f);
	Help.Toggle();
	Wait(1, 1.f);
	TestEqual(TEXT("and goes when asked"), Help.Opacity, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHudMarkTest, "UnrealMCPTest.Hud.RingAroundWhatIsAimed", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHudMarkTest::RunTest(const FString&)
{
	using namespace PlanetHudModel;
	TestTrue(TEXT("a star is a point: the ring is still seen"), RingShare(0.0, 90.0, 16.0 / 9.0) >= 0.018);
	// 90 degrees across at 16:9: something 10 degrees from middle to edge covers 0.1567 of the height.
	TestTrue(TEXT("the ring goes round a moon"), RingShare(FMath::DegreesToRadians(10.0), 90.0, 16.0 / 9.0) > 0.1567);
	TestEqual(TEXT("a planet that fills the view has no ring"), RingShare(FMath::DegreesToRadians(40.0), 90.0, 16.0 / 9.0), 0.0);
	FMark Mark;
	Mark.Step(3, true, 0.02f, 0.016f);
	const float Wide = Mark.Radius;
	for (int32 i = 0; i < 60; ++i) Mark.Step(3, true, 0.02f, 0.016f);
	TestTrue(TEXT("it closes on what it holds"), Wide > 0.05f && Mark.Radius < 0.021f && Mark.Opacity == 1.f);
	Mark.Step(4, true, 0.02f, 0.016f);
	TestTrue(TEXT("and opens again for another"), Mark.Radius > 0.05f);
	for (int32 i = 0; i < 60; ++i) Mark.Step(INDEX_NONE, false, 0.f, 0.016f);
	TestEqual(TEXT("nothing aimed, no ring"), Mark.Opacity, 0.f);
	return true;
}

#endif
