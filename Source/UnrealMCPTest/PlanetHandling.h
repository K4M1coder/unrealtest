#pragma once

#include "CoreMinimal.h"

/** How the machines that do not roll answer their controls (docs/specs/conduite-vehicules.md). Pure: no engine object.
 *  cm, cm/s, rad. Ahead along the nose, Aside to the right; Yaw positive to the right, Pitch nose up, Roll to the right. */
namespace PlanetHandling
{
	/** What the controls really do at this moment; the moving parts show it. -1..1, or 0..1 where said. */
	struct FControls
	{
		double Steer = 0.0, Pitch = 0.0, Roll = 0.0, Yaw = 0.0, Throttle = 0.0, Lift = 0.0;
		double Flaps = 0.0;    // 0..1
		double Gear = 1.0;     // 1: down
		double Tilt = 0.0;     // 1: the engines blow downwards
		double Stand = 1.0;    // 1: resting on its stand
		double Door = 0.0;     // 1: open
	};

	struct FMotion
	{
		double Ahead = 0.0, Aside = 0.0, Up = 0.0;
		double Yaw = 0.0;      // rad/s
		double Pitch = 0.0, Roll = 0.0;
	};

	/** Share of the hull carried by its speed rather than by its volume, 0..1. */
	UNREALMCPTEST_API double Planing(double Ahead);
	/** The boat: outboard engine that steers by its push, hull that climbs on its bow wave then planes, and skids in the turns. Up is not touched. */
	UNREALMCPTEST_API FMotion Sail(const FMotion& Now, double Throttle, double Steer, bool bBoost, double Dt);

	/** The helicopter: goes where it leans, keeps its way when the nose turns; hands off it comes back to a hover.
	 *  Lift -1..1; Air 0..1: what the rotor can hold; Clearance: height over the ground. */
	UNREALMCPTEST_API FMotion Hover(const FMotion& Now, double Throttle, double Steer, double Lift, bool bBoost, double Air, double Clearance, double Gravity, double Dt);

	/** The submarine: Tank -1 (full) .. 1 (blown) follows Lift slowly, the hull follows the tank. Depth of the pivot, Room under the keel. */
	UNREALMCPTEST_API FMotion Dive(const FMotion& Now, double& Tank, double Throttle, double Steer, double Lift, bool bBoost, double Depth, double Room, double Dt);

	/** The ship on its downward engines (R117): goes ahead, back and to both sides without turning, turns on the spot, climbs; hands off it
	 *  stops and holds its place and its height. Asked to go while it stands, it lifts to walk height first; asked nothing near the ground it stays
	 *  up, and sets down softly when told to go down. Climb is its best rate up here, cm/s. */
	UNREALMCPTEST_API FMotion Vtol(const FMotion& Now, double Throttle, double Side, double Turn, double Lift, bool bBoost, double Clearance, double Climb, double Dt);
	/** Height it keeps by itself when it moves close to the ground, cm. */
	constexpr double WalkHeight = 100.0;

	/** The ship on six axes: its way in its own frame (X ahead, Y right, Z up, cm/s) follows what is asked of each (-1..1) and stops when nothing is.
	 *  Scale widens speeds and pushes alike, far up. */
	UNREALMCPTEST_API FVector Thrust(const FVector& Now, const FVector& Asked, bool bBoost, double Scale, double Dt);
	/** Water around the ship (R142): Soak 0..1, share of the hull under it. The drag of a 30 t hull, 7.5e-4 of v2 per cm: its engines take it to
	 *  30 knots, 40 with the afterburner; whatever faster it comes in with is gone within its own length or two. */
	UNREALMCPTEST_API FVector Soaked(const FVector& Now, double Soak, double Dt);
	/** Share of the hull under water; Depth: of the keel under the surface. */
	UNREALMCPTEST_API double Soak(double Depth);
	/** Its way up or down once it touches the water, cm/s. Hands off half in, it comes to float on its own; deep, it holds its depth. Never below Deepest. */
	UNREALMCPTEST_API double Float(double Up, double Lift, double Depth, double Dt);
	/** Height of the hull; how deep its keel lies when it floats; the depth its hull holds, cm. */
	constexpr double HullHeight = 320.0, FloatDraft = 110.0, Deepest = 30000.0;
	/** Its rates about its own axes, rad/s: X yaw to the right, Y nose up, Z roll to the right. Hands off it keeps its attitude, whatever that is. */
	UNREALMCPTEST_API FVector Spin(const FVector& Now, const FVector& Asked, double Dt);
	/** A mouse has no position: its moves push a stick that comes back to the middle by itself. */
	UNREALMCPTEST_API FVector2D MouseStick(const FVector2D& Now, const FVector2D& Moved, double Dt);

	/** What burns at each outlet of the ship, 0..1 (R118). Idle engines only glow. */
	struct FBurn
	{
		double Nacelle = 0.0;   // the two engines that swing
		double Main = 0.0;      // the nozzle at the tail
		double Belly = 0.0;     // the four lift jets
		double After = 0.0;     // afterburner of the main nozzle and of the engines
	};
	UNREALMCPTEST_API FBurn Burn(bool bDriven, double Tilt, double Throttle, double Lift, bool bBoost);

	/** Sideways way of a machine nothing holds to the ground: what a turn leaves behind, and what rubs it off (1/s). */
	UNREALMCPTEST_API double Skid(double Aside, double YawRate, double Ahead, double Hold, double Dt);

	/** Where the engines of the hybrid point: 1 down (VTOL, or slow in flight), 0 back to fly fast. In VTOL they lean a little into the way. */
	UNREALMCPTEST_API double WantedTilt(bool bFlying, double Ahead);
	/** Its legs: out when slow and near the ground. */
	UNREALMCPTEST_API bool WantsGear(bool bFlying, double Ahead, double Clearance);
	/** The plane: flaps out when slow, they lower the speed at which it stalls. */
	UNREALMCPTEST_API double WantedFlaps(double Speed, double Stall);
}
