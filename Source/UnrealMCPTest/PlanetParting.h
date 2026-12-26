#pragma once

#include "CoreMinimal.h"

/**
 * Plants pushed aside by whatever stands or moves among them, and springing back behind it (docs/specs/vegetation-ecartee.md).
 * Patches are kept in planet space, so that they stay put when the planet turns; the vegetation materials read them
 * (CODE in build_wind.py). A body holds one patch; as it moves on it lets go of it and takes another.
 */
struct UNREALMCPTEST_API FPlanetParting
{
	/** As many as the materials read: Part0 to Part11. */
	static constexpr int32 Count = 12;

	struct FPatch
	{
		FVector Local = FVector::ZeroVector;   // on the ground, planet space, cm
		FVector From = FVector::ZeroVector;    // where the body took it
		double Radius = 0.0;                   // cm; 0: free
		double Left = 0.0;                     // when it was let go, s
		uint32 Owner = 0;
		bool bHeld = false, bSeen = false;
	};
	TStaticArray<FPatch, Count> Patches;

	/** Tells that a body stands there. Call for every body, nearest first, then Step. */
	void Touch(uint32 Owner, const FVector& Local, double Radius, double Time);
	/** Lets go of the patches of the bodies not told since the last call. */
	void Step(double Time);

	/** How far down plants are, that long after the body left: 1 pushed, 0 upright, a little under 0 as they swing past. */
	static double Press(double Age, double Radius);
	/** What the materials read in W: the radius in whole cm, then the press. Zero: no patch. */
	static float Pack(const FPatch& Patch, double Time);
	/** The radius and the press of a packed value, as the material unpacks it. */
	static FVector2D Unpack(float W);
};
