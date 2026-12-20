#include "PlanetHandling.h"
#include "PlanetFleet.h"

namespace
{
	double Toward(double From, double To, double Rate, double Dt) { return FMath::Lerp(From, To, 1.0 - FMath::Exp(-Rate * Dt)); }
}

double PlanetHandling::Planing(double Ahead)
{
	return FMath::SmoothStep(650.0, 1150.0, Ahead);
}

PlanetHandling::FMotion PlanetHandling::Sail(const FMotion& Now, double Throttle, double Steer, bool bBoost, double Dt)
{
	FMotion Out = Now;
	const double Plane = Planing(Now.Ahead);
	const double Push = Throttle < 0.0 ? 105.0 * Throttle : (bBoost ? 600.0 : 210.0) * Throttle;
	// Once on its wake the hull drags little; under water all of it does.
	const double Drag = 2.75e-4 * (1.0 - 0.72 * Plane) * Now.Ahead * FMath::Abs(Now.Ahead) + 0.03 * Now.Ahead;
	// A hull that skids scrubs its way off, but the keel gives part of it back.
	Out.Ahead += (Push - Drag + 0.35 * Now.Yaw * Now.Aside) * Dt;

	// The engine pushes the stern aside: a little at rest if it runs, then as tight as the hull holds.
	const double Way = FMath::Abs(Now.Ahead);
	const double Turn = FMath::Min(Way / 1200.0, 620.0 / FMath::Max(Way, 1.0)) * FMath::Sign(Now.Ahead);
	Out.Yaw = Toward(Now.Yaw, Steer * (Turn + 0.12 * Throttle), 1.8, Dt);
	Out.Aside = Skid(Now.Aside, Now.Yaw, Now.Ahead, 2.2, Dt);

	// Bow up over its own wave, flatter once it planes; leans into the turn.
	const double Hump = FMath::Exp(-FMath::Square((Now.Ahead - 720.0) / 260.0));
	Out.Pitch = Toward(Now.Pitch, FMath::DegreesToRadians(6.0 * Hump + 2.5 * Plane + 2.0 * FMath::Max(0.0, Push) / 600.0 * (1.0 - Plane)), 2.5, Dt);
	Out.Roll = Toward(Now.Roll, FMath::Clamp(Now.Yaw * Now.Ahead / 980.0 * 0.5, -0.3, 0.3), 3.0, Dt);
	return Out;
}

PlanetHandling::FMotion PlanetHandling::Hover(const FMotion& Now, double Throttle, double Steer, double Lift, bool bBoost, double Air, double Clearance, double Gravity, double Dt)
{
	FMotion Out = Now;
	constexpr double Drag = 0.0562;
	const bool bUp = Clearance > 25.0;
	const double Cruising = FMath::SmoothStep(400.0, 3000.0, FMath::Abs(Now.Ahead));

	// Nose down to go, nose up to stop: hands off it kills its own way.
	double Nose = -Throttle * FMath::DegreesToRadians(bBoost ? 26.0 : 16.0);
	if (FMath::IsNearlyZero(Throttle, 0.05)) Nose = FMath::Clamp(Now.Ahead / 2500.0, -0.3, 0.3);
	double Lean = Steer * FMath::DegreesToRadians(32.0) * Cruising;
	if (FMath::IsNearlyZero(Steer, 0.05)) Lean = FMath::Clamp(-Now.Aside / 2500.0, -0.3, 0.3);
	if (!bUp) Nose = Lean = 0.0;
	Out.Pitch = Toward(Now.Pitch, Nose, 2.2, Dt);
	Out.Roll = Toward(Now.Roll, Lean, 2.2, Dt);

	// The tail rotor turns it on the spot; at speed the lean does.
	const double Turn = FMath::Tan(Now.Roll) * FMath::Max(Gravity, 50.0) / FMath::Max(FMath::Abs(Now.Ahead), 600.0) * Cruising;
	Out.Yaw = Toward(Now.Yaw, bUp ? Steer * FMath::DegreesToRadians(65.0) * (1.0 - Cruising) + Turn : 0.0, 3.0, Dt);

	if (bUp)
	{
		const double Pull = FMath::Max(Gravity, 50.0) * Air;
		Out.Ahead += (-Pull * FMath::Tan(Now.Pitch) - Drag * Now.Ahead + Now.Yaw * Now.Aside) * Dt;
		Out.Aside += (Pull * FMath::Tan(Now.Roll) - Now.Yaw * Now.Ahead - (Drag + 0.35 * Cruising) * Now.Aside) * Dt;
	}
	else
	{
		Out.Ahead = Toward(Now.Ahead, 0.0, 4.0, Dt);
		Out.Aside = Toward(Now.Aside, 0.0, 4.0, Dt);
	}

	// The blades answer slowly; near the ground the air under the rotor holds it.
	const double Rise = Lift * (Lift < 0.0 ? FMath::Clamp(Clearance * 0.8, 150.0, 1400.0) : 1400.0);
	if (Air < 0.2) Out.Up = Now.Up - Gravity * Dt;
	else if (Clearance < 5.0 && Lift <= 0.0) Out.Up = FMath::Max(0.0, -Clearance * 4.0);
	else Out.Up = Toward(Now.Up, Rise * Air, 1.8, Dt);
	if (Clearance < 2.0) Out.Up = FMath::Max(Out.Up, -Clearance * 4.0);
	return Out;
}

