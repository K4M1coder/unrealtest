#pragma once

#include "CoreMinimal.h"
#include "PlanetCraft.h"

/** How someone sits in each machine: hands on the controls, feet on the pedals (D9). Pure: no engine object. */
namespace PlanetRider
{
	/** In the space of the machine: X ahead, Y right. Index 0 is the left side. */
	struct FHold
	{
		FVector Hands[2];     // wrists
		FVector Feet[2];      // ankles
		double Lean = 0.0;    // of the chest, degrees ahead
		/** What each hand closes on: the way of the thumb along it, the way of the fingers before they close, and how much they do. */
		FVector Shaft[2] = { FVector::UpVector, FVector::UpVector }, Fingers[2] = { FVector::ForwardVector, FVector::ForwardVector };
		double Grip[2] = { 0.0, 0.0 };
		/** Puts a hand around Centre: the wrist goes where that takes it. */
		void Take(int32 Hand, const FVector& Centre, const FVector& Along, const FVector& Ahead);
	};

	/** Seat: where the pelvis rests. Turn: angle of the cranks of the bicycle, rad. FootDown 1: stopped on two wheels, the left foot on the ground. */
	UNREALMCPTEST_API FHold Hold(EPlanetCraftKind Kind, const FVector& Seat, double Turn, double FootDown = 0.0);
	/** A car whose controls are not known: the usual places, from the seat. */
	UNREALMCPTEST_API FHold InCar(const FVector& Seat);

	/** Middle joint of a limb that reaches for Goal: bends towards Pole. Goal is brought within reach. */
	UNREALMCPTEST_API FVector Bend(const FVector& Root, double Upper, double Lower, FVector& Goal, const FVector& Pole);

	/** What the animation layer needs, in the space of the skeletal mesh. */
	struct FPose
	{
		double Weight = 0.0;
		FVector Hands[2], Elbows[2], Feet[2], Knees[2];   // elbows and knees: where they point
		FVector Seat = FVector::ZeroVector;               // where the pelvis rests, whatever the clip below
		FVector Right = FVector::RightVector;             // axis of the lean
		double Lean = 0.0;
		FVector Shaft[2], Fingers[2];                     // as in FHold
		double Grip[2] = { 0.0, 0.0 };
	};
	/** ToMesh: from the machine to the mesh. */
	UNREALMCPTEST_API FPose Pose(const FHold& Hold, const FVector& Seat, const FTransform& ToMesh, double Weight);

	/** Getting in and out: the body travels from where it was to where it must be, in Length seconds, over what is in the way. */
	struct UNREALMCPTEST_API FGlide
	{
		FTransform From;
		double Time = 0.0, Length = 0.0;
		bool IsActive() const { return Time < Length; }
		void Start(const FTransform& Where, const FTransform& Goal);
		/** Share of the way done, eased. */
		double Share() const;
		FTransform At(const FTransform& Goal) const;
	};

	/** A whole body, in the space of the machine: 0 is the left side. */
	struct FStance
	{
		FVector Pelvis = FVector::ZeroVector;
		FVector Feet[2], Hands[2];
		double Lean = 0.0;
	};
	/** How one gets into a machine (T060). */
	struct FWayIn
	{
		/** From the middle of the machine to who stands beside it, cm. */
		double Aside = 130.0;
		/** What the hips pass over, cm, and how far the head ducks under the roof, degrees. */
		double Over = 4.0, Duck = 26.0;
		double Length = 1.5;
		/** A leg goes over the saddle. */
		bool bAstride = false;
	};
	UNREALMCPTEST_API FWayIn WayIn(EPlanetCraftKind Kind);
	/** On foot, upright, the soles Under the hips. */
	UNREALMCPTEST_API FStance Upright(const FVector& Pelvis, double Under);
	UNREALMCPTEST_API FStance Seated(const FHold& Hold, const FVector& Seat);
	/** The body between the ground (0) and the seat (1): one foot, then the other, a hand on the machine. Getting out is the same way back. */
	UNREALMCPTEST_API FStance Step(const FStance& Stand, const FStance& Sat, const FWayIn& Way, double Share);
	UNREALMCPTEST_API FPose Pose(const FStance& Stance, const FTransform& ToMesh, double Weight);
	/** Where to walk next to reach To without going through Body; flat, in the space of the machine. */
	UNREALMCPTEST_API FVector2D Route(const FVector2D& From, const FVector2D& To, const FBox2D& Body);
}
