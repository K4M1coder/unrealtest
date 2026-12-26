#pragma once

#include "CoreMinimal.h"

/**
 * A place anywhere in the galaxy: a whole sector and a position inside it, in cm.
 * A double alone steps by centimetres beyond a few hundred million kilometres.
 */
struct FUniversePosition
{
	/** Edge of a sector, cm (100 million km): a double still steps by 0.002 cm at its far side. */
	static constexpr double SectorSize = 1.0e13;

	FInt64Vector Sector = FInt64Vector(0, 0, 0);
	FVector Local = FVector::ZeroVector;

	/** Moves by Offset cm, keeping Local inside its sector. */
	UNREALMCPTEST_API FUniversePosition Moved(const FVector& Offset) const;

	/** The way from this place to Other, cm: exact when they are close, however far from the centre. */
	UNREALMCPTEST_API FVector To(const FUniversePosition& Other) const;
};

/** How far to move the world so that Pivot comes back to the origin, once it has strayed beyond Limit. */
UNREALMCPTEST_API FVector PlanetRebaseShift(const FVector& Pivot, double Limit);
