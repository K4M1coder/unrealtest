#include "PlanetParachute.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// C19, R152: opens and is stowed at any moment, brakes without breaking anyone, is steered, drifts with the wind, does nothing without air.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetParachuteTest, "UnrealMCPTest.Planet.Parachute", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetParachuteTest::RunTest(const FString&)
{
	using namespace PlanetParachute;
	constexpr double Dt = 1.0 / 60.0;
	double Load = 0.0, High = 0.0;
	auto Fly = [&](FState& S, const FInput& In, double Seconds) { for (double T = 0.0; T < Seconds; T += Dt) { S = Step(S, In, Dt); High += S.Velocity.Z * Dt; Load = FMath::Max(Load, S.Load); } };

	FInput In;
	FState S;
	Fly(S, In, 20.0);
	TestTrue(FString::Printf(TEXT("a free fall settles near 55 m/s: %.0f"), S.Velocity.Size() / 100.0), S.Velocity.Z < -5000.0 && S.Velocity.Z > -5600.0);

	S.bOut = true;
	High = Load = 0.0;
	Fly(S, In, 4.0);
	AddInfo(FString::Printf(TEXT("open: %.0f m lost in 4 s, %.1f weights at most, falls %.1f m/s, flies %.1f"), -High / 100.0, Load, -S.Velocity.Z / 100.0, S.Velocity.Size2D() / 100.0));
	TestTrue(TEXT("slowed down in four seconds"), S.Velocity.Z > -700.0 && -High < 15000.0);
	TestTrue(TEXT("no more than a real opening pulls"), Load < 4.7);
	Fly(S, In, 6.0);
	TestTrue(TEXT("glides twice as far as it falls"), FMath::IsNearlyEqual(-S.Velocity.Z, Sink, 25.0) && FMath::IsNearlyEqual(S.Velocity.Size2D(), Glide, 40.0));

	// Stowed in mid-air, it falls again; out again, it brakes again.
	S.bOut = false;
	Fly(S, In, 6.0);
	TestTrue(FString::Printf(TEXT("stowed, it falls: %.0f m/s"), -S.Velocity.Z / 100.0), S.Open == 0.0 && S.Velocity.Z < -3500.0);
	S.bOut = true;
	Fly(S, In, 6.0);
	TestTrue(TEXT("and opens again"), S.Open == 1.0 && S.Velocity.Z > -600.0);

	// Steering.
	const double Before = S.Yaw;
	FInput Right = In;
	Right.Move.Y = 1.0;
	Fly(S, Right, 4.0);
	TestTrue(FString::Printf(TEXT("turns right: %.0f degrees in 4 s, falling %.1f m/s"), S.Yaw - Before, -S.Velocity.Z / 100.0), S.Yaw - Before > 90.0 && S.Yaw - Before < 260.0 && S.Velocity.Z < -Sink);
	Fly(S, In, 4.0);

	// The flare: brakes at once, a moment of almost level flight.
	FInput Brakes = In;
	Brakes.Move.X = -1.0;
	double Best = -1.0e9;
	for (double T = 0.0; T < 2.5; T += Dt) { S = Step(S, Brakes, Dt); Best = FMath::Max(Best, S.Velocity.Z); }
	TestTrue(FString::Printf(TEXT("landing softly: %.1f m/s at best"), -Best / 100.0), Best > -200.0);
	Fly(S, Brakes, 6.0);
	TestTrue(TEXT("but it does not last"), S.Velocity.Z < -350.0 && S.Velocity.Z > -700.0);

	// Wind: carried with it.
	FInput Windy = In;
	FState W;
	W.bOut = true;
	W.Open = 1.0;
	W.Yaw = 90.0;
	Windy.Wind = FVector(1200.0, 0.0, 0.0);
	Fly(W, Windy, 8.0);
	TestTrue(TEXT("carried by the wind"), FMath::IsNearlyEqual(W.Velocity.X, 1200.0, 60.0));

	// Without air nothing fills it.
	FInput Void = In;
	Void.Air = 0.0;
	Void.Gravity = 160.0;
	FState M;
	M.bOut = true;
	Fly(M, Void, 10.0);
	TestTrue(TEXT("no use on the Moon"), M.Open == 0.0 && FMath::IsNearlyEqual(M.Velocity.Z, -1600.0, 5.0));

	// The wing: wide, over the head, the same on both sides, no jump as it opens.
	FState Full;
	Full.bOut = true;
	Full.Open = 1.0;
	const FVector L = Skin(-1.0, 0.3, true, Full, 0.0), R = Skin(1.0, 0.3, true, Full, 0.0), Top = Skin(0.0, 0.3, true, Full, 0.0);
	TestTrue(FString::Printf(TEXT("%.1f m across, %.1f m over the shoulders"), (R.Y - L.Y) / 100.0, Top.Z / 100.0), R.Y - L.Y > 550.0 && R.Y - L.Y < Span && Top.Z > Lines);
	double Jump = 0.0;
	FState Opening;
	for (int32 i = 0; i < 120; ++i)
	{
		const FVector A = Skin(0.8, 0.5, true, Opening, 3.0);
		Opening.Open = (i + 1) / 120.0;
		Jump = FMath::Max(Jump, FVector::Dist(A, Skin(0.8, 0.5, true, Opening, 3.0)));
	}
	TestTrue(FString::Printf(TEXT("it unfolds without a jump: %.0f cm a step"), Jump), Jump < 40.0);
	return true;
}

#endif
