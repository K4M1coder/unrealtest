#include "Misc/AutomationTest.h"
#include "PlanetSky.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCloudFrameTest, "CodexMCPTest.Sky.CloudsStayWhenTheWorldMoves",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetCloudFrameTest::RunTest(const FString&)
{
	FRandomStream Rng(7);
	FTransform Frame = FTransform::Identity;
	double Jump = 0.0, Slide = 0.0, Lean = 0.0;
	for (int32 i = 0; i < 400; ++i)
	{
		// A turn of 3 degrees about the player and 20 km back towards the origin, every ten seconds.
		const FVector Pivot = Rng.GetUnitVector() * 2.0e6;
		const FQuat Turn(FVector(Rng.FRandRange(-1.f, 1.f), Rng.FRandRange(-1.f, 1.f), 0.0).GetSafeNormal(), FMath::DegreesToRadians(3.0));
		const FTransform Motion(Turn, -Turn.RotateVector(Pivot));
		const FVector Cloud = Pivot + Rng.GetUnitVector() * 1.0e6;
		const FVector Before = Frame.TransformPosition(Cloud);
		Frame = PlanetClouds::Carry(Frame, Motion);
		Jump = FMath::Max(Jump, FVector::Dist(Before, Frame.TransformPosition(Motion.TransformPosition(Cloud))));
		for (int32 k = 0; k < 600; ++k)
		{
			const FVector Eye(50000.0 * k / 60.0, 0.0, 0.0), Far = Eye + FVector(1.0e6, 0.0, 0.0);
			const FVector Was = Frame.TransformPosition(Far), Here = Frame.TransformPosition(Eye);
			Frame = PlanetClouds::Settle(Frame, Eye, 1.0 / 60.0);
			Slide = FMath::Max(Slide, FVector::Dist(Was, Frame.TransformPosition(Far)) * 60.0);
			if (!TestTrue(TEXT("the clouds at the viewer do not move"), Here.Equals(Frame.TransformPosition(Eye), 0.1))) return false;
		}
		Lean = FMath::Max(Lean, FMath::RadiansToDegrees(FMath::Acos(Frame.GetRotation().GetUpVector().Z)));
	}
	TestTrue(FString::Printf(TEXT("no cloud leaps when the world moves (%.3f cm)"), Jump), Jump < 1.0);
	TestTrue(FString::Printf(TEXT("settling, a cloud 10 km away drifts under 150 m/s (%.0f cm/s)"), Slide), Slide < 15000.0);
	TestTrue(FString::Printf(TEXT("level again before the next turn (%.2f degrees)"), Lean), Lean < 1.0);
	return true;
}

#endif
