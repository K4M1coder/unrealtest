// Acceptance tests of docs/specs/niveaux-de-detail.md
#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto DetailTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	FVector AtDegrees(double Degrees)
	{
		return FVector(FMath::Sin(FMath::DegreesToRadians(Degrees)), 0.0, FMath::Cos(FMath::DegreesToRadians(Degrees)));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHorizonTest, "CodexMCPTest.Detail.Horizon", DetailTestFlags)
bool FPlanetHorizonTest::RunTest(const FString&)
{
	// Eyes 2 m up on a 3 km planet with 200 m mountains: nothing farther than about 22 degrees shows.
	auto Hidden = [](double Degrees, double Height)
	{
		return PlanetDetail::IsBelowHorizon(AtDegrees(Degrees), 0.02, FVector::UpVector, Height, 20000.0, 300000.0);
	};
	TestFalse(TEXT("the ground underfoot"), Hidden(0.0, 200.0));
	TestFalse(TEXT("a mountain 15 degrees away"), Hidden(15.0, 200.0));
	TestTrue(TEXT("30 degrees away"), Hidden(30.0, 200.0));
	TestTrue(TEXT("the other side"), Hidden(180.0, 200.0));
	TestFalse(TEXT("30 degrees seen from 1 km up"), Hidden(30.0, 100000.0));
	TestFalse(TEXT("a wide patch that reaches into view"),
		PlanetDetail::IsBelowHorizon(AtDegrees(40.0), 0.6, FVector::UpVector, 200.0, 20000.0, 300000.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGovernorTest, "CodexMCPTest.Detail.Governor", DetailTestFlags)
bool FPlanetGovernorTest::RunTest(const FString&)
{
	PlanetDetail::FGovernor Governor;
	for (int32 i = 0; i < 44; ++i) Governor.Update(25.0, 0.025);
	TestTrue(TEXT("one step down after 1 s of slow frames"), FMath::IsNearlyEqual(Governor.Factor, 0.85, 0.001));
	for (int32 i = 0; i < 420; ++i) Governor.Update(12.0, 0.012);
	TestTrue(TEXT("back up after 5 s of fast frames"), FMath::IsNearlyEqual(Governor.Factor, 1.0, 0.001));
	for (int32 i = 0; i < 2000; ++i) Governor.Update(12.0, 0.012);
	TestEqual(TEXT("never above one"), Governor.Factor, 1.0);
	for (int32 i = 0; i < 2000; ++i) Governor.Update(40.0, 0.04);
	TestTrue(TEXT("never below the floor"), FMath::IsNearlyEqual(Governor.Factor, PlanetDetail::FGovernor::MinFactor, 0.001));
	for (int32 i = 0; i < 1000; ++i) Governor.Update(15.0, 0.015);
	TestTrue(TEXT("15 ms is too close to the budget to raise"), FMath::IsNearlyEqual(Governor.Factor, PlanetDetail::FGovernor::MinFactor, 0.001));
	return true;
}

#endif
