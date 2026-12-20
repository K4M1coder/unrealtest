#pragma once

#include "CoreMinimal.h"
#include "PlanetCraft.h"

/** What each machine of the fleet is made of and how it answers (docs/specs/parc-vehicules.md). Pure: no engine object. */
namespace PlanetFleet
{
	/** A part that turns: a wheel with the road, a propeller with the engine. */
	struct FTurning
	{
		const TCHAR* Mesh = nullptr;
		FVector Place = FVector::ZeroVector;
		/** Wheels: radius, cm. Propellers: 0. */
		double Radius = 0.0;
		/** Propellers: the axis they turn about, and turns per second at full speed. */
		FVector Axis = FVector::RightVector;
		double Turns = 0.0;
		/** Front wheels follow the handlebar. */
		bool bSteers = false;
	};

	struct FMachine
	{
		const TCHAR* Mesh = nullptr;
		const TCHAR* Name = nullptr;
		/** Where the pelvis of the driver rests, from the pivot. */
		FVector Seat = FVector::ZeroVector;
		TArray<FTurning> Turning;
		/** Top speeds, cm/s: ordinary, and with the boost key. */
		double Cruise = 0.0, Sprint = 0.0;
		/** cm/s2. */
		double Push = 0.0, Brake = 0.0;
		/** Distance between the axles, cm: how tight it turns. 0: not a road machine. */
		double Wheelbase = 0.0;
		/** Widest angle of the front wheels, degrees. */
		double Lock = 0.0;
		/** Leans into the turns, like everything on two wheels. */
		bool bLeans = false;
		/** Metres from the arrival, and whether it waits on the water. */
		double Distance = 0.0;
		bool bWater = false;
		/** Water it needs where it waits, cm. */
		double Depth = 250.0;
	};

	/** Null for the machines that are not of this fleet (boat, plane, hybrid). */
	CODEXMCPTEST_API const FMachine* Find(EPlanetCraftKind Kind);
	/** Seat and turning parts of every machine, the boat, the plane and the hybrid included. */
	CODEXMCPTEST_API const FMachine* Fit(EPlanetCraftKind Kind);
	/** Those of the fleet, in the order they are parked. */
	CODEXMCPTEST_API TArrayView<const EPlanetCraftKind> Kinds();

	struct FRoad
	{
		double Speed = 0.0;      // cm/s, along the nose
		double YawRate = 0.0;    // rad/s, positive to the right
		double Lean = 0.0;       // rad, positive to the right
	};

	/** One step on the ground. Throttle and Steer -1..1; Slope: sine of the climb ahead; WaterCm: depth under the wheels. */
	CODEXMCPTEST_API FRoad Roll(const FMachine& Machine, const FRoad& Now, double Throttle, double Steer, bool bSprint, double Slope, double WaterCm, double Gravity, double Dt);

	/** Vertical speed of the submarine, cm/s: holds its depth, never out of the water nor into the bottom.
	 *  Depth: of its pivot under the surface; Room: water left under its keel. Afloat it shows its deck. */
	CODEXMCPTEST_API double Dive(double Lift, double Depth, double Room);
	/** Depth of the pivot of the submarine when it floats, cm. */
	constexpr double Afloat = 60.0;
}
