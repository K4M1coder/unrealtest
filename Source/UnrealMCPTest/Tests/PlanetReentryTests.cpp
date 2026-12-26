#include "Misc/AutomationTest.h"
#include "PlanetReentry.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetReentryTest, "UnrealMCPTest.Reentry.BurnsWhenFastInThickAir",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetReentryTest::RunTest(const FString&)
{
	TestEqual(TEXT("a sprinting slide burns nothing"), UPlanetReentry::Glow(2200.0, 100.0), 0.f);
	TestEqual(TEXT("nor does any speed in the void"), UPlanetReentry::Glow(6000.0, 200000.0), 0.f);
	TestTrue(TEXT("a full dive into low air is ablaze"), UPlanetReentry::Glow(6000.0, 20000.0) > 0.9f);
	TestTrue(TEXT("a skydiver at full fall glows"), UPlanetReentry::Glow(4000.0, 10000.0) > 0.2f);
	TestTrue(TEXT("thin air heats less"), UPlanetReentry::Glow(4000.0, 80000.0) < UPlanetReentry::Glow(4000.0, 10000.0));
	TestTrue(TEXT("faster burns brighter"), UPlanetReentry::Glow(4500.0, 30000.0) > UPlanetReentry::Glow(3500.0, 30000.0));

	// An aeroplane flying level in thick air, however fast, is not entering anything.
	UPlanetReentry::FEntry Entry;
	TestFalse(TEXT("level flight"), UPlanetReentry::StepEntry(Entry, 20000.0, 0.0, false, 0.1));
	TestFalse(TEXT("a dive from inside the air"), UPlanetReentry::StepEntry(Entry, 20000.0, 4000.0, false, 0.1));
	UPlanetReentry::StepEntry(Entry, 70000.0, 100.0, false, 0.1);
	TestTrue(TEXT("back from space: entering"), UPlanetReentry::StepEntry(Entry, 30000.0, 4000.0, false, 0.1));
	TestTrue(TEXT("a moment level: still entering"), UPlanetReentry::StepEntry(Entry, 20000.0, 0.0, false, 1.0));
	TestTrue(TEXT("diving again"), UPlanetReentry::StepEntry(Entry, 18000.0, 3000.0, false, 0.1));
	UPlanetReentry::StepEntry(Entry, 18000.0, 0.0, false, 1.5);
	TestFalse(TEXT("two seconds without going down ends it"), UPlanetReentry::StepEntry(Entry, 18000.0, 0.0, false, 0.8));
	UPlanetReentry::StepEntry(Entry, 70000.0, 100.0, false, 0.1);
	TestFalse(TEXT("landing ends it"), UPlanetReentry::StepEntry(Entry, 500.0, 2000.0, true, 0.1));
	return true;
}

#endif
