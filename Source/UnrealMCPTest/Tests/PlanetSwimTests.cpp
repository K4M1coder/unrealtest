// Acceptance tests of docs/specs/nage.md
#include "Misc/AutomationTest.h"
#include "PlanetSwim.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimGaitTest, "UnrealMCPTest.Swim.GaitAndHysteresis", SwimTestFlags)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimBodyTest, "UnrealMCPTest.Swim.PitchRollAndSwell", SwimTestFlags)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimPhaseTest, "UnrealMCPTest.Swim.StrokePhase", SwimTestFlags)
bool FPlanetSwimPhaseTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	// A stroke length in one second is one cycle: a quarter second is a quarter of it. Faster, the longer crawl begins.
	TestTrue(TEXT("follows the distance"),
		FMath::IsNearlyEqual(Step(FState(), Moving(BreastLength), 0.25).Phase, 0.25, 0.01));
	TestTrue(TEXT("twice as fast, twice as often"),
		FMath::IsNearlyEqual(Step(FState(), Moving(2.0 * BreastLength), 0.25).Phase, 0.5, 0.02));
	TestTrue(TEXT("treading still beats"),
		FMath::IsNearlyEqual(Step(FState(), Moving(0.0), 0.5).Phase, 0.25, 0.001));
	FState Late;
	Late.Phase = 0.9;
	TestTrue(TEXT("wraps round"), FMath::IsNearlyEqual(Step(Late, Moving(BreastLength), 0.25).Phase, 0.15, 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimPoseTest, "UnrealMCPTest.Swim.CadenceAndTilt", SwimTestFlags)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimLayerTest, "UnrealMCPTest.Swim.ArmsHeadLegs", SwimTestFlags)
bool FPlanetSwimLayerTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	TestTrue(TEXT("the left arm ahead drops the left side"), ArmRoll(1.0, -1.0, 1.0) < -25.0);
	TestTrue(TEXT("and the right one the right"), ArmRoll(-1.0, 1.0, 1.0) > 25.0);
	TestTrue(TEXT("never past the limit"), ArmRoll(-3.0, 3.0, 2.0) <= MaxStrokeRoll);
	TestTrue(TEXT("both arms together keep it level"), FMath::IsNearlyZero(ArmRoll(0.7, 0.7, 1.0)));
	TestTrue(TEXT("no roll treading water"), FMath::IsNearlyZero(ArmRoll(1.0, -1.0, 0.0)));

	// The look is followed by the head, within what a neck does.
	FInput Looking = Moving(0.0);
	Looking.LookYaw = 30.0;
	Looking.LookPitch = 80.0;
	const FState Seen = Hold(FState(), Looking, 3.0);
	TestTrue(TEXT("the head turns to the view"), FMath::IsNearlyEqual(Seen.LookYaw, 30.0, 0.5));
	TestTrue(TEXT("no further than the neck goes"), FMath::IsNearlyEqual(Seen.LookPitch, MaxLookPitch, 0.5));
	TestTrue(TEXT("not at once"), Step(FState(), Looking, 0.05).LookYaw < 15.0);
	Looking.LookYaw = 175.0;
	TestTrue(TEXT("a view from the front is not chased"), FMath::Abs(Hold(Seen, Looking, 3.0).LookYaw) < 0.5);

	// The legs trail behind in a turn.
	FInput Turning = Moving(250.0);
	Turning.TurnRate = 60.0;
	const double Swing = Hold(FState(), Turning, 3.0).LegSwing;
	TestTrue(TEXT("swung by a right turn"), Swing > 4.0 && Swing <= MaxLegSwing);
	TestTrue(TEXT("lagging"), Step(FState(), Turning, 0.05).LegSwing < Swing * 0.2);
	Turning.TurnRate = -1000.0;
	TestTrue(TEXT("bounded"), Hold(FState(), Turning, 3.0).LegSwing >= -MaxLegSwing);
	FInput Treading = Moving(0.0);
	Treading.TurnRate = 60.0;
	TestTrue(TEXT("not when turning on the spot"), FMath::IsNearlyZero(Hold(FState(), Treading, 3.0).LegSwing));

	// Upright body in mesh space: head up, right hand side on -X, front on +Y; then lying on its front.
	for (const FVector& Axis : { FVector::UpVector, FVector::RightVector })
	{
		FBody Frame;
		Frame.Axis = Axis;
		const FVector Front = FVector::CrossProduct(Frame.Right, Frame.Axis);
		auto Chest = [](const FLayer& L) { FQuat Q = L.Hips; for (int32 i = 0; i < SpineBones; ++i) Q = Q * L.Spine; return Q; };
		auto Face = [&Chest](const FLayer& L) { return Chest(L) * L.Head * L.Head; };

		const FLayer Rolled = Layer(FState(), Frame, 30.0);
		TestTrue(TEXT("the right shoulder goes to the front"),
			FVector::DotProduct(Chest(Rolled).RotateVector(Frame.Right), Front) > 0.45);
		TestTrue(TEXT("the hips roll less than the shoulders"),
			FVector::DotProduct(Rolled.Hips.RotateVector(Frame.Right), Front) < 0.25);
		TestTrue(TEXT("the face stays where it was"), Face(Rolled).RotateVector(Front).Equals(Front, 0.01));

		FState Head;
		Head.LookYaw = 40.0;
		TestTrue(TEXT("looks to the right"),
			FVector::DotProduct(Face(Layer(Head, Frame, 0.0)).RotateVector(Front), Frame.Right) > 0.6);
		Head = FState();
		Head.LookPitch = 20.0;
		TestTrue(TEXT("looks up"),
			FVector::DotProduct(Face(Layer(Head, Frame, 0.0)).RotateVector(Front), Frame.Axis) > 0.3);

		FState Legs;
		Legs.LegSwing = 10.0;
		TestTrue(TEXT("the feet swing to the right"),
			FVector::DotProduct(Layer(Legs, Frame, 0.0).Legs.RotateVector(-Frame.Axis), Frame.Right) > 0.15);
		TestTrue(TEXT("nothing to add, nothing moves"), Chest(Layer(FState(), Frame, 0.0)).Equals(FQuat::Identity));
	}

	// A turn given in mesh space lands on the joint whatever its parent's orientation.
	const FQuat Parent = FRotator(20.0, 70.0, -35.0).Quaternion();
	const FQuat Local = FRotator(-10.0, 15.0, 40.0).Quaternion();
	const FQuat Turn(FVector(1.0, 2.0, 3.0).GetSafeNormal(), 0.5);
	TestTrue(TEXT("turned in mesh space"), (Parent * Turned(Local, Parent, Turn)).Equals(Turn * Parent * Local, 0.001));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimHeadingTest, "UnrealMCPTest.Swim.HeadingFollowsSpeed", SwimTestFlags)
bool FPlanetSwimHeadingTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	const FRotator Ahead = FRotator::ZeroRotator;
	auto After = [](FRotator Body, const FVector& Velocity, double Seconds)
	{
		for (double T = 0.0; T < Seconds; T += 0.05) Body = Facing(Body, Velocity, FVector::UpVector, 0.05);
		return Body;
	};
	TestTrue(TEXT("sideways: turned to the speed"), FMath::IsNearlyEqual(After(Ahead, FVector(0.0, 250.0, 0.0), 2.0).Yaw, 90.0, 1.0));
	TestTrue(TEXT("and to the other side"), FMath::IsNearlyEqual(After(Ahead, FVector(0.0, -250.0, 0.0), 2.0).Yaw, -90.0, 1.0));
	TestTrue(TEXT("backwards: turned round"), FMath::Abs(After(Ahead, FVector(-250.0, 1.0, 0.0), 2.0).Yaw) > 178.0);
	TestTrue(TEXT("not at once"), Facing(Ahead, FVector(0.0, 250.0, 0.0), FVector::UpVector, 0.05).Yaw < 45.0);
	TestTrue(TEXT("too slow to turn"), After(Ahead, FVector(0.0, 50.0, 0.0), 2.0).Equals(Ahead));
	TestTrue(TEXT("rising with the swell is no heading"), After(Ahead, FVector(0.0, 0.0, 200.0), 2.0).Equals(Ahead));
	TestTrue(TEXT("diving sideways keeps the body level"),
		FMath::IsNearlyZero(After(Ahead, FVector(0.0, 200.0, -200.0), 2.0).Pitch, 0.01));
	return true;
}

