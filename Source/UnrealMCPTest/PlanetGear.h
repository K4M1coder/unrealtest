#pragma once

#include "CoreMinimal.h"

/** What the explorer holds (R146, R147): axe, bow, fishing rod, torch, and the camp fire. Pure rules and gestures: no engine object. */
namespace PlanetGear
{
	enum class EGear : uint8 { None, Axe, Bow, Rod, Count };
	UNREALMCPTEST_API const TCHAR* NameOf(EGear Gear);
	UNREALMCPTEST_API EGear After(EGear Gear);

	/** The arms, from the middle of the shoulders: X where one aims, Y right, Z up, cm. Index 0 is the left side. */
	struct FArms
	{
		FVector Hands[2] = { FVector::ZeroVector, FVector::ZeroVector };
		FVector Elbows[2] = { FVector(0.0, -45.0, -30.0), FVector(0.0, 45.0, -30.0) };   // where they point
		/** Of what the hand holds: along it, from the little finger to the thumb, and away from the wrist. */
		FVector Shaft[2] = { FVector::ForwardVector, FVector::ForwardVector };
		FVector Fingers[2] = { FVector(0.0, 0.0, -1.0), FVector(0.0, 0.0, -1.0) };
		/** 1: the arm is ours; 0: the clip that plays has it. */
		double Hold[2] = { 0.0, 0.0 };
		/** Fingers closed on something. */
		double Grip[2] = { 0.0, 0.0 };
		/** Of the chest, degrees: to the right, and forwards. The head stays on the view. */
		double Turn = 0.0, Lean = 0.0;
	};
	UNREALMCPTEST_API FArms Blend(const FArms& A, const FArms& B, double Share);
	/** Only the fingers closed on it: the arms swing as they walk. */
	UNREALMCPTEST_API FArms Carry(EGear Gear);

	// The axe (R146).
	inline constexpr double SwingLength = 1.05, SwingImpact = 0.46;
	/** Up over the right shoulder, down into the trunk, held there, and back. Time: seconds since it started. */
	UNREALMCPTEST_API FArms Swing(double Time);
	/** Where the right hand holds the handle, cm from its end: near the head to walk, near the end to strike. */
	UNREALMCPTEST_API double Grasp(double Time);
	/** Blows to cut a trunk this thick, m; and logs in one this high, m. */
	UNREALMCPTEST_API int32 Blows(double Thickness);
	UNREALMCPTEST_API int32 Logs(double Length);

	// The bow (R146).
	inline constexpr double DrawLength = 0.85, FullDraw = 68.0, ArrowSpeed = 5200.0;
	/** Share 0: the string at rest; 1: at the cheek. */
	UNREALMCPTEST_API FArms Draw(double Share);
	/** The string gives little at the start of the draw. Below a third of it the arrow is not let go. */
	UNREALMCPTEST_API double Launch(double Share);
	struct FArrow
	{
		FVector Place = FVector::ZeroVector, Speed = FVector::ZeroVector;   // cm, cm/s
	};
	/** Falls, and loses a little to the air. Down: where weight pulls, cm/s2. */
	UNREALMCPTEST_API void Fly(FArrow& Arrow, const FVector& Down, double Air, double Dt);
	/** Arrows it takes, by the size of the animal, cm. */
	UNREALMCPTEST_API int32 Arrows(double SizeCm);

	// The rod (R146).
	inline constexpr double CastLength = 1.1, CastRelease = 0.52;
	UNREALMCPTEST_API FArms Cast(double Time);
	/** Line out: the rod bends back with the tension, 0..1; the left hand turns the reel, Crank in turns, while Reeling. */
	UNREALMCPTEST_API FArms Fish(double Tension, double Crank, double Reeling);
	enum class EFishing : uint8 { Idle, Flying, Waiting, Bite, Fight, Landed, Lost };
	struct UNREALMCPTEST_API FFishing
	{
		EFishing Phase = EFishing::Idle;
		/** Seconds in this phase. */
		double Time = 0.0;
		/** Line out, m, and how hard it is pulled, 0..1: at 1 it snaps. */
		double Line = 0.0, Tension = 0.0;
		/** Of the fish, 0..1: how hard it pulls right now. */
		double Pull = 0.0;
		void Throw();
		/** The float is on the water, this far, m. */
		void Afloat(double Away, int32 Seed);
		/** bReel: held; bStrike: just pressed. bFish: something lives there. */
		void Step(bool bReel, bool bStrike, bool bFish, double Dt);
		bool IsOut() const { return Phase >= EFishing::Flying && Phase <= EFishing::Fight; }
	private:
		void Go(EFishing To) { Phase = To; Time = 0.0; }
		double Bites = 8.0, Slack = 0.0, Beat = 0.0;
	};

	// The torch (R147).
	UNREALMCPTEST_API FArms Lamp();

	// The camp fire (R147).
	inline constexpr int32 FireLogs = 3;
	/** Seconds one log burns in the dry. */
	inline constexpr double LogBurns = 110.0;
	/** What is left to burn after Dt; Rain 0..1 drowns it. */
	UNREALMCPTEST_API double Burn(double Fuel, double Rain, double Dt);
	/** Height of the flames, 0..1: they take a few seconds to catch, and die down to embers. */
	UNREALMCPTEST_API double Flames(double Fuel, double Age);
	/** Unsteady light, around 1. */
	UNREALMCPTEST_API double Flicker(double Time);

	/** What the animation layer needs. */
	struct FPose
	{
		FArms Arms;
		/** The axes of FArms in the space of the mesh. */
		/** 1: the chest makes up for the aim beside the way of the hips; 0: only for what the arms could not reach. */
		double Twist = 0.0;
		FVector Ahead = FVector::ForwardVector, Right = FVector::RightVector, Up = FVector::UpVector;
		bool IsSet() const { return Arms.Hold[0] + Arms.Hold[1] + Arms.Grip[0] + Arms.Grip[1] > 0.01; }
	};
}
