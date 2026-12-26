#pragma once

#include "CoreMinimal.h"
#include "PlanetRider.h"

class ACharacter;

/**
 * Climbing hold by hold (docs/specs/deplacements.md, C7): each hand and each foot stays where it was put while the body rises, then goes for the
 * best hold ahead of it. A hand leaves with the opposite foot, the two others carry. Index 0 left hand, 1 right hand, 2 left foot, 3 right foot.
 */
struct UNREALMCPTEST_API FPlanetHolds
{
	static constexpr double StepSeconds = 0.24;
	static constexpr double ClimbSpeed = 150.0;

	struct FLimb
	{
		/** On the rock, in the world. Share: how far from one to the other, 1 when it holds. */
		FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
		double Share = 1.0;
	};

	/** Which hand moves next with the foot across, by how far each limb is behind its place, cm: 0, 1, or none. */
	static int32 Next(const double (&Behind)[4], int32 Last);
	/** Between two holds, off the rock on the way. */
	static FVector Swing(const FVector& From, const FVector& To, const FVector& Out, double Share);

	void Leave() { bOn = false; }
	/** Out: away from the rock. Velocity: of the climb. Gives the pose for the layer of the hands and feet. */
	void Climb(const ACharacter& Who, const FVector& Out, const FVector& Velocity, float Dt, PlanetRider::FPose& Pose);

private:
	FLimb Limbs[4];
	int32 LastHand = 1;
	double Side = 0.0;
	bool bOn = false;
};
