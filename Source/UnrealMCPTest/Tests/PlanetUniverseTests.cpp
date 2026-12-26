#include "Misc/AutomationTest.h"
#include "PlanetUniverse.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetUniverseTest, "UnrealMCPTest.Universe.KeepsPrecisionFarFromTheCentre",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetUniverseTest::RunTest(const FString&)
{
	// A galaxy away: 4 000 sectors is 400 billion km.
	FUniversePosition Far;
	Far.Sector = FInt64Vector(4000, -4000, 0);
	const FUniversePosition Step = Far.Moved(FVector(0.01, -0.01, 0.0));
	TestTrue(TEXT("a tenth of a millimetre survives"), Far.To(Step).Equals(FVector(0.01, -0.01, 0.0), 0.003));

	const FUniversePosition Over = Far.Moved(FVector(2.5 * FUniversePosition::SectorSize, -1.0, 0.0));
	TestEqual(TEXT("whole sectors are counted"), Over.Sector.X, int64(4002));
	TestEqual(TEXT("downwards too"), Over.Sector.Y, int64(-4001));
	TestTrue(TEXT("local stays inside"), Over.Local.X >= 0.0 && Over.Local.Y >= 0.0 && Over.Local.Y < FUniversePosition::SectorSize);
	TestTrue(TEXT("and the way there is kept"), Far.To(Over).Equals(FVector(2.5 * FUniversePosition::SectorSize, -1.0, 0.0), 0.01));

	TestEqual(TEXT("near the origin nothing moves"), PlanetRebaseShift(FVector(1000.0, 0.0, 0.0), 200000.0), FVector::ZeroVector);
	const FVector Pivot(0.0, 150000.0, 250000.0);
	TestEqual(TEXT("far from it, the pivot comes back"), Pivot + PlanetRebaseShift(Pivot, 200000.0), FVector::ZeroVector);
	return true;
}

#endif
