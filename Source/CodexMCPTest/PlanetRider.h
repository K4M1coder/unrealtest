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
	};

	/** Seat: where the pelvis rests. Turn: angle of the cranks of the bicycle, rad. FootDown 1: stopped on two wheels, the left foot on the ground. */
	CODEXMCPTEST_API FHold Hold(EPlanetCraftKind Kind, const FVector& Seat, double Turn, double FootDown = 0.0);
	/** A car whose controls are not known: the usual places, from the seat. */
	CODEXMCPTEST_API FHold InCar(const FVector& Seat);

	/** Middle joint of a limb that reaches for Goal: bends towards Pole. Goal is brought within reach. */
	CODEXMCPTEST_API FVector Bend(const FVector& Root, double Upper, double Lower, FVector& Goal, const FVector& Pole);

	/** What the animation layer needs, in the space of the skeletal mesh. */
	struct FPose
	{
		double Weight = 0.0;
		FVector Hands[2], Elbows[2], Feet[2], Knees[2];   // elbows and knees: where they point
		FVector Seat = FVector::ZeroVector;               // where the pelvis rests, whatever the clip below
		FVector Right = FVector::RightVector;             // axis of the lean
		double Lean = 0.0;
	};
	/** ToMesh: from the machine to the mesh. */
	CODEXMCPTEST_API FPose Pose(const FHold& Hold, const FVector& Seat, const FTransform& ToMesh, double Weight);

	/** Getting in and out: the body travels from where it was to where it must be, in Length seconds, over what is in the way. */
	struct CODEXMCPTEST_API FGlide
	{
		FTransform From;
		double Time = 0.0, Length = 0.0;
		bool IsActive() const { return Time < Length; }
		void Start(const FTransform& Where, const FTransform& Goal);
		/** Share of the way done, eased. */
		double Share() const;
		FTransform At(const FTransform& Goal) const;
	};
}
