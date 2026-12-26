#include "Misc/AutomationTest.h"
#include "PlanetSky.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCloudFrameTest, "UnrealMCPTest.Sky.CloudsStayWhenTheWorldMoves",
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFogTest, "UnrealMCPTest.Sky.FogOnARoundWorld",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetFogTest::RunTest(const FString&)
{
	for (const double Radius : { 1.0e7, 1.737e6 })
	{
		TestEqual(TEXT("in the layer the sky is fogged too"), PlanetFog::Reach({ 200.0, 200.0, Radius }), 0.0);
		const double Horizon = FMath::Sqrt(2.0 * Radius * 10000.0), Reach = PlanetFog::Reach({ 10000.0, 10000.0, Radius });
		TestTrue(TEXT("above it the fog holds to the horizon and stops there"), Reach > Horizon && Reach < 1.5 * Horizon);
		double Last = PlanetFog::Reach({ 5010.0, 5010.0, Radius });
		for (double H = 5020.0; H < 30000.0; H += 10.0)
		{
			const double Next = PlanetFog::Reach({ H, H, Radius });
			if (!TestTrue(TEXT("it comes in without a jump, never short of the horizon"),
				FMath::Abs(Next - Last) < 0.02 * Last && Next > FMath::Sqrt(2.0 * Radius * H))) return false;
			Last = Next;
		}
	}
	TestEqual(TEXT("the moon rises from nothing"), UPlanetSky::MoonShare(0.f), 0.f);
	TestEqual(TEXT("and shines whole ten degrees up"), UPlanetSky::MoonShare(0.18f), 1.f);
	TestEqual(TEXT("a sun on the horizon still lights the ground"), UPlanetSky::SunShareAt(0.f, 200.0, 1.0e7), 1.f);
	TestEqual(TEXT("a set sun does not"), UPlanetSky::SunShareAt(-0.05f, 200.0, 1.0e7), 0.f);
	TestEqual(TEXT("from 5 km up it is still in sight"), UPlanetSky::SunShareAt(-0.05f, 5.0e5, 1.0e7), 1.f);
	TestEqual(TEXT("by day the ambient light is the sky's"), UPlanetSky::AmbientGain(UPlanetSky::NightSky(0.22f, 0.f)), 1.f, 0.001f);
	TestEqual(TEXT("at night it does not lose what the sky lost"), UPlanetSky::AmbientGain(UPlanetSky::NightSky(0.22f, 1.f)) * UPlanetSky::NightSky(0.22f, 1.f).GetLuminance(), 1.f, 0.001f);
	TestTrue(TEXT("by day the sky keeps all its light"), UPlanetSky::NightSky(0.3f, 0.f).Equals(FLinearColor::White));
	TestTrue(TEXT("at night it loses most of it, the blue first"), UPlanetSky::NightSky(0.3f, 1.f).B < UPlanetSky::NightSky(0.3f, 1.f).R && UPlanetSky::NightSky(0.3f, 1.f).R < 0.5f);
	TestEqual(TEXT("no snow: the eye opens to the undergrowth"), UPlanetSky::DarkestMeter(-3.5f, -1.f, 0.f), -3.5f);
	TestEqual(TEXT("a wood without a flake is not taken for a snowy one"), UPlanetSky::DarkestMeter(-3.5f, -1.f, UPlanetSky::SnowShown(0.22f)), -3.5f);
	TestEqual(TEXT("snow on the ground lights the undergrowth"), UPlanetSky::DarkestMeter(-3.5f, -1.f, 0.6f), -1.f);
	TestEqual(TEXT("snow never opens the eye further"), UPlanetSky::DarkestMeter(-0.5f, -1.f, 1.f), -0.5f);
	TestEqual(TEXT("whole near the ground"), PlanetFog::Share({ 200.0, 200.0 }), 1.0);
	TestTrue(TEXT("gone before it is given up"), PlanetFog::Share({ 29900.0, 29900.0 }) < 0.001);
	return true;
}

#endif
