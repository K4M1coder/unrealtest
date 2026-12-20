#include "Misc/AutomationTest.h"
#include "PlanetFleet.h"
#include "PlanetRider.h"

#if WITH_DEV_AUTOMATION_TESTS

// Every machine has a seat, and its controls are within the reach of who sits in it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRiderReachTest, "CodexMCPTest.Rider.Reach",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetRiderReachTest::RunTest(const FString&)
{
	for (const EPlanetCraftKind Kind : { EPlanetCraftKind::Boat, EPlanetCraftKind::Plane, EPlanetCraftKind::Hybrid, EPlanetCraftKind::Bicycle,
		EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Helicopter, EPlanetCraftKind::Submarine })
	{
		const PlanetFleet::FMachine* Fit = PlanetFleet::Fit(Kind);
		if (!TestNotNull(FString::Printf(TEXT("machine %d"), int32(Kind)), Fit)) continue;
		TestFalse(FString::Printf(TEXT("machine %d has a seat"), int32(Kind)), Fit->Seat.IsZero());
		for (double Turn = 0.0; Turn < 6.2; Turn += 0.7)
		{
			const PlanetRider::FHold H = PlanetRider::Hold(Kind, Fit->Seat, Turn);
			const double Lean = FMath::DegreesToRadians(H.Lean);
			for (int32 i = 0; i < 2; ++i)
			{
				const double Side = i == 0 ? -1.0 : 1.0;
				const FVector Shoulder = Fit->Seat + FVector(48.0 * FMath::Sin(Lean), 17.0 * Side, 48.0 * FMath::Cos(Lean));
				const FVector Hip = Fit->Seat + FVector(0.0, 10.0 * Side, 0.0);
				const double Arm = FVector::Dist(Shoulder, H.Hands[i]), Leg = FVector::Dist(Hip, H.Feet[i]);
				TestTrue(FString::Printf(TEXT("machine %d hand %d at %.0f cm"), int32(Kind), i, Arm), Arm > 15.0 && Arm < 56.0);
				TestTrue(FString::Printf(TEXT("machine %d foot %d at %.0f cm"), int32(Kind), i, Leg), Leg > 35.0 && Leg < 86.0);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRiderBendTest, "CodexMCPTest.Rider.Bend",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetRiderBendTest::RunTest(const FString&)
{
	const FVector Root(0.0, 0.0, 50.0);
	FVector Goal(30.0, 10.0, 40.0);
	const FVector Elbow = PlanetRider::Bend(Root, 28.0, 25.0, Goal, FVector(10.0, 0.0, 0.0));
	TestEqual(TEXT("upper arm keeps its length"), FVector::Dist(Root, Elbow), 28.0, 0.01);
	TestEqual(TEXT("forearm too"), FVector::Dist(Elbow, Goal), 25.0, 0.01);
	TestTrue(TEXT("the goal is reached"), Goal.Equals(FVector(30.0, 10.0, 40.0), 0.01));
	TestTrue(TEXT("bends towards the pole"), Elbow.Z < 45.0);
	FVector Away(200.0, 0.0, 50.0);
	PlanetRider::Bend(Root, 28.0, 25.0, Away, FVector(10.0, 0.0, 0.0));
	TestTrue(TEXT("too far: as far as it goes"), FMath::IsNearlyEqual(FVector::Dist(Root, Away), 53.0 * 0.985, 0.01));

	PlanetRider::FGlide G;
	TestFalse(TEXT("at rest"), G.IsActive());
	const FTransform Goal2(FQuat::Identity, FVector(0.0, 0.0, -88.0));
	G.Start(FTransform(FQuat::Identity, FVector(150.0, 0.0, -60.0)), Goal2);
	TestTrue(TEXT("starts where it was"), G.At(Goal2).GetLocation().Equals(FVector(150.0, 0.0, -60.0), 0.01));
	G.Time = G.Length * 0.5;
	TestTrue(TEXT("passes over"), G.At(Goal2).GetLocation().Z > -74.0);
	G.Time = G.Length;
	TestTrue(TEXT("ends where it must"), G.At(Goal2).GetLocation().Equals(Goal2.GetLocation(), 0.01) && !G.IsActive());
	return true;
}

#endif
