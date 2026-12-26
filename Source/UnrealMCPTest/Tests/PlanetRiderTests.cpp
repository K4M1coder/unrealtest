#include "Misc/AutomationTest.h"
#include "PlanetFleet.h"
#include "PlanetRider.h"

#if WITH_DEV_AUTOMATION_TESTS

// Every machine has a seat, and its controls are within the reach of who sits in it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRiderReachTest, "UnrealMCPTest.Rider.Reach",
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRiderBendTest, "UnrealMCPTest.Rider.Bend",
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

// In and out of every machine: no jump, one foot on the ground at a time, the leg long enough (T060).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetRiderStepTest, "UnrealMCPTest.Rider.Step",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetRiderStepTest::RunTest(const FString&)
{
	using namespace PlanetRider;
	for (const EPlanetCraftKind Kind : { EPlanetCraftKind::Boat, EPlanetCraftKind::Plane, EPlanetCraftKind::Hybrid, EPlanetCraftKind::Bicycle,
		EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Helicopter })
	{
		const FVector Seat = PlanetFleet::Fit(Kind)->Seat;
		const FWayIn Way = WayIn(Kind);
		const FStance Sat = Seated(Hold(Kind, Seat, 0.0), Seat), Stand = Upright(FVector(Seat.X - 12.0, -Way.Aside, 93.0), 93.0);
		const FStance First = PlanetRider::Step(Stand, Sat, Way, 0.0), Last = PlanetRider::Step(Stand, Sat, Way, 1.0);
		const FString Name = FString::Printf(TEXT("machine %d"), int32(Kind));
		TestTrue(Name + TEXT(" starts standing"), First.Pelvis.Equals(Stand.Pelvis, 0.01) && First.Feet[0].Equals(Stand.Feet[0], 0.01) && First.Hands[1].Equals(Stand.Hands[1], 0.01));
		TestTrue(Name + TEXT(" ends seated"), Last.Pelvis.Equals(Sat.Pelvis, 0.01) && Last.Feet[1].Equals(Sat.Feet[1], 0.01) && Last.Hands[0].Equals(Sat.Hands[0], 0.01) && FMath::IsNearlyEqual(Last.Lean, Sat.Lean, 0.01));
		const int32 Count = FMath::RoundToInt32(Way.Length * 60.0);
		double Fastest = 0.0, Airborne = 0.0;
		FStance Was = First;
		for (int32 i = 1; i <= Count; ++i)
		{
			const FStance Now = PlanetRider::Step(Stand, Sat, Way, double(i) / Count);
			double Moves[2];
			for (int32 k = 0; k < 2; ++k)
			{
				Moves[k] = FVector::Dist(Now.Feet[k], Was.Feet[k]);
				Fastest = FMath::Max(Fastest, FMath::Max(Moves[k], FVector::Dist(Now.Hands[k], Was.Hands[k])));
			}
			Fastest = FMath::Max(Fastest, FVector::Dist(Now.Pelvis, Was.Pelvis));
			if (Moves[0] > 0.8 && Moves[1] > 0.8) Airborne += 1.0 / 60.0;
			Was = Now;
		}
		TestTrue(FString::Printf(TEXT("%s: no more than %.1f cm a frame"), *Name, Fastest), Fastest < 15.0);
		TestTrue(FString::Printf(TEXT("%s: %.2f s without a foot down"), *Name, Airborne), Airborne < 0.12);
	}

	// Round the car to its door on the left.
	const FBox2D Body(FVector2D(-250.0, -126.0), FVector2D(250.0, 126.0));
	const FVector2D Door(-34.0, -128.0);
	TestTrue(TEXT("same side: straight"), Route(FVector2D(100.0, -300.0), Door, Body).Equals(Door, 0.01));
	FVector2D At(20.0, 300.0);
	double Walked = 0.0;
	for (int32 i = 0; i < 400 && FVector2D::Distance(At, Door) > 5.0; ++i)
	{
		const FVector2D To = Route(At, Door, Body);
		At += (To - At).GetSafeNormal() * 4.0;
		Walked += 4.0;
		TestTrue(TEXT("never through it"), !(At.X > -235.0 && At.X < 235.0 && At.Y > -111.0 && At.Y < 111.0));
	}
	TestTrue(FString::Printf(TEXT("from the other side: there after %.0f cm"), Walked), FVector2D::Distance(At, Door) <= 5.0 && Walked < 1100.0);
	return true;
}

#endif
