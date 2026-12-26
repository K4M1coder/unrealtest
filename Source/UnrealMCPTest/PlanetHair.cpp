#include "PlanetHair.h"

PlanetHair::FForces PlanetHair::Forces(EMedium Medium, const FVector& Wind, const FVector& BodyVelocity)
{
	switch (Medium)
	{
	case EMedium::Water:
		// Hair nearly floats and the water holds it back.
		return { FVector(0.0, 0.0, -60.0), 0.9f, (-BodyVelocity).GetClampedToMaxSize(MaxFlow) };
	case EMedium::Vacuum:
		return { FVector::ZeroVector, 0.f, FVector::ZeroVector };
	case EMedium::Cabin:
		return { FVector(0.0, 0.0, -981.0), 0.1f, FVector::ZeroVector };
	default:
		return { FVector(0.0, 0.0, -981.0), 0.15f, (Wind - BodyVelocity).GetClampedToMaxSize(MaxFlow) };
	}
}
