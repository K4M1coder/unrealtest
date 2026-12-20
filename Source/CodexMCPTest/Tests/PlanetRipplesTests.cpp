#include "Misc/AutomationTest.h"
#include "PlanetRipples.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRipplesTest, "CodexMCPTest.Water.Ripples",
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

#endif
