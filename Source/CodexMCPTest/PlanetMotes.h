#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/** Things drifting in the air around the viewer: pollen, falling leaves, snow flakes, rain drops; under water, the fine debris of the sea. */
namespace PlanetMotes
{
	enum class EKind : uint8 { None, Pollen, Leaves, Snow, Rain, Marine };

	/** Falling weather uses them all, what drifts on a fair day only half. */
	constexpr int32 Count = 1800;
	/** Closer to the camera than this a mote covers a large part of the screen: it is not drawn, cm. */
	constexpr double Clearance = 180.0;
	/** Half extent of the box around the eye that holds them, cm. */
	constexpr double HalfWidth = 700.0;
	constexpr double HalfHeight = 350.0;
	// Share of the box the debris of the sea fills.
	constexpr double MarineReach = 0.45;

	/** Share of the wind that carries a mote along. */
	constexpr double WindDrag = 0.8;

	CODEXMCPTEST_API EKind KindFor(EPlanetBiome Biome);
	/** Downward speed of each kind, cm/s. */
	CODEXMCPTEST_API double FallSpeed(EKind Kind);

	/**
	 * Where mote Index is at Time: no state, the box wraps around the eye, so motes stay put in the
	 * world while the viewer walks past. Wind in cm/s, Z up.
	 */
	CODEXMCPTEST_API FVector Position(EKind Kind, int32 Index, double Time, const FVector& Eye, const FVector& Wind);
}
