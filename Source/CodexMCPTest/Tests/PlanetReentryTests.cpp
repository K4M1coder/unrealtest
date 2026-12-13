#include "Misc/AutomationTest.h"
#include "PlanetReentry.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetReentryTest, "CodexMCPTest.Reentry.BurnsWhenFastInThickAir",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetReentryTest::RunTest(const FString&)
{
	TestEqual(TEXT("a sprinting slide burns nothing"), UPlanetReentry::Glow(2200.0, 100.0), 0.f);
	TestEqual(TEXT("nor does any speed in the void"), UPlanetReentry::Glow(6000.0, 200000.0), 0.f);
	TestTrue(TEXT("a full dive into low air is ablaze"), UPlanetReentry::Glow(6000.0, 20000.0) > 0.9f);
	TestTrue(TEXT("faint high up"), UPlanetReentry::Glow(6000.0, 70000.0) < 0.3f);
	TestTrue(TEXT("faster burns brighter"), UPlanetReentry::Glow(5500.0, 30000.0) > UPlanetReentry::Glow(4200.0, 30000.0));
	return true;
}

#endif
