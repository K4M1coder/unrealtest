#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/** Things drifting in the air around the viewer: pollen, falling leaves, snow flakes. */
namespace PlanetMotes
{
	enum class EKind : uint8 { None, Pollen, Leaves, Snow };

	constexpr int32 Count = 900;
	/** Half extent of the box around the eye that holds them, cm. */
	constexpr double HalfWidth = 700.0;
	constexpr double HalfHeight = 350.0;

	CODEXMCPTEST_API EKind KindFor(EPlanetBiome Biome);

	/**
	 * Where mote Index is at Time: no state, the box wraps around the eye, so motes stay put in the
	 * world while the viewer walks past. Wind in cm/s, Z up.
	 */
	CODEXMCPTEST_API FVector Position(EKind Kind, int32 Index, double Time, const FVector& Eye, const FVector& Wind);
}
