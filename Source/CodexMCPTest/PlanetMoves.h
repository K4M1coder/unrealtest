#pragma once

#include "CoreMinimal.h"

/** Pure movement rules (docs/specs/deplacements.md). Units: cm, s. */
namespace PlanetMoves
{
	constexpr double SlideEntrySpeed = 420.0;
	constexpr double SlideExitSpeed = 250.0;
	constexpr double SlideMaxSpeed = 2200.0;
	constexpr double SwimDraft = 100.0;        // depth of the feet when swimming flat
	constexpr double SwimIdleDraft = 136.0;    // treading water upright: the sea at the shoulder blades
	constexpr double BreathSeconds = 30.0;
	constexpr double SpaceAltitude = 60000.0;  // EVA starts
	constexpr double ZeroGAltitude = 80000.0;  // no gravity above

	/** One slide step: the slope pulls, Wish turns the heading without adding speed. */
	FVector SlideStep(const FVector& Velocity, const FVector& FloorNormal, const FVector& Wish, double Dt);

	/** Velocity after kicking off a wall whose normal points away from it. */
	FVector WallBounce(const FVector& Velocity, const FVector& WallNormal);

	constexpr double DriftGripShare = 0.4;     // rear grip left with the handbrake on
	constexpr double DriftRecovery = 0.6;      // seconds to grip again

	/** Share of the normal rear tyre grip: lost at once on the handbrake, regained progressively. */
	double DriftGrip(double Grip, bool bHandbrake, double Dt);

	/**
	 * Fast travel (R85): the plane's speeds are those of a 3 km planet; on a bigger one they grow with the square root of the
	 * radius (1 at 3 km, 3.2 at 30 km, 5.8 at 100 km), up to 8, so that a crossing does not take a quarter of an hour.
	 */
	double CruiseScale(double Radius);

	/** How deep the feet sit while floating: flat when stroking, upright otherwise. */
	double FloatDraft(bool bStroking);

	/** Feet is the height of the feet above the sea: true once the head is under. */
	bool HeadUnder(double Feet);

	/** Remaining breath, 0..1. */
	double Breathe(double Breath, bool bUnderwater, double Dt);

	/** Share of normal gravity felt at this altitude, 0..1. */
	double GravityShare(double Altitude);

	/** Speed factor of the hybrid in flight, by its height above the start of space (cm): 1 below, growing above. */
	constexpr double MaxClimbScale = 30.0;
	double ClimbScale(double AboveSpace);

	/** Vertical speed of the hybrid in flight, cm/s: gentle near the ground, a quarter of the height more each second above. */
	double LiftSpeed(double Clearance);
}
