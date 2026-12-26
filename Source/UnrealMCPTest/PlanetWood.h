#pragma once

#include "CoreMinimal.h"

enum class EPlanetCraftKind : uint8;

/** What trees do to vehicles and vehicles to trees (docs/specs/contact-vegetation.md). SI units: m, kg, s, J, rad. */
namespace PlanetWood
{
	/** A standing tree, from its foot. */
	struct FTree
	{
		double Height = 0.0;
		/** Widest radius of the crown, and the height it starts at. */
		double Crown = 0.0;
		double CrownBase = 0.0;
	};

	/** The outside of a vehicle, heights from the lowest point of its hull. */
	struct FHull
	{
		double Mass = 1400.0;
		/** What it shows to the wind, m2. */
		double Area = 2.2;
		/** Half width, length ahead of the pivot, top. */
		double Half = 0.9, Front = 2.2, Top = 1.5;
		/** Wings or rotor: half span and height; 0: none. */
		double Span = 0.0, SpanAt = 0.0;
		/** Sudden loss of speed it stands, m/s. */
		double Hold = 11.0;
		/** Ground it rolls on before it leaves it, or after it touches it, m, and metres climbed per metre from there. 0: goes straight up. */
		double Run = 0.0, Climb = 0.0;
		/** Its driver sits in the open. */
		bool bOpen = false;

		double Reach() const { return FMath::Max(Half, Span); }
	};

	/** Share of the height the crown starts at, by species (name of the mesh). */
	UNREALMCPTEST_API double CrownShare(const FString& Mesh);
	/** Lies on the ground or is only a stump: it does not topple, it bursts (StrikeDead). */
	UNREALMCPTEST_API bool IsDeadWood(const FString& Mesh);
	UNREALMCPTEST_API const FHull& Hull(EPlanetCraftKind Kind);

	/** Thickness of the trunk at a height, m. */
	UNREALMCPTEST_API double Trunk(const FTree& Tree, double At);
	/** Energy it takes to break a trunk, J. */
	UNREALMCPTEST_API double BreakEnergy(double Thickness);

	/** Height the trunk is met at, or < 0 when nothing of the vehicle is in line with it. Side: from the middle of the vehicle to the
	 *  trunk, across its way; Foot: height of the lowest point of the hull over the foot of the tree. */
	UNREALMCPTEST_API double Meets(const FHull& Hull, const FTree& Tree, double Side, double Foot);

	struct FStrike
	{
		bool bBreaks = false;
		/** The tree falls (else it whips back, or holds). */
		bool bFalls = false;
		/** Speed left. */
		double Speed = 0.0;
	};
	/** Spent: what earlier blows have already taken out of the trunk, J. */
	UNREALMCPTEST_API FStrike Strike(const FHull& Hull, const FTree& Tree, double At, double Speed, double Spent = 0.0);
	/** What a blow that broke nothing leaves in the wood, J: the next ones start from there. A nudge only marks the bark. */
	UNREALMCPTEST_API double Wound(const FHull& Hull, double Speed);
	/** Thickness of a stump or of a lying trunk, m, from the size of its mesh, m. */
	UNREALMCPTEST_API double DeadThickness(const FVector& Size);
	/** The same blow against rotten wood of this thickness: it bursts or it holds. */
	UNREALMCPTEST_API FStrike StrikeDead(const FHull& Hull, double Thickness, double Speed, double Spent = 0.0);

	/** What a crown holds back. Share: of the vehicle inside; Arm: where it pulls from the middle, m, positive to the right. */
	struct FBrush
	{
		double Share = 0.0;
		double Arm = 0.0;
	};
	UNREALMCPTEST_API FBrush Brush(const FHull& Hull, const FTree& Tree, double Side, double Along, double Foot);
	/** Several crowns at once: never more than the whole vehicle. */
	UNREALMCPTEST_API FBrush Sum(const FBrush& A, const FBrush& B);

	struct FDrag
	{
		double Slow = 0.0;   // m/s2
		double Yaw = 0.0;    // rad/s2, positive to the right
		double Roll = 0.0;   // rad/s2, positive: the right side goes down
	};
	UNREALMCPTEST_API FDrag Drag(const FHull& Hull, const FBrush& Brush, double Speed);

	/** A cut tree falling about its foot. Angle from upright and its rate, rad; End: where the ground stops it. */
	struct UNREALMCPTEST_API FTopple
	{
		double Angle = 0.0, Rate = 0.0;
		bool bDown = false;
		void Step(double Height, double Gravity, double End, double Dt);
		/** Leant on by a vehicle Past metres beyond its foot, touching it At metres up: never less tilted than that. */
		void Push(double Past, double At, double End, double Dt);
	};

	/** The ground free ahead to take off or land. Everything is far enough while Length is not under Needed. */
	struct FStrip
	{
		double Length = TNumericLimits<double>::Max();
		double Needed = 0.0;
		bool IsClear() const { return Length >= Needed; }
	};
	/** Counts an obstacle: its foot Side metres across the way and Along metres ahead. Keeps the one that lacks most room.
	 *  What goes straight up only needs the place it stands on, all round. */
	UNREALMCPTEST_API void Count(FStrip& Strip, const FHull& Hull, const FTree& Tree, double Side, double Along);

	/** Speed lost from one tick to the next against something solid (rock, stump, ground), m/s; 0 when brakes explain it. */
	UNREALMCPTEST_API double Jolt(double Before, double After, double Dt);

	/** How far the foot of a cut tree has been dragged, m, Seconds after a blow at Speed m/s. */
	UNREALMCPTEST_API double Dragged(double Speed, double Height, double Seconds);

	/** Losses of speed add up and are forgotten within a second. */
	struct UNREALMCPTEST_API FStrain
	{
		double Taken = 0.0;
		/** True: more than the vehicle stands. */
		bool Take(double Loss, double Hold, double Dt);
	};
}
