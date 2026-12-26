#include "Misc/AutomationTest.h"
#include "PlanetCraft.h"
#include "PlanetFleet.h"
#include "PlanetHandling.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCameraTrailTest, "UnrealMCPTest.Handling.CameraTrail", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCameraTrailTest::RunTest(const FString&)
{
	// The plane flat out, its frames from 10 to 60 ms: in the picture it must not move.
	const FVector Velocity(51800.0, 0.0, 0.0);
	FRandomStream Rng(3);
	FVector Offset = FVector::ZeroVector;
	double Jump = 0.0;
	for (int32 i = 0; i < 600; ++i)
	{
		const FVector Next = APlanetCraft::Trail(Offset, Velocity, Rng.FRandRange(0.01f, 0.06f));
		if (i > 200) Jump = FMath::Max(Jump, FVector::Dist(Next, Offset));
		Offset = Next;
	}
	TestTrue(FString::Printf(TEXT("steady (%.3f cm)"), Jump), Jump < 1.0);
	TestTrue(FString::Printf(TEXT("trails by 43 m (%.0f cm)"), Offset.X), Offset.X < -4200.0 && Offset.X > -4400.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCameraFramedTest, "UnrealMCPTest.Handling.CameraFramed", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCameraFramedTest::RunTest(const FString&)
{
	// Whatever way it goes and wherever one looks from, the craft stays inside the picture (90 degrees wide, 16:9).
	constexpr double Arm = 1400.0;
	FRandomStream Rng(7);
	double Worst = 0.0;
	for (int32 i = 0; i < 4000; ++i)
	{
		const FQuat View = FRotator(Rng.FRandRange(-70.f, 40.f), Rng.FRandRange(-180.f, 180.f), 0.0).Quaternion();
		const FVector Lag = APlanetCraft::Trail(FVector::ZeroVector, FVector(Rng.GetUnitVector()) * FMath::Pow(10.0, double(Rng.FRandRange(1.f, 6.f))), 10.0);
		const FVector Craft = View.UnrotateVector(-APlanetCraft::Framed(Lag, View, Arm)) + FVector(Arm, 0.0, -0.19 * Arm);
		Worst = FMath::Max3(Worst, FMath::Abs(Craft.Y / Craft.X), FMath::Abs(Craft.Z / Craft.X) * 16.0 / 9.0);
		if (Craft.X < 0.7 * Arm) Worst = 9.0;
	}
	TestTrue(FString::Printf(TEXT("never past %.2f of the way to the edge"), Worst), Worst < 0.85);
	const double Behind = -APlanetCraft::Framed(FVector(-4300.0, 0.0, 0.0), FQuat::Identity, Arm).X;
	TestTrue(FString::Printf(TEXT("falls behind with speed, never out of sight (%.0f cm)"), Behind), Behind > 0.9 * Arm && Behind <= Arm);
	const FVector Little(0.0, 20.0, -20.0);
	TestTrue(TEXT("a small lag is left alone"), APlanetCraft::Framed(Little, FQuat::Identity, Arm).Equals(Little, 0.5));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingBoatTest, "UnrealMCPTest.Handling.Boat", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingBoatTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	constexpr double Dt = 1.0 / 60.0;
	FMotion M;
	double Bow = 0.0;
	for (double T = 0.0; T < 40.0; T += Dt) { M = Sail(M, 1.0, 0.0, false, Dt); Bow = FMath::Max(Bow, M.Pitch); }
	TestTrue(FString::Printf(TEXT("cruises at 50 km/h or so (%.0f)"), M.Ahead), M.Ahead > 1300.0 && M.Ahead < 1600.0);
	TestTrue(TEXT("planes, flatter than when it climbed on its wave"), Planing(M.Ahead) > 0.95 && M.Pitch < Bow * 0.7 && Bow > 0.06);

	FMotion Turn = M;
	for (double T = 0.0; T < 8.0; T += Dt) Turn = Sail(Turn, 1.0, 1.0, false, Dt);
	const double Radius = Turn.Ahead / Turn.Yaw;
	TestTrue(FString::Printf(TEXT("turns in %.0f m, skidding %.0f cm/s"), Radius / 100.0, Turn.Aside), Radius > 1200.0 && Radius < 6000.0 && Turn.Aside < -80.0);
	TestTrue(TEXT("leans into the turn and loses way"), Turn.Roll > 0.1 && Turn.Ahead < M.Ahead * 0.95);

	FMotion Coast = M;
	double Way = 0.0;
	for (double T = 0.0; T < 5.0; T += Dt) { Coast = Sail(Coast, 0.0, 0.0, false, Dt); Way += Coast.Ahead * Dt; }
	TestTrue(FString::Printf(TEXT("runs on, engine off (%.0f m, still %.0f)"), Way / 100.0, Coast.Ahead), Way > 2500.0 && Coast.Ahead > 100.0);
	FMotion Back;
	for (double T = 0.0; T < 20.0; T += Dt) Back = Sail(Back, -1.0, 1.0, false, Dt);
	TestTrue(TEXT("backs slowly, the stern going the other way"), Back.Ahead < -200.0 && Back.Ahead > -600.0 && Back.Yaw < 0.0);
	FMotion Idle;
	for (double T = 0.0; T < 5.0; T += Dt) Idle = Sail(Idle, 0.0, 1.0, false, Dt);
	TestTrue(TEXT("the wheel alone does nothing at rest"), FMath::IsNearlyZero(Idle.Yaw, 1.0e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingHoverTest, "UnrealMCPTest.Handling.Helicopter", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingHoverTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	constexpr double Dt = 1.0 / 60.0, G = 980.0;
	auto Fly = [&](FMotion M, double X, double Y, bool bBoost, double Seconds)
	{
		for (double T = 0.0; T < Seconds; T += Dt) M = Hover(M, X, Y, 0.0, bBoost, 1.0, 5000.0, G, Dt);
		return M;
	};
	const FMotion Cruise = Fly(FMotion(), 1.0, 0.0, false, 60.0);
	TestTrue(FString::Printf(TEXT("cruises nose down (%.0f, %.2f)"), Cruise.Ahead, Cruise.Pitch), Cruise.Ahead > 4200.0 && Cruise.Ahead < 5200.0 && Cruise.Pitch < -0.2);
	TestTrue(TEXT("faster leaning more"), Fly(FMotion(), 1.0, 0.0, true, 60.0).Ahead > 7000.0);
	const FMotion Stopped = Fly(Cruise, 0.0, 0.0, false, 25.0);
	TestTrue(FString::Printf(TEXT("hands off, back to a hover (%.0f)"), Stopped.Ahead), FMath::Abs(Stopped.Ahead) < 120.0 && FMath::Abs(Stopped.Aside) < 120.0);
	const FMotion Spun = Fly(FMotion(), 0.0, 1.0, false, 2.0);
	TestTrue(TEXT("turns on the spot"), Spun.Yaw > 0.8 && FMath::Abs(Spun.Ahead) < 60.0);
	const FMotion Turn = Fly(Cruise, 1.0, 1.0, false, 4.0);
	TestTrue(FString::Printf(TEXT("banks into a turn at speed (%.2f rad/s)"), Turn.Yaw), Turn.Roll > 0.3 && Turn.Yaw > 0.08 && Turn.Yaw < 0.4);
	// What makes it a helicopter: the nose can turn away from where it goes.
	FMotion Slow = Fly(FMotion(), 1.0, 0.0, false, 3.0);
	const FMotion Drift = Fly(Slow, 0.0, 1.0, false, 0.8);
	TestTrue(FString::Printf(TEXT("keeps its way when the nose turns (%.0f aside)"), Drift.Aside), Drift.Aside < -100.0);
	FMotion Fall;
	for (double T = 0.0; T < 1.0; T += Dt) Fall = Hover(Fall, 0.0, 0.0, 1.0, false, 0.0, 5000.0, G, Dt);
	TestTrue(TEXT("no air, no lift"), Fall.Up < -900.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingDiveTest, "UnrealMCPTest.Handling.Submarine", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingDiveTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	constexpr double Dt = 1.0 / 60.0, Bottom = 6000.0;
	double Tank = 0.0, Depth = PlanetFleet::Afloat;
	FMotion M;
	auto Run = [&](double X, double Lift, double Seconds)
	{
		for (double T = 0.0; T < Seconds; T += Dt) { M = Dive(M, Tank, X, 0.0, Lift, false, Depth, Bottom - Depth, Dt); Depth -= M.Up * Dt; }
	};
	Run(0.0, 0.0, 10.0);
	TestTrue(TEXT("floats"), FMath::IsNearlyEqual(Depth, PlanetFleet::Afloat, 12.0));
	Run(0.0, -1.0, 0.5);
	TestTrue(TEXT("the tanks take their time"), M.Up > -120.0);
	Run(1.0, -1.0, 5.0);
	TestTrue(FString::Printf(TEXT("dives nose down (%.0f cm, %.2f)"), Depth, M.Pitch), Depth > 800.0 && M.Pitch < -0.15);
	Run(0.0, 0.0, 5.0);
	const double Held = Depth;
	Run(0.0, 0.0, 10.0);
	TestTrue(TEXT("holds its depth"), FMath::IsNearlyEqual(Depth, Held, 5.0));
	Run(0.0, 1.0, 40.0);
	TestTrue(FString::Printf(TEXT("comes up and does not leap out (%.0f)"), Depth), Depth > 20.0 && Depth < 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingVtolTest, "UnrealMCPTest.Handling.Vtol", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingVtolTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	constexpr double Dt = 1.0 / 60.0;
	FMotion M;
	double Clear = 5.0, Way = 0.0, Hardest = 0.0;
	auto Run = [&](double Throttle, double Side, double Turn, double Lift, double Seconds)
	{
		for (double T = 0.0; T < Seconds; T += Dt)
		{
			M = Vtol(M, Throttle, Side, Turn, Lift, false, Clear, 1600.0, Dt);
			if (Clear < 10.0) Hardest = FMath::Min(Hardest, M.Up);
			Clear = FMath::Max(0.0, Clear + M.Up * Dt);
			Way += FMath::Abs(M.Ahead) * Dt;
		}
	};
	Run(0.0, 0.0, 0.0, 0.0, 2.0);
	TestTrue(TEXT("stands on its legs until told otherwise"), Clear < 7.0 && FMath::Abs(M.Up) < 25.0);
	Run(0.0, 0.0, 0.0, 1.0, 3.0);
	TestTrue(FString::Printf(TEXT("goes straight up (%.0f cm)"), Clear), Clear > 3000.0 && FMath::Abs(M.Ahead) < 1.0 && FMath::Abs(M.Aside) < 1.0);
	Run(0.0, 0.0, 0.0, 0.0, 3.0);
	const double Held = Clear;
	Run(0.0, 0.0, 0.0, 0.0, 20.0);
	TestTrue(FString::Printf(TEXT("holds its height (%.2f cm lost)"), Held - Clear), FMath::Abs(Held - Clear) < 5.0);
	Run(1.0, 0.0, 0.0, 0.0, 6.0);
	TestTrue(FString::Printf(TEXT("goes ahead at 80 km/h (%.0f)"), M.Ahead), M.Ahead > 2050.0 && M.Ahead < 2250.0);
	Run(0.0, 1.0, 0.0, 0.0, 6.0);
	TestTrue(FString::Printf(TEXT("slides to its right without turning (%.0f, %.0f)"), M.Aside, M.Ahead), M.Aside > 1400.0 && FMath::Abs(M.Ahead) < 40.0 && FMath::Abs(M.Yaw) < 0.001);
	Run(-1.0, 0.0, 0.0, 0.0, 6.0);
	TestTrue(TEXT("backs"), M.Ahead < -1200.0);
	Run(0.0, 0.0, 0.0, 0.0, 6.0);
	Way = 0.0;
	Run(0.0, 0.0, 1.0, 0.0, 6.0);
	TestTrue(FString::Printf(TEXT("turns on the spot (%.1f cm)"), Way), Way < 10.0 && M.Yaw > 1.2);
	Run(0.0, 0.0, 0.0, 0.0, 2.0);
	Hardest = 0.0;
	Run(0.0, 0.0, 0.0, -1.0, 25.0);
	TestTrue(FString::Printf(TEXT("sets down softly (%.0f cm/s, %.1f cm)"), Hardest, Clear), Clear < 7.0 && Hardest > -110.0);
	Run(1.0, 0.0, 0.0, 0.0, 3.0);
	TestTrue(FString::Printf(TEXT("told to go, it lifts to walk height first (%.0f cm)"), Clear), Clear > 60.0 && Clear < 160.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingSixTest, "UnrealMCPTest.Handling.SixAxes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingSixTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	constexpr double Dt = 1.0 / 60.0;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		for (const double Side : { -1.0, 1.0 })
		{
			FVector Asked = FVector::ZeroVector, Way = FVector::ZeroVector, Rates = FVector::ZeroVector;
			Asked[Axis] = Side;
			for (double T = 0.0; T < 8.0; T += Dt) { Way = Thrust(Way, Asked, false, 1.0, Dt); Rates = Spin(Rates, Asked, Dt); }
			const int32 Other = (Axis + 1) % 3, Third = (Axis + 2) % 3;
			TestTrue(FString::Printf(TEXT("axis %d answers alone (%s; %s)"), Axis, *Way.ToString(), *Rates.ToString()),
				Way[Axis] * Side > 1300.0 && Rates[Axis] * Side > 0.8 && Way[Other] == 0.0 && Way[Third] == 0.0 && Rates[Other] == 0.0 && Rates[Third] == 0.0);
			for (double T = 0.0; T < 8.0; T += Dt) { Way = Thrust(Way, FVector::ZeroVector, false, 1.0, Dt); Rates = Spin(Rates, FVector::ZeroVector, Dt); }
			TestTrue(TEXT("and stops, hands off"), Way.Size() < 5.0 && Rates.Size() < 0.001);
		}
	}
	FVector Fast = FVector::ZeroVector;
	for (double T = 0.0; T < 8.0; T += Dt) Fast = Thrust(Fast, FVector(1.0, 0.0, 0.0), true, 1.0, Dt);
	TestTrue(TEXT("twice as fast with the burner"), Fast.X > 6800.0 && Fast.X < 7100.0);

	FVector2D Stick = FVector2D::ZeroVector;
	for (int32 i = 0; i < 30; ++i) Stick = MouseStick(Stick, FVector2D(5.0, 0.0), Dt);
	TestTrue(TEXT("the mouse pushes the stick to its stop, not past it"), Stick.X > 0.9 && Stick.X <= 1.0);
	for (int32 i = 0; i < 120; ++i) Stick = MouseStick(Stick, FVector2D::ZeroVector, Dt);
	TestTrue(TEXT("left alone it comes back"), Stick.Size() < 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingBurnTest, "UnrealMCPTest.Handling.Burn", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingBurnTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	const FBurn Off = Burn(false, 1.0, 1.0, 1.0, true);
	TestTrue(TEXT("parked: dark"), Off.Nacelle + Off.Main + Off.Belly + Off.After == 0.0);
	const FBurn Idle = Burn(true, 0.0, 0.0, 0.0, false), Cruise = Burn(true, 0.0, 1.0, 0.0, false), Full = Burn(true, 0.0, 1.0, 0.0, true);
	TestTrue(TEXT("idle: a glow"), Idle.Main > 0.0 && Idle.Main < 0.2 && Idle.Nacelle < 0.2 && Idle.Belly == 0.0);
	TestTrue(TEXT("pushing: jets at the tail, none under the belly"), Cruise.Main > 0.6 && Cruise.Nacelle > 0.6 && Cruise.Belly == 0.0 && Cruise.After == 0.0);
	TestTrue(TEXT("boosting: the afterburner"), Full.After > 0.9);
	const FBurn Hover = Burn(true, 1.0, 0.0, 0.0, false), Rise = Burn(true, 1.0, 0.0, 1.0, false);
	TestTrue(TEXT("VTOL: held up from below, more to climb"), Hover.Belly > 0.2 && Rise.Belly > Hover.Belly && Rise.Nacelle > Hover.Nacelle && Hover.Main < 0.2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingModesTest, "UnrealMCPTest.Handling.Modes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingModesTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	TestTrue(TEXT("engines down to hover, back to cruise, leaning into the way in VTOL"), WantedTilt(true, 0.0) == 1.0 && WantedTilt(true, 4000.0) == 0.0 && WantedTilt(false, 0.0) == 1.0 && WantedTilt(false, 4000.0) > 0.6);
	TestTrue(TEXT("legs out to land, in to fly"), WantsGear(true, 0.0, 200.0) && !WantsGear(true, 0.0, 2000.0) && !WantsGear(true, 3000.0, 200.0) && WantsGear(false, 0.0, 0.0));
	TestTrue(TEXT("flaps out when slow"), WantedFlaps(1200.0, 1200.0) == 1.0 && WantedFlaps(4000.0, 1200.0) == 0.0);

	const PlanetFleet::FMachine& Car = *PlanetFleet::Find(EPlanetCraftKind::Car);
	auto Corner = [&](bool bHandbrake)
	{
		PlanetFleet::FRoad R;
		R.Speed = 1800.0;
		for (int32 i = 0; i < 60; ++i) R = PlanetFleet::Roll(Car, R, 0.5, 1.0, false, 0.0, 0.0, 980.0, 1.0 / 60.0, bHandbrake);
		return R;
	};
	TestTrue(TEXT("the tyres hold in a turn"), FMath::Abs(Corner(false).Slide) < 30.0);
	TestTrue(FString::Printf(TEXT("the handbrake lets the tail go (%.0f)"), Corner(true).Slide), Corner(true).Slide < -250.0);
	PlanetFleet::FRoad Stop;
	Stop.Speed = 2000.0;
	for (int32 i = 0; i < 20; ++i) Stop = PlanetFleet::Roll(Car, Stop, -1.0, 0.0, false, 0.0, 0.0, 980.0, 1.0 / 60.0);
	TestTrue(TEXT("dives on its nose when it brakes"), Stop.Nose < -0.02);
	return true;
}

// Every part of every machine moves with its control, the way it must.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingPartsTest, "UnrealMCPTest.Handling.Parts", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingPartsTest::RunTest(const FString&)
{
	using namespace PlanetFleet;
	PlanetHandling::FControls Rest, Right, Pull;
	Right.Steer = Right.Yaw = Right.Roll = 1.0;
	Pull.Pitch = 1.0;
	int32 Moving = 0;
	for (const EPlanetCraftKind Kind : { EPlanetCraftKind::Boat, EPlanetCraftKind::Plane, EPlanetCraftKind::Hybrid, EPlanetCraftKind::Bicycle,
		EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Helicopter, EPlanetCraftKind::Submarine })
	{
		const FMachine& M = *Fit(Kind);
		bool bSpins = false, bObeys = false;
		for (int32 i = 0; i < M.Turning.Num(); ++i)
		{
			const FTurning& P = M.Turning[i];
			TestTrue(TEXT("hangs on an earlier part"), P.On < i);
			TestNotNull(FString(P.Mesh), LoadObject<UObject>(nullptr, P.Mesh));
			bSpins |= P.By == EMove::Road || P.By == EMove::Engine;
			bObeys |= !Turn(P, Right, 0.0).Equals(Turn(P, Rest, 0.0), 0.01);
			++Moving;
			// The trailing edge of the rudders and the propeller of the boat go to the side of the turn.
			if (P.By == EMove::Yaw || (Kind == EPlanetCraftKind::Boat && P.By == EMove::Steer && P.Axis.Z > 0.9))
				TestTrue(FString::Printf(TEXT("%s to the right"), P.Mesh), Turn(P, Right, 0.0).RotateVector(-FVector::ForwardVector).Y > 0.2);
			if (P.By == EMove::Pitch) TestTrue(FString::Printf(TEXT("%s up to raise the nose"), P.Mesh), Turn(P, Pull, 0.0).RotateVector(-FVector::ForwardVector).Z > 0.2);
		}
		TestTrue(FString::Printf(TEXT("machine %d has parts that spin and parts that obey"), int32(Kind)), bSpins && bObeys);
		for (const int32 Grip : M.Grip) TestTrue(TEXT("the hands hold a part"), Grip >= 0 && Grip < M.Turning.Num());
	}
	TestTrue(FString::Printf(TEXT("%d parts"), Moving), Moving > 45);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHandlingWaterTest, "UnrealMCPTest.Handling.Water", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetHandlingWaterTest::RunTest(const FString&)
{
	using namespace PlanetHandling;
	auto Run = [](bool bBoost, double Wet, double Dt)
	{
		FVector Way = FVector::ZeroVector;
		for (double T = 0.0; T < 12.0; T += Dt) Way = Soaked(Thrust(Way, FVector(1.0, 0.0, 0.0), bBoost, 1.0, Dt), Wet, Dt);
		return Way.X;
	};
	const double Under = Run(false, 1.0, 1.0 / 60.0), Fast = Run(true, 1.0, 1.0 / 60.0);
	TestTrue(FString::Printf(TEXT("about 30 knots under water: %.0f cm/s"), Under), Under > 1300.0 && Under < 1700.0);
	TestTrue(FString::Printf(TEXT("about 40 with the afterburner: %.0f"), Fast), Fast > 1900.0 && Fast < 2400.0);
	TestTrue(TEXT("no drag of water in the air"), Run(false, 0.0, 1.0 / 60.0) > 3300.0);
	TestTrue(TEXT("the same at another frame rate"), FMath::Abs(Run(false, 1.0, 1.0 / 20.0) - Under) < 80.0);
	// Straight into the sea at 200 m/s.
	double Speed = 20000.0, Way = 0.0;
	for (int32 i = 0; i < 60; ++i) { Speed = Soaked(FVector(Speed, 0.0, 0.0), 1.0, 1.0 / 60.0).X; Way += Speed / 60.0; }
	TestTrue(FString::Printf(TEXT("stopped within a few lengths, never thrown back: %.0f cm/s after %.0f m"), Speed, Way / 100.0), Speed > 0.0 && Speed < 2000.0 && Way < 6000.0);

	auto Settle = [](double Depth, double Lift)
	{
		double Up = 0.0;
		for (int32 i = 0; i < 60 * 20; ++i) { Up = Float(Up, Lift, Depth, 1.0 / 60.0); Depth -= Up / 60.0; }
		return Depth;
	};
	TestTrue(TEXT("let go at the surface it floats at its draft"), FMath::Abs(Settle(300.0, 0.0) - FloatDraft) < 5.0 && FMath::Abs(Settle(20.0, 0.0) - FloatDraft) < 5.0);
	TestEqual(TEXT("deep down it holds its depth"), Settle(4000.0, 0.0), 4000.0);
	TestTrue(TEXT("its hull has a limit"), Settle(Deepest + 2000.0, -1.0) < Deepest + 50.0);
	TestTrue(TEXT("in the air the water has no say"), Float(-300.0, 0.0, -10.0, 1.0 / 60.0) == -300.0 && Soak(-5.0) == 0.0 && Soak(HullHeight * 2.0) == 1.0);
	return true;
}

#endif