PlanetHandling::FMotion PlanetHandling::Dive(const FMotion& Now, double& Tank, double Throttle, double Steer, double Lift, bool bBoost, double Depth, double Room, double Dt)
{
	const PlanetFleet::FMachine& Machine = *PlanetFleet::Find(EPlanetCraftKind::Submarine);
	FMotion Out = Now;
	const double Wanted = Throttle * (bBoost ? Machine.Sprint : Machine.Cruise) * (Throttle < 0.0 ? 0.4 : 1.0);
	Out.Ahead = FMath::FInterpConstantTo(Now.Ahead, Wanted, Dt, Throttle * Now.Ahead < 0.0 ? Machine.Brake : Machine.Push);

	// Water in, water out: two seconds or so; let go, the trim pumps settle it faster.
	Tank = FMath::FInterpConstantTo(Tank, Lift, Dt, FMath::IsNearlyZero(Lift) ? 1.2 : 0.6);
	Out.Up = Toward(Now.Up, PlanetFleet::Dive(FMath::Abs(Tank) < 0.02 ? 0.0 : Tank, Depth, Room), 1.3, Dt);

	const double Way = FMath::Clamp(FMath::Abs(Now.Ahead) / 300.0, 0.25, 1.0) * (Now.Ahead < -10.0 ? -1.0 : 1.0);
	Out.Yaw = Toward(Now.Yaw, Steer * FMath::DegreesToRadians(26.0) * Way, 1.1, Dt);
	Out.Aside = Skid(Now.Aside, Now.Yaw, Now.Ahead, 1.6, Dt);
	Out.Pitch = Toward(Now.Pitch, FMath::Clamp(FMath::Atan2(Now.Up, FMath::Max(FMath::Abs(Now.Ahead), 700.0)), -0.45, 0.45), 1.5, Dt);
	Out.Roll = Toward(Now.Roll, Now.Yaw * Now.Ahead / 980.0 * 0.4, 1.5, Dt);
	return Out;
}

double PlanetHandling::Skid(double Aside, double YawRate, double Ahead, double Hold, double Dt)
{
	// Exact for a steady turn, whatever the length of the frame.
	return Toward(Aside, -YawRate * Ahead / Hold, Hold, Dt);
}

double PlanetHandling::WantedTilt(bool bFlying, double Ahead)
{
	return bFlying ? 1.0 - FMath::SmoothStep(700.0, 2600.0, FMath::Abs(Ahead)) : 0.0;
}

bool PlanetHandling::WantsGear(bool bFlying, double Ahead, double Clearance)
{
	return bFlying ? Clearance < 600.0 && FMath::Abs(Ahead) < 1500.0 : FMath::Abs(Ahead) < 150.0;
}

double PlanetHandling::WantedFlaps(double Speed, double Stall)
{
	return 1.0 - FMath::SmoothStep(Stall * 1.5, Stall * 2.2, Speed);
}
