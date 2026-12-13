#pragma once

#include "CoreMinimal.h"

/** What the swimming body should be doing (docs/specs/nage.md). Units: cm, s, degrees. */
namespace PlanetSwim
{
	constexpr double StrokeStart = 80.0;       // cm/s through the water
	constexpr double StrokeStop = 40.0;
	constexpr double CruiseSpeed = 260.0;
	constexpr double SprintSpeed = 420.0;
	constexpr double CycleLength = 220.0;      // travelled in one stroke cycle
	constexpr double TreadingRate = 0.5;       // cycles per second at least
	constexpr double MaxRoll = 30.0;
	constexpr double DiveSpeed = 120.0;        // vertical speed that tips the body at the surface

	struct FInput
	{
		FVector Velocity = FVector::ZeroVector;    // relative to the water: the current is already taken off
		FVector Up = FVector::UpVector;
		double SlopeForward = 0.0;                 // rise of the swell per cm ahead
		double SlopeRight = 0.0;                   // and to the right
		double TurnRate = 0.0;                     // degrees per second, positive to the right
		bool bHeadUnder = false;
	};

	struct FState
	{
		bool bStroking = false;
		double Gait = 0.0;          // 0 treading, 1 cruising, 2 sprinting
		double Pitch = 0.0;         // head down is negative
		double Roll = 0.0;
		double SurfacePitch = 0.0;
		double SurfaceRoll = 0.0;
		double Phase = 0.0;         // 0..1 of the stroke cycle
	};

	CODEXMCPTEST_API FState Step(const FState& Before, const FInput& In, double Dt);

	/** Play rate of a clip holding one stroke cycle in Length seconds, so the arms keep pace with the speed. */
	CODEXMCPTEST_API double PlayRate(double Speed, double Length);

	/** The mesh placement (Base, in the body's space) turned about Pivot as the body dives, leans and rides. */
	CODEXMCPTEST_API FTransform Tilted(const FState& State, const FTransform& Base, const FVector& Pivot);
}
