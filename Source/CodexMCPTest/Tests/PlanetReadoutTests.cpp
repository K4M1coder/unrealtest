#include "Misc/AutomationTest.h"
#include "PlanetReadout.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetReadoutTest, "CodexMCPTest.Readout.TellsTheSurroundings",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetReadoutTest::RunTest(const FString&)
{
	using namespace PlanetReadout;
	const FVector Up = FVector::UpVector, North = FVector::ForwardVector;
	TestEqual(TEXT("ahead is north"), Bearing(FVector(100.0, 0.0, 0.0), Up, North), 0.0, 0.01);
	TestEqual(TEXT("to the right is east"), Bearing(FVector(0.0, 100.0, 0.0), Up, North), 90.0, 0.01);
	TestEqual(TEXT("and left is west"), Bearing(FVector(0.0, -100.0, 50.0), Up, North), 270.0, 0.01);
	TestEqual(TEXT("north west"), FString(Cardinal(315.0)), FString(TEXT("NO")));
	TestEqual(TEXT("north wraps"), FString(Cardinal(350.0)), FString(TEXT("N")));

	TestTrue(TEXT("rain and fog load the air"), AirHumidity(0.5, 1.f, 0.5f) > AirHumidity(0.5, 0.f, 0.f));
	TestTrue(TEXT("never above 100"), AirHumidity(1.0, 1.f, 1.f) <= 100.f);
	TestTrue(TEXT("noon is bright"), Lux(1.0, 0.f, 0.0) > 90000.0);
	TestTrue(TEXT("cloud dims it"), Lux(1.0, 1.f, 0.0) < 40000.0);
	TestTrue(TEXT("night is dark"), Lux(-0.5, 0.f, 0.0) < 1.0);
	TestTrue(TEXT("and so is deep water"), Lux(1.0, 0.f, 4000.0) < Lux(1.0, 0.f, 0.0) * 0.02);

	FData Data;
	Data.Velocity = FVector(0.0, 500.0, 0.0);
	Data.Wind = FVector(-200.0, 0.0, 0.0);
	Data.Rain = 0.5f;
	Data.Ground = TEXT("mouillé");
	const FString Text = Format(Data);
	TestTrue(TEXT("speed and heading"), Text.Contains(TEXT("18 km/h vers E (90°)")));
	TestTrue(TEXT("wind"), Text.Contains(TEXT("7 km/h vers S (180°)")));
	TestTrue(TEXT("rain with its strength"), Text.Contains(TEXT("Pluie 50 %")));
	TestTrue(TEXT("state of the ground"), Text.Contains(TEXT("mouillé")));
	TestTrue(TEXT("no current on dry land"), !Text.Contains(TEXT("Courant")));
	Data.TemperatureC = -0.3;
	TestTrue(TEXT("no minus zero"), Format(Data).Contains(TEXT("Température 0 °C")));
	return true;
}

#endif
