// Acceptance tests of docs/specs/deplacements.md
#include "Misc/AutomationTest.h"
#include "PlanetMoves.h"
#include "PlanetPass.h"
#include "PlanetHolds.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto MoveTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSlideTest, "UnrealMCPTest.Moves.Slide", MoveTestFlags)
bool FPlanetSlideTest::RunTest(const FString&)
{
	const FVector Run(800.0, 0.0, 0.0);
	const FVector Downhill = FVector(0.3, 0.0, 1.0).GetSafeNormal();   // ground drops toward +X
	TestTrue(TEXT("downhill speeds up"), PlanetMoves::SlideStep(Run, Downhill, FVector::ZeroVector, 0.1).Size2D() > 800.0);

	const FVector Turned = PlanetMoves::SlideStep(Run, FVector::UpVector, FVector::RightVector, 0.5);
	TestTrue(TEXT("steering keeps the speed"), FMath::IsNearlyEqual(Turned.Size(), 800.0, 1.0));
	TestTrue(TEXT("steering turns toward the wish"), Turned.Y > 300.0 && Turned.X > 0.0);

	FVector Fast(2150.0, 0.0, 0.0);
	for (int32 i = 0; i < 100; ++i) Fast = PlanetMoves::SlideStep(Fast, Downhill, FVector::ZeroVector, 0.1);
	TestTrue(TEXT("speed is capped"), Fast.Size() <= PlanetMoves::SlideMaxSpeed + 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPassTest, "UnrealMCPTest.Moves.Pass", MoveTestFlags)
bool FPlanetPassTest::RunTest(const FString&)
{
	using EKind = FPlanetPass::EKind;
	TestTrue(TEXT("a kerb is stepped on"), FPlanetPass::Choose(35.0, false, false, true) == EKind::None);
	TestTrue(TEXT("a low wall is hurdled"), FPlanetPass::Choose(100.0, true, true, false) == EKind::Hurdle);
	TestTrue(TEXT("with a drop behind, vaulted"), FPlanetPass::Choose(100.0, true, false, false) == EKind::Vault);
	TestTrue(TEXT("a high thin wall is not"), FPlanetPass::Choose(200.0, true, true, false) == EKind::None);
	TestTrue(TEXT("a block is mounted"), FPlanetPass::Choose(100.0, false, false, true) == EKind::Mantle);
	TestTrue(TEXT("a tall one asks for the arms"), FPlanetPass::Choose(220.0, false, false, true) == EKind::PullUp);
	TestTrue(TEXT("nowhere to stand"), FPlanetPass::Choose(100.0, false, false, false) == EKind::None);
	TestTrue(TEXT("a cliff is climbed"), FPlanetPass::Choose(400.0, false, false, true) == EKind::None);
	TestTrue(TEXT("a runner sees it from further"), FPlanetPass::Reach(700.0) > FPlanetPass::Reach(0.0) + 200.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHoldsTest, "UnrealMCPTest.Moves.Holds", MoveTestFlags)
bool FPlanetHoldsTest::RunTest(const FString&)
{
	TestEqual(TEXT("at rest nothing moves"), FPlanetHolds::Next({ 0.0, 0.0, 0.0, 0.0 }, 1), int32(INDEX_NONE));
	TestEqual(TEXT("each pair in its turn"), FPlanetHolds::Next({ 15.0, 15.0, 15.0, 15.0 }, 1), 0);
	TestEqual(TEXT("then the other"), FPlanetHolds::Next({ 15.0, 15.0, 15.0, 15.0 }, 0), 1);
	TestEqual(TEXT("the stretched one first"), FPlanetHolds::Next({ 60.0, 10.0, 10.0, 10.0 }, 0), 0);
	const FVector A(0, 0, 0), B(0, 0, 60), Out(1, 0, 0);
	TestTrue(TEXT("leaves from one hold, ends on the other"), FPlanetHolds::Swing(A, B, Out, 0.0).Equals(A, 0.01) && FPlanetHolds::Swing(A, B, Out, 1.0).Equals(B, 0.01));
	TestTrue(TEXT("off the rock on the way"), FPlanetHolds::Swing(A, B, Out, 0.5).X > 8.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBounceTest, "UnrealMCPTest.Moves.WallBounce", MoveTestFlags)
bool FPlanetBounceTest::RunTest(const FString&)
{
	const FVector Away(-1.0, 0.0, 0.0);
	const FVector Out = PlanetMoves::WallBounce(FVector(600.0, 200.0, -300.0), Away);
	TestTrue(TEXT("leaves the wall"), Out.X <= -450.0);
	TestTrue(TEXT("keeps the slide along the wall"), FMath::IsNearlyEqual(Out.Y, 200.0, 1.0));
	TestTrue(TEXT("goes up"), Out.Z >= 520.0);
	TestTrue(TEXT("a slow touch still pushes off"), PlanetMoves::WallBounce(FVector::ZeroVector, Away).X <= -450.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBreathTest, "UnrealMCPTest.Moves.BreathAndGravity", MoveTestFlags)
bool FPlanetBreathTest::RunTest(const FString&)
{
	double Breath = 1.0;
	for (int32 i = 0; i < 150; ++i) Breath = PlanetMoves::Breathe(Breath, true, 0.1);
	TestTrue(TEXT("half the air after 15 s"), FMath::IsNearlyEqual(Breath, 0.5, 0.01));
	for (int32 i = 0; i < 300; ++i) Breath = PlanetMoves::Breathe(Breath, true, 0.1);
	TestEqual(TEXT("never below zero"), Breath, 0.0);
	for (int32 i = 0; i < 61; ++i) Breath = PlanetMoves::Breathe(Breath, false, 0.1);
	TestEqual(TEXT("full again after 6 s"), Breath, 1.0);

	TestEqual(TEXT("treading water, the sea reaches the shoulder blades"), PlanetMoves::FloatDraft(false), 136.0);
	TestEqual(TEXT("flat, the body rides at the surface"), PlanetMoves::FloatDraft(true), 100.0);
	TestFalse(TEXT("floating upright is not being under, even in a swell"),
		PlanetMoves::HeadUnder(-PlanetMoves::SwimIdleDraft - 20.0));
	TestTrue(TEXT("lower, the head is under"), PlanetMoves::HeadUnder(-200.0));

	TestEqual(TEXT("full gravity at 500 m"), PlanetMoves::GravityShare(50000.0), 1.0);
	TestEqual(TEXT("half at 700 m"), PlanetMoves::GravityShare(70000.0), 0.5);
	TestEqual(TEXT("none at 900 m"), PlanetMoves::GravityShare(90000.0), 0.0);

	TestTrue(TEXT("the Moon: about 2.4"), FMath::IsNearlyEqual(PlanetMoves::CruiseScale(1737000.0), 2.41, 0.01));
	TestEqual(TEXT("an asteroid is not slower"), PlanetMoves::CruiseScale(100000.0), 1.0);
	TestTrue(TEXT("100 km: about 5.8"), FMath::IsNearlyEqual(PlanetMoves::CruiseScale(10000000.0), 5.77, 0.01));
	TestEqual(TEXT("bounded"), PlanetMoves::CruiseScale(1.0e10), 8.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMovesDriftTest, "UnrealMCPTest.Moves.Drift",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetMovesDriftTest::RunTest(const FString&)
{
	double Grip = PlanetMoves::DriftGrip(1.0, true, 0.016);
	TestTrue(TEXT("handbrake frees the rear"), Grip < 0.5);
	Grip = PlanetMoves::DriftGrip(Grip, false, 0.1);
	TestTrue(TEXT("grip comes back progressively"), Grip > PlanetMoves::DriftGripShare && Grip < 1.0);
	TestEqual(TEXT("and fully"), PlanetMoves::DriftGrip(Grip, false, 2.0), 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetClimbScaleTest, "UnrealMCPTest.Moves.ClimbScale",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetClimbScaleTest::RunTest(const FString&)
{
	// In the air the hybrid flies at its own pace; above the start of space it speeds up with height, so an orbit
	// a few tens of kilometres up is reached and left within a minute or two, and it slows again coming down.
	TestEqual(TEXT("in the air"), PlanetMoves::ClimbScale(-50000.0), 1.0);
	TestEqual(TEXT("at the start of space"), PlanetMoves::ClimbScale(0.0), 1.0);
	TestTrue(TEXT("faster higher"), PlanetMoves::ClimbScale(500000.0) > PlanetMoves::ClimbScale(100000.0));
	TestEqual(TEXT("capped"), PlanetMoves::ClimbScale(1.0e9), PlanetMoves::MaxClimbScale);
	// From the start of space to 18 km above it at 1600 cm/s times the scale: under two minutes.
	double H = 0.0, T = 0.0;
	while (H < 1800000.0 && T < 600.0) { H += 1600.0 * PlanetMoves::ClimbScale(H) * 0.05; T += 0.05; }
	TestTrue(TEXT("18 km in under two minutes"), T < 120.0);
	return true;
}

#endif
