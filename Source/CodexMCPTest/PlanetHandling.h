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
	CODEXMCPTEST_API double Planing(double Ahead);
	/** The boat: outboard engine that steers by its push, hull that climbs on its bow wave then planes, and skids in the turns. Up is not touched. */
	CODEXMCPTEST_API FMotion Sail(const FMotion& Now, double Throttle, double Steer, bool bBoost, double Dt);

	/** The helicopter: goes where it leans, keeps its way when the nose turns; hands off it comes back to a hover.
	 *  Lift -1..1; Air 0..1: what the rotor can hold; Clearance: height over the ground. */
	CODEXMCPTEST_API FMotion Hover(const FMotion& Now, double Throttle, double Steer, double Lift, bool bBoost, double Air, double Clearance, double Gravity, double Dt);

	/** The submarine: Tank -1 (full) .. 1 (blown) follows Lift slowly, the hull follows the tank. Depth of the pivot, Room under the keel. */
	CODEXMCPTEST_API FMotion Dive(const FMotion& Now, double& Tank, double Throttle, double Steer, double Lift, bool bBoost, double Depth, double Room, double Dt);

	/** Sideways way of a machine nothing holds to the ground: what a turn leaves behind, and what rubs it off (1/s). */
	CODEXMCPTEST_API double Skid(double Aside, double YawRate, double Ahead, double Hold, double Dt);

	/** Where the engines of the hybrid point: 1 down to hover, 0 back to fly on its wings or ride its cushion. */
	CODEXMCPTEST_API double WantedTilt(bool bFlying, double Ahead);
	/** Its legs: out when slow and near the ground. */
	CODEXMCPTEST_API bool WantsGear(bool bFlying, double Ahead, double Clearance);
	/** The plane: flaps out when slow, they lower the speed at which it stalls. */
	CODEXMCPTEST_API double WantedFlaps(double Speed, double Stall);
}
