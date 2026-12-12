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
