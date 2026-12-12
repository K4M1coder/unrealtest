#include "Misc/AutomationTest.h"
#include "PlanetWaves.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWavesTest, "CodexMCPTest.Waves.Surface",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetWavesTest::RunTest(const FString&)
{
	double Highest = 0.0, Spread = 0.0;
	for (int32 i = 0; i < 2000; ++i)
	{
		const FVector P = FVector(300000.0, i * 137.0, i * 71.0);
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
	double Fastest = 0.0;
	for (int32 i = 0; i < 200; ++i)
	{
		const FVector P = FVector(FMath::Sin(i * 1.3), FMath::Cos(i * 0.7), FMath::Sin(i * 0.29 + 1.0)).GetSafeNormal() * 300000.0;
		const FVector V = PlanetWaves::Current(P);
		TestTrue(TEXT("currents run along the sea"), FMath::Abs(FVector::DotProduct(V, P.GetSafeNormal())) < 0.01);
		TestTrue(TEXT("currents stay swimmable"), V.Size() <= PlanetWaves::MaxCurrent + 0.01);
		Fastest = FMath::Max(Fastest, V.Size());
	}
	TestTrue(TEXT("some water actually moves"), Fastest > 60.0);
	return true;
}

#endif
