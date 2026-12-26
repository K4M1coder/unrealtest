#pragma once

#include "CoreMinimal.h"

/** What the air (or water) around the hair does, in world space with Z up. */
namespace PlanetHair
{
	enum class EMedium : uint8 { Air, Water, Vacuum, Cabin };

	struct FForces
	{
		FVector Gravity = FVector::ZeroVector;
		float AirDrag = 0.f;
		/** Flow seen by the walker: wind minus own velocity, so running streams the hair back. */
		FVector AirVelocity = FVector::ZeroVector;
	};

	/** Fastest flow given to the solver, cm/s; beyond it the strands stretch and jitter. */
	constexpr double MaxFlow = 2000.0;

	UNREALMCPTEST_API FForces Forces(EMedium Medium, const FVector& Wind, const FVector& BodyVelocity);
}
