#pragma once

#include "CoreMinimal.h"

/** Rules of the trip between worlds (docs/specs/systeme-solaire.md). Pure; cm and seconds. */
namespace PlanetNav
{
	/** Speed kept just above the air, so that coming down hands over to the hover flight without a jolt. */
	constexpr double SlowSpeed = 14000.0;

	/**
	 * Fastest speed with this much room to the nearest obstacle: the trip to a moon and the one to another planet both take
	 * about a minute, and the ship slows down by itself as it comes near.
	 */
	UNREALMCPTEST_API double TopSpeed(double Room, bool bBoost);

	/** Unit heading from From to Goal that goes round the sphere of this radius at the origin instead of through it. */
	UNREALMCPTEST_API FVector Aim(const FVector& From, const FVector& Goal, double Radius);

	/**
	 * Distance at which something far away is drawn: its own up to 20 000 km, then growing with the logarithm. Always growing,
	 * so what hides what stays right; drawn smaller by the same ratio, it looks the same.
	 */
	UNREALMCPTEST_API double Shown(double Distance);

	/** Sunlight at a distance from a star of this mass (1: the Sun), over that of the Earth, kept within what the eye bears. */
	UNREALMCPTEST_API double Sunlight(double StarMass, double Distance);
}
