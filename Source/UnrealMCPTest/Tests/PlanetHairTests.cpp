#include "PlanetHair.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHairTest, "UnrealMCPTest.Hair.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetHairTest::RunTest(const FString&)
{
	using namespace PlanetHair;
	const FVector Run(600.0, 0.0, 0.0);
	TestTrue(TEXT("running in still air streams the hair back"), Forces(EMedium::Air, FVector::ZeroVector, Run).AirVelocity.Equals(-Run));
	TestTrue(TEXT("standing hair follows the wind"), Forces(EMedium::Air, FVector(0, 200, 0), FVector::ZeroVector).AirVelocity.Equals(FVector(0, 200, 0)));
	TestTrue(TEXT("a fall does not explode the strands"), Forces(EMedium::Air, FVector::ZeroVector, FVector(0, 0, -9000)).AirVelocity.Size() <= MaxFlow + 1.0);
	TestTrue(TEXT("hair floats under water"), Forces(EMedium::Water, FVector(500, 0, 0), FVector::ZeroVector).Gravity.Z > -100.0);
	TestTrue(TEXT("no wind under water"), Forces(EMedium::Water, FVector(500, 0, 0), FVector::ZeroVector).AirVelocity.IsNearlyZero());
	TestTrue(TEXT("no air in space"), Forces(EMedium::Vacuum, FVector(500, 0, 0), Run).AirDrag == 0.f);
	TestTrue(TEXT("no wind in a cabin"), Forces(EMedium::Cabin, FVector(500, 0, 0), Run).AirVelocity.IsNearlyZero());
	return true;
}

#endif