// The character blueprint asks the movement component to face the view: it must not win over the swim.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimViewTest, "UnrealMCPTest.Swim.ViewDoesNotTurnBody", SwimTestFlags)
bool FPlanetSwimViewTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	ACharacter* Swimmer = World->SpawnActor<ACharacter>();
	APlayerController* Player = World->SpawnActor<APlayerController>();
	UCharacterMovementComponent* Move = Swimmer->GetCharacterMovement();
	Player->Possess(Swimmer);
	Player->SetControlRotation(FRotator::ZeroRotator);
	Swimmer->SetActorRotation(FRotator(0.0, 90.0, 0.0));
	Move->bUseControllerDesiredRotation = true;
	Move->RotationRate = FRotator(0.0, -1.0, 0.0);

	PlanetSwim::ReleaseFromView(*Move);
	Move->PhysicsRotation(0.016f);
	TestTrue(TEXT("the body keeps its heading against the view"),
		FMath::IsNearlyEqual(Swimmer->GetActorRotation().Yaw, 90.0, 0.1));

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSwimLimbsTest, "UnrealMCPTest.Swim.LimbsWithoutJerk", SwimTestFlags)
bool FPlanetSwimLimbsTest::RunTest(const FString&)
{
	using namespace PlanetSwim;
	auto At = [](double Gait, double Crawl, double Phase) { FState S; S.Gait = Gait; S.Crawl = Crawl; S.Phase = FMath::Frac(Phase); return Limbs(S); };
	auto Degrees = [](const FVector& A, const FVector& B) { return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1.0, 1.0))); };
	// At 60 images a second and the pace of each stroke: how far a limb turns in one image, and how much that changes from one to the next.
	struct FPace { const TCHAR* Name; double Gait, Crawl, Rate; };
	for (const FPace& Pace : { FPace{ TEXT("treading"), 0.0, 0.0, 0.5 }, FPace{ TEXT("breaststroke"), 1.0, 0.0, 260.0 / BreastLength }, FPace{ TEXT("crawl"), 2.0, 1.0, 420.0 / CrawlLength } })
	{
		const double Step = Pace.Rate / 60.0;
		double Most = 0.0, Jerk = 0.0;
		bool bUnit = true;
		for (double P = 0.0; P < 1.0; P += Step)
		{
			const FLimbs A = At(Pace.Gait, Pace.Crawl, P), B = At(Pace.Gait, Pace.Crawl, P + Step), C = At(Pace.Gait, Pace.Crawl, P + 2.0 * Step);
			for (int32 Side = 0; Side < 2; ++Side)
			{
				for (auto Limb : { &FLimbs::Upper, &FLimbs::Fore, &FLimbs::Thigh, &FLimbs::Shin })
				{
					const double One = Degrees((A.*Limb)[Side], (B.*Limb)[Side]), Two = Degrees((B.*Limb)[Side], (C.*Limb)[Side]);
					Most = FMath::Max(Most, One);
					Jerk = FMath::Max(Jerk, FMath::Abs(Two - One));
					bUnit &= FMath::IsNearlyEqual((A.*Limb)[Side].Size(), 1.0, 1.e-6);
				}
			}
		}
		TestTrue(FString::Printf(TEXT("%s: directions"), Pace.Name), bUnit);
		TestTrue(FString::Printf(TEXT("%s: at most %.1f degrees an image, changing by %.1f"), Pace.Name, Most, Jerk), Most < 25.0 && Jerk < 6.0);
	}

	const FLimbs Glide = At(1.0, 0.0, 0.1);
	TestTrue(TEXT("breaststroke glides stretched out, legs together"), Glide.Upper[0].Y > 0.95 && Glide.Shin[0].Y < -0.95 && Glide.Shin[0].X < 0.1);
	const FLimbs Drawn = At(1.0, 0.0, 0.70);
	TestTrue(TEXT("draws its heels up while the hands go ahead"), Drawn.Shin[0].Z < -0.6 && Drawn.Upper[0].Y > 0.8 && Drawn.Toes[0] < 0.0);
	bool bEven = true;
	for (double P = 0.0; P < 1.0; P += 0.05) bEven &= At(1.0, 0.0, P).Shin[0].Equals(At(1.0, 0.0, P).Shin[1]) && At(1.0, 0.0, P).Upper[0].Equals(At(1.0, 0.0, P).Upper[1]);
	TestTrue(TEXT("both sides together"), bEven);
	const FLimbs Kick = At(2.0, 1.0, 1.0 / 12.0);
	TestTrue(TEXT("the crawl kicks one leg after the other"), Kick.Thigh[0].Z > 0.15 && Kick.Thigh[1].Z < -0.1);
	bool bKnee = true;
	for (double P = 0.0; P < 1.0; P += 0.01)
	{
		const FLimbs L = At(2.0, 1.0, P);
		bKnee &= L.Shin[0].Z <= L.Thigh[0].Z + 1.e-6;
	}
	TestTrue(TEXT("a knee never bends the wrong way"), bKnee);

	TestTrue(TEXT("breaststroke at ease"), Hold(FState(), Moving(260.0), 4.0).Crawl < 0.01);
	TestTrue(TEXT("crawl to go fast"), Hold(FState(), Moving(420.0), 4.0).Crawl > 0.95);
	FInput Deep = Moving(420.0);
	Deep.bHeadUnder = true;
	TestTrue(TEXT("never under water"), Hold(FState(), Deep, 4.0).Crawl < 0.01);
	FInput Ashore;
	Ashore.bInWater = false;
	TestTrue(TEXT("ashore the limbs are given back"), Hold(Hold(FState(), Moving(260.0), 2.0), Ashore, 2.0).Wet < 0.01);
	return true;
}

#endif
