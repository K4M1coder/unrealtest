#pragma once

#include "CoreMinimal.h"

/** Pure level-of-detail rules (docs/specs/niveaux-de-detail.md). Units: cm, s, radians. */
namespace PlanetDetail
{
	/**
	 * True when a patch cannot be seen: its whole angular extent is beyond the horizon, even for its
	 * highest possible point. Heights are above sea level.
	 */
	bool IsBelowHorizon(const FVector& PatchDir, double PatchHalfAngle, const FVector& ViewerDir,
		double ViewerHeight, double MaxRelief, double Radius);

	/**
	 * Distance from the viewer to a square of the ground, taken at the square's true height: the viewer is
	 * level with it when his altitude lies between its lowest and highest ground (docs/specs/planete-100km.md,
	 * step 1). Measured to the sea-level centre, a summit stood on would count its own height as distance and
	 * the ground under the feet would stay coarse, without collision. TileSize is the side of the square.
	 */
	double TileDistance(const FVector& View, const FVector& TileDir, double Radius, double LowestGround,
		double HighestGround, double TileSize);

	/** Lowers the detail factor when frames are too slow, raises it back slowly. */
	struct FGovernor
	{
		static constexpr double BudgetMs = 16.7;
		static constexpr double Step = 0.15;
		static constexpr double MinFactor = 0.4;

		double Factor = 1.0;
		double Over = 0.0;
		double Under = 0.0;

		void Update(double FrameMs, double Dt);
	};
}
