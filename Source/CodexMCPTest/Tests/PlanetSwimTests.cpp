// Acceptance tests of docs/specs/nage.md
#include "Misc/AutomationTest.h"
#include "PlanetSwim.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto SwimTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	PlanetSwim::FState Hold(PlanetSwim::FState State, const PlanetSwim::FInput& In, double Seconds)
	{
		for (double T = 0.0; T < Seconds; T += 0.05) State = PlanetSwim::Step(State, In, 0.05);
		return State;
	}

	PlanetSwim::FInput Moving(double Forward, double Vertical = 0.0)
	{
		PlanetSwim::FInput In;
		In.Velocity = FVector(Forward, 0.0, Vertical);
		return In;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimGaitTest, "CodexMCPTest.Swim.GaitAndHysteresis", SwimTestFlags)
bool FPlanetSwimGaitTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	TestFalse(TEXT("60 cm/s does not start a stroke"), Step(FState(), Moving(60.0), 0.05).bStroking);
	const FState Going = Step(FState(), Moving(100.0), 0.05);
	TestTrue(TEXT("100 cm/s does"), Going.bStroking);
	TestTrue(TEXT("and 60 keeps it"), Step(Going, Moving(60.0), 0.05).bStroking);
	TestFalse(TEXT("riding the swell up and down is not swimming"), Step(FState(), Moving(0.0, 110.0), 0.05).bStroking);
	FInput Diving = Moving(0.0, -110.0);
	Diving.bHeadUnder = true;
	TestTrue(TEXT("going down under water is"), Step(FState(), Diving, 0.05).bStroking);
	TestFalse(TEXT("30 stops it"), Step(Going, Moving(30.0), 0.05).bStroking);
	TestTrue(TEXT("the gait builds up progressively"), Step(FState(), Moving(260.0), 0.05).Gait < 0.5);
	TestTrue(TEXT("cruising"), FMath::IsNearlyEqual(Hold(FState(), Moving(260.0), 3.0).Gait, 1.0, 0.02));
	TestTrue(TEXT("sprinting"), FMath::IsNearlyEqual(Hold(FState(), Moving(420.0), 3.0).Gait, 2.0, 0.02));
	TestTrue(TEXT("treading again"), Hold(Hold(FState(), Moving(420.0), 3.0), Moving(0.0), 3.0).Gait < 0.02);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimBodyTest, "CodexMCPTest.Swim.PitchRollAndSwell", SwimTestFlags)
bool FPlanetSwimBodyTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	TestTrue(TEXT("a straight dive is head first"), Hold(FState(), Moving(0.0, -250.0), 3.0).Pitch < -85.0);
	TestTrue(TEXT("a level stroke stays level"), FMath::IsNearlyZero(Hold(FState(), Moving(250.0), 3.0).Pitch, 0.5));

	// Another local up, as on the far side of the planet.
	FInput Side = Moving(0.0);
	Side.Up = FVector::ForwardVector;
	Side.Velocity = FVector(-250.0, 0.0, 0.0);
	TestTrue(TEXT("down is measured against the local up"), Hold(FState(), Side, 3.0).Pitch < -85.0);

	TestTrue(TEXT("bobbing at the surface does not tip the body"),
		FMath::IsNearlyZero(Hold(FState(), Moving(250.0, 60.0), 3.0).Pitch, 0.5));
	FInput Under = Moving(250.0, 60.0);
	Under.bHeadUnder = true;
	TestTrue(TEXT("under water the same motion does"), Hold(FState(), Under, 3.0).Pitch > 10.0);

	FInput Turning = Moving(250.0);
	Turning.TurnRate = 60.0;
	const double Lean = Hold(FState(), Turning, 3.0).Roll;
	TestTrue(TEXT("leans into a right turn"), Lean > 5.0 && Lean <= MaxRoll);
	Turning.TurnRate = 1000.0;
	TestTrue(TEXT("never past the limit"), Hold(FState(), Turning, 3.0).Roll <= MaxRoll);

	FInput Swell = Moving(0.0);
	Swell.SlopeForward = 0.2;
	Swell.SlopeRight = -0.1;
	const FState Riding = Hold(FState(), Swell, 3.0);
	TestTrue(TEXT("rides the swell"), FMath::IsNearlyEqual(Riding.SurfacePitch, 11.3, 0.5)
		&& FMath::IsNearlyEqual(Riding.SurfaceRoll, -5.7, 0.5));
	Swell.bHeadUnder = true;
	TestTrue(TEXT("no swell under water"), FMath::Abs(Hold(Riding, Swell, 3.0).SurfacePitch) < 0.5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimPhaseTest, "CodexMCPTest.Swim.StrokePhase", SwimTestFlags)
bool FPlanetSwimPhaseTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	// 220 cm at 220 cm/s is one cycle: a quarter second is a quarter of it.
	TestTrue(TEXT("follows the distance"),
		FMath::IsNearlyEqual(Step(FState(), Moving(220.0), 0.25).Phase, 0.25, 0.001));
	TestTrue(TEXT("twice as fast, twice as often"),
		FMath::IsNearlyEqual(Step(FState(), Moving(440.0), 0.25).Phase, 0.5, 0.001));
	TestTrue(TEXT("treading still beats"),
		FMath::IsNearlyEqual(Step(FState(), Moving(0.0), 0.5).Phase, 0.25, 0.001));
	FState Late;
	Late.Phase = 0.9;
	TestTrue(TEXT("wraps round"), FMath::IsNearlyEqual(Step(Late, Moving(220.0), 0.25).Phase, 0.15, 0.001));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimPoseTest, "CodexMCPTest.Swim.CadenceAndTilt", SwimTestFlags)
bool FPlanetSwimPoseTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	TestTrue(TEXT("one cycle per clip at the matching speed"), FMath::IsNearlyEqual(PlayRate(220.0, 1.0), 1.0, 0.001));
	TestTrue(TEXT("faster swimming, faster arms"), PlayRate(200.0, 1.6) > PlayRate(120.0, 1.6));
	TestTrue(TEXT("never frantic"), PlayRate(2000.0, 1.6) <= 1.6);
	TestTrue(TEXT("never frozen"), PlayRate(0.0, 1.6) >= 0.7);

	const FTransform Base(FRotator(0.0, -90.0, 0.0), FVector(0.0, 0.0, -90.0));
	const FVector Pivot(0.0, 0.0, 10.0);
	const FVector Head = Base.InverseTransformPosition(Pivot + FVector(60.0, 0.0, 0.0));   // flat stroke: head ahead
	const FVector Side = Base.InverseTransformPosition(Pivot + FVector(0.0, 40.0, 0.0));   // right shoulder
	FState Dive;
	Dive.Pitch = -90.0;
	const FVector Down = Tilted(Dive, Base, Pivot).TransformPosition(Head);
	TestTrue(TEXT("diving turns the head down about the hips"), Down.Equals(Pivot - FVector(0.0, 0.0, 60.0), 0.5));
	FState Lean;
	Lean.Roll = 20.0;
	TestTrue(TEXT("leaning right drops the right shoulder"),
		Tilted(Lean, Base, Pivot).TransformPosition(Side).Z < Pivot.Z - 5.0);
	FState Swell;
	Swell.SurfaceRoll = 20.0;
	TestTrue(TEXT("a swell rising to the right lifts it"),
		Tilted(Swell, Base, Pivot).TransformPosition(Side).Z > Pivot.Z + 5.0);
	Swell = FState();
	Swell.SurfacePitch = 20.0;
	TestTrue(TEXT("a swell rising ahead lifts the head"),
		Tilted(Swell, Base, Pivot).TransformPosition(Head).Z > Pivot.Z + 5.0);
	TestTrue(TEXT("still water leaves the body where it was"), Tilted(FState(), Base, Pivot).Equals(Base, 0.001));
	return true;
}

#endif
