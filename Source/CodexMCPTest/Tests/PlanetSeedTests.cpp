#include "Misc/AutomationTest.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSeedTest, "CodexMCPTest.Seed.OneSeedOneWorld",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSeedTest::RunTest(const FString&)
{
	TestEqual(TEXT("the map's seed by default"), FPlanetShape::ChooseSeed(1337, TEXT("-game"), nullptr), 1337);
	TestEqual(TEXT("the command line wins over the map"), FPlanetShape::ChooseSeed(1337, TEXT("-game -PlanetSeed=42"), nullptr), 42);
	TestEqual(TEXT("the launch menu wins over both"), FPlanetShape::ChooseSeed(1337, TEXT("-PlanetSeed=42"), TEXT("7")), 7);
	TestEqual(TEXT("a word is not a seed"), FPlanetShape::ChooseSeed(1337, TEXT(""), TEXT("abc")), 1337);

	FPlanetShape A, B, C;
	A.Init(42, 300000.0, 45000.0, 20000.0);
	B.Init(42, 300000.0, 45000.0, 20000.0);
	C.Init(43, 300000.0, 45000.0, 20000.0);
	const FVector Dir = FVector(0.3, -0.5, 0.8).GetSafeNormal();
	TestEqual(TEXT("same seed, same ground"), A.Height(Dir), B.Height(Dir));
	TestEqual(TEXT("same seed, same start"), A.FindSpawnDirection(), B.FindSpawnDirection());
	TestTrue(TEXT("another seed, another world"), !A.FindSpawnDirection().Equals(C.FindSpawnDirection()));
	for (const int32 Seed : { 1, 42, 999999 })
	{
		FPlanetShape Shape;
		Shape.Init(Seed, 300000.0, 45000.0, 20000.0);
		TestTrue(TEXT("every seed starts on dry land"), Shape.Height(Shape.FindSpawnDirection()) > 0.0);
	}
	return true;
}

#endif
