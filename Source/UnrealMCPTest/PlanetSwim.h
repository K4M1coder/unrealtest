#pragma once

#include "CoreMinimal.h"

class UCharacterMovementComponent;

/** What the swimming body should be doing (docs/specs/nage.md). Units: cm, s, degrees. */
namespace PlanetSwim
{
	constexpr double StrokeStart = 80.0;       // cm/s through the water
	constexpr double StrokeStop = 40.0;
	constexpr double CruiseSpeed = 260.0;
	constexpr double SprintSpeed = 420.0;
	constexpr double CycleLength = 220.0;      // travelled in one stroke cycle
	constexpr double BreastLength = 300.0;     // the breaststroke glides
	constexpr double CrawlLength = 320.0;      // at a sprint: faster arms and legs only look frantic
	constexpr double TreadingRate = 0.5;       // cycles per second at least
	constexpr double MaxRoll = 30.0;
	constexpr double DiveSpeed = 120.0;        // vertical speed that tips the body at the surface
	constexpr double MaxStrokeRoll = 30.0;     // of the shoulders, with each arm
	constexpr double MaxLookYaw = 50.0;
	constexpr double MaxLookPitch = 30.0;
	constexpr double MaxLegSwing = 15.0;
	constexpr double HeadingSpeed = 60.0;      // cm/s over the water: slower, the body keeps its heading

	struct FInput
	{
		FVector Velocity = FVector::ZeroVector;    // relative to the water: the current is already taken off
		FVector Up = FVector::UpVector;
		double SlopeForward = 0.0;                 // rise of the swell per cm ahead
		double SlopeRight = 0.0;                   // and to the right
		double TurnRate = 0.0;                     // degrees per second, positive to the right
		bool bHeadUnder = false;
		bool bInWater = true;
		double LookYaw = 0.0;                      // of the view against the body, positive to the right
		double LookPitch = 0.0;                    // and above it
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
		double LookYaw = 0.0;       // of the head, positive to the right
		double LookPitch = 0.0;
		double LegSwing = 0.0;      // of the trailing legs, positive to the right
		double Crawl = 0.0;         // 0 breaststroke, 1 crawl
		double Wet = 0.0;           // how far the limbs are the swim's
	};

	/** The body as the clip poses it, in mesh space: hips to neck, and left shoulder to right. */
	struct FBody
	{
		FVector Axis = FVector::UpVector;
		FVector Right = -FVector::ForwardVector;
	};

	/** Where the limbs point: each a direction told as (outwards, towards the head, towards the belly), unit length. Left then right. */
	struct FLimbs
	{
		FVector Upper[2], Fore[2], Thigh[2], Shin[2];
		double Toes[2] = { 0.0, 0.0 };   // degrees the feet are pointed
		double Rise = 0.0;               // degrees the chest comes up to breathe
	};

	/** The limbs at this point of the stroke: treading, breaststroke and crawl, mixed by the gait. Continuous, and the same after a whole cycle. */
	UNREALMCPTEST_API FLimbs Limbs(const FState& State);

	/** Turns to add, in mesh space, each on one joint and carried by all that hangs from it. */
	struct FLayer
	{
		FQuat Hips = FQuat::Identity;
		FQuat Spine = FQuat::Identity;   // on each of the SpineBones
		FQuat Head = FQuat::Identity;    // on the neck and again on the head
		FQuat Legs = FQuat::Identity;    // on both thighs
	};
	constexpr int32 SpineBones = 5;

	/**
	 * Roll the shoulders owe to the arms, positive right side down. Reach: how far each hand is along the body
	 * from its shoulder, in arm lengths (1 stretched ahead, -1 along the hip).
	 */
	UNREALMCPTEST_API double ArmRoll(double ReachLeft, double ReachRight, double Gait);

	UNREALMCPTEST_API FLayer Layer(const FState& State, const FBody& Frame, double Roll);

	/** Local rotation of a joint after Turn (mesh space), Parent being its parent's mesh space rotation. */
	UNREALMCPTEST_API FQuat Turned(const FQuat& Local, const FQuat& Parent, const FQuat& Turn);

	UNREALMCPTEST_API FState Step(const FState& Before, const FInput& In, double Dt);

	/** Heading of the swimmer: turns towards the speed over the water, wherever the view looks. */
	UNREALMCPTEST_API FRotator Facing(const FRotator& Body, const FVector& Velocity, const FVector& Up, double Dt);

	/**
	 * Stops the movement component turning the body with the view. The character blueprint asks for it again
	 * every frame, so the swimmer repeats this after it; out of the water the blueprint has its way back.
	 */
	UNREALMCPTEST_API void ReleaseFromView(UCharacterMovementComponent& Move);

	/** Play rate of a clip holding one stroke cycle in Length seconds, so the arms keep pace with the speed. */
	UNREALMCPTEST_API double PlayRate(double Speed, double Length);

	/** The mesh placement (Base, in the body's space) turned about Pivot as the body dives, leans and rides. */
	UNREALMCPTEST_API FTransform Tilted(const FState& State, const FTransform& Base, const FVector& Pivot);
}
