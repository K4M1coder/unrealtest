#pragma once

#include "CoreMinimal.h"
#include "PlanetCover.h"

struct FPlanetShape;

/**
 * The sea state on the shores (docs/specs/rouleaux.md): height of the rollers and mean slope of the bed. Read on a lattice
 * of the whole planet and blended in between, so that two squares of sea agree along their common edge (T248).
 */
namespace PlanetRollers
{
	struct FSea
	{
		float Hs = 0.f;        // offshore height, cm; 0: no roller
		float Slope = 0.05f;   // mean slope of the bed, the phase of the rollers keeps near it
	};

	/** Period of the swell, s: one for a whole world, as a swell keeps its period all the way to the beach. */
	UNREALMCPTEST_API double Period(const FPlanetShape& Shape);
	/** Longest stretch of water the wind crosses to reach this place, cm. Ground of the shore itself is stepped over. */
	UNREALMCPTEST_API double Fetch(const FPlanetShape& Shape, const FVector& Dir);
	UNREALMCPTEST_API FSea NodeAt(const FPlanetShape& Shape, const FVector& Dir);

	/** Share of the foam the crests keep, from 0 to 1. Their phase follows sqrt(depth) / slope: on an even bed they stand one wave
	 *  apart. Where the bed really falls (Steepest) faster than the slope they follow, or this slope turns quickly (Turn, per cm),
	 *  they crowd: a map along the isobaths on a gentle bed (T172), a comb down the bank of a channel (T251). */
	UNREALMCPTEST_API double Apart(double DepthCm, double Slope, double Steepest, double Turn);

	/** The sea over one square of the planet. */
	class UNREALMCPTEST_API FField
	{
	public:
		FField(const FPlanetShape& InShape, const FPlanetKey& Key);
		/** S and T from 0 to 1 across the square, Dir the same place. */
		FSea At(double S, double T, const FVector& Dir) const;
	private:
		const FPlanetShape& Shape;
		FSea Nodes[4];
		double Share = 1.0, FromS = 0.0, FromT = 0.0;   // where the square lies in its lattice cell
	};
}
