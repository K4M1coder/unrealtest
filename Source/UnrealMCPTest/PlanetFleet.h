#pragma once

#include "CoreMinimal.h"
#include "PlanetCraft.h"
#include "PlanetHandling.h"

/** What each machine of the fleet is made of and how it answers (docs/specs/parc-vehicules.md). Pure: no engine object. */
namespace PlanetFleet
{
	/** What moves a part. */
	enum class EMove : uint8
	{
		Road,       // wheels: the way done; held up by their suspension
		Crank,      // the pedals: the way done while someone pedals
		Engine,     // propellers and rotors
		Steer, Pitch, Roll, Yaw, Throttle, Lift,
		Stick,      // a stick that leans both ways
		Flaps,
		Legs,       // folds as the gear comes in
		Tilt,
		Stand,      // folds when one rides off
		Door,
		Pedals      // under the feet, with the yaw
	};

	/** A part that moves: a wheel, a propeller, a rudder, a door. */
	struct FTurning
	{
		const TCHAR* Mesh = nullptr;
		FVector Place = FVector::ZeroVector;
		/** Wheels: radius, cm. Propellers: 0. */
		double Radius = 0.0;
		/** Propellers: the axis they turn about, and turns per second at full speed. */
		FVector Axis = FVector::RightVector;
		double Turns = 0.0;
		/** Front wheels of a car follow the steering wheel (those of a bike hang on its fork). */
		bool bSteers = false;
		EMove By = EMove::Road;
		/** Degrees at full control; for a rotor, how far its disc leans. */
		double Swing = 0.0;
		/** The part it hangs on, by number: -1 the body. Place is given from the pivot of the machine all the same. */
		int32 On = -1;
		/** Travel of the suspension each way, cm. */
		double Travel = 0.0;
	};

	struct FMachine
	{
		const TCHAR* Mesh = nullptr;
		const TCHAR* Name = nullptr;
		/** Where the pelvis of the driver rests, from the pivot. */
		FVector Seat = FVector::ZeroVector;
		TArray<FTurning> Turning;
		/** The parts the left and the right hand hold. */
		int32 Grip[2] = { INDEX_NONE, INDEX_NONE };
		/** Its headlight, from the pivot; none: zero. */
		FVector Lamp = FVector::ZeroVector;
		/** Top speeds, cm/s: ordinary, and with the boost key. */
		double Cruise = 0.0, Sprint = 0.0;
		/** cm/s2. */
		double Push = 0.0, Brake = 0.0;
		/** Backwards, cm/s: two wheels are walked back. */
		double Back = 400.0;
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
	UNREALMCPTEST_API const FMachine* Find(EPlanetCraftKind Kind);
	/** Seat and turning parts of every machine, the boat, the plane and the hybrid included. */
	UNREALMCPTEST_API const FMachine* Fit(EPlanetCraftKind Kind);
	/** Those of the fleet, in the order they are parked. */
	UNREALMCPTEST_API TArrayView<const EPlanetCraftKind> Kinds();

	struct FRoad
	{
		double Speed = 0.0;      // cm/s, along the nose
		double YawRate = 0.0;    // rad/s, positive to the right
		double Lean = 0.0;       // rad, positive to the right
		double Slide = 0.0;      // cm/s to the right: the tail let go
		double Nose = 0.0;       // rad, positive up: weight thrown back or ahead
	};

	/** One step on the ground. Throttle and Steer -1..1; Slope: sine of the climb ahead; WaterCm: depth under the wheels. */
	UNREALMCPTEST_API FRoad Roll(const FMachine& Machine, const FRoad& Now, double Throttle, double Steer, bool bSprint, double Slope, double WaterCm, double Gravity, double Dt, bool bHandbrake = false);

	/** How a part stands for these controls, before its place. Angle: what it has turned so far (wheels, propellers). Most: no further than this, degrees (the hands do not follow a wheel all the way). */
	UNREALMCPTEST_API FQuat Turn(const FTurning& Part, const PlanetHandling::FControls& Controls, double Angle, double Most = 360.0);
	/** Where a part hangs from what carries it. */
	UNREALMCPTEST_API FVector From(const FMachine& Machine, int32 Part);

	/** Vertical speed of the submarine, cm/s: holds its depth, never out of the water nor into the bottom.
	 *  Depth: of its pivot under the surface; Room: water left under its keel. Afloat it shows its deck. */
	UNREALMCPTEST_API double Dive(double Lift, double Depth, double Room);
	/** Depth of the pivot of the submarine when it floats, cm. */
	constexpr double Afloat = 60.0;
}
