#include "Misc/AutomationTest.h"
#include "PlanetDrift.h"

#if WITH_DEV_AUTOMATION_TESTS

// Dust where it is dry and windy, snow where it lies, spray on the sea shore and nowhere else.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDriftTest, "UnrealMCPTest.Drift.Places", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetDriftTest::RunTest(const FString&)
{
	using namespace PlanetDrift;
	TestTrue(TEXT("a windy desert smokes"), Ground(EPlanetBiome::Desert, 270.0, 0.0).Rate > 60.f);
	TestEqual(TEXT("not in calm air"), Ground(EPlanetBiome::Desert, 60.0, 0.0).Rate, 0.f);
	TestEqual(TEXT("nor under the rain"), Ground(EPlanetBiome::Desert, 270.0, 0.8).Rate, 0.f);
	TestTrue(TEXT("snow blows even while it falls"), Ground(EPlanetBiome::Snow, 270.0, 1.0).Rate > 60.f);
	TestEqual(TEXT("grass holds the ground"), Ground(EPlanetBiome::Grassland, 270.0, 0.0).Rate, 0.f);
	TestTrue(TEXT("more wind, more spray"), Surf(250.0).Rate > Surf(120.0).Rate && Surf(40.0).Rate == 0.f);

	TestTrue(TEXT("a slow swell throws nothing on the rocks"), Burst(Force(10.0), 150.0).Rate == 0.f);
	TestTrue(TEXT("a steep one does, higher the harder"), Burst(Force(40.0), 150.0).Rate > 0.f && Burst(Force(80.0), 150.0).Rise.Z > Burst(Force(40.0), 150.0).Rise.Z);

	FPlanetShape Shape;
	Shape.Init(1337, 1.0e7, 60000.0, 30000.0);
	FRandomStream Rng(11);
	int32 Shores = 0, Wrong = 0;
	for (int32 i = 0; i < 4000; ++i)
	{
		const FVector Dir = Rng.VRand();
		FVector At, Sea;
		if (!FindSurf(Shape, Dir, 9000.0, At, Sea)) continue;
		++Shores;
		const double Depth = Shape.Height(At);
		const FVector Out = (At + Sea * (6000.0 / Shape.Radius)).GetSafeNormal();
		if (FMath::Abs(Depth + 60.0) > 150.0 || Shape.Continent(Out) >= 0.0 || FVector::Dist(At, Dir) * Shape.Radius > 9100.0) ++Wrong;
	}
	TestTrue(FString::Printf(TEXT("%d shores found"), Shores), Shores > 3);
	TestEqual(TEXT("each at the edge of the sea"), Wrong, 0);
	return true;
}

#endif
