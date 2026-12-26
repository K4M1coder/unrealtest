#include "Misc/AutomationTest.h"
#include "PlanetTrails.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetTrailsTest, "UnrealMCPTest.Trails.Ring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetTrailsTest::RunTest(const FString&)
{
	FPlanetTrails Trails;
	TestEqual(TEXT("first step marks"), Trails.Add(0, FVector(300000.0, 0.0, 0.0), 15.0, 60.0), 0);
	TestEqual(TEXT("standing still does not"), Trails.Add(0, FVector(300000.0, 20.0, 0.0), 15.0, 60.0), int32(INDEX_NONE));
	TestEqual(TEXT("another source is independent"), Trails.Add(1, FVector(300000.0, 20.0, 0.0), 15.0, 60.0), 1);
	for (int32 i = 1; i <= FPlanetTrails::Count; ++i) Trails.Add(0, FVector(300000.0, i * 100.0, 0.0), 15.0, 60.0);
	TestEqual(TEXT("the ring keeps its size"), Trails.Marks.Num(), FPlanetTrails::Count);
	return true;
}

#endif
