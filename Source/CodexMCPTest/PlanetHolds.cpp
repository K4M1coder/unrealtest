#include "PlanetHolds.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

int32 FPlanetHolds::Next(const double (&Behind)[4], int32 Last)
{
	// Left hand with right foot, right hand with left foot; each pair in its turn unless the other is much more stretched.
	const double Pair[2] = { FMath::Max(Behind[0], Behind[3]), FMath::Max(Behind[1], Behind[2]) };
	const int32 Turn = 1 - Last;
	if (Pair[Turn] > 9.0 && Pair[Turn] > Pair[Last] - 30.0) return Turn;
	return Pair[Last] > 26.0 ? Last : INDEX_NONE;
}

FVector FPlanetHolds::Swing(const FVector& From, const FVector& To, const FVector& Out, double Share)
{
	const double Eased = FMath::SmoothStep(0.0, 1.0, Share);
	return FMath::Lerp(From, To, Eased) + Out * (FMath::Min(14.0, 4.0 + 0.2 * FVector::Dist(From, To)) * FMath::Sin(UE_DOUBLE_PI * Eased));
}

void FPlanetHolds::Climb(const ACharacter& Who, const FVector& Out, const FVector& Velocity, float Dt, PlanetRider::FPose& Pose)
{
	const FVector Up = FVector::VectorPlaneProject(FVector::UpVector, Out).GetSafeNormal();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, -Out).GetSafeNormal();
	const FVector Middle = Who.GetActorLocation();
	const FVector Way = FVector::VectorPlaneProject(Velocity, Out);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(PlanetHolds), false, &Who);

	auto Place = [&](int32 Limb)
	{
		const double Aside = Limb % 2 ? 1.0 : -1.0;
		return Limb < 2 ? Middle + Right * (Aside * 23.0) + Up * 50.0 : Middle + Right * (Aside * 17.0) - Up * 58.0;
	};
	// The best hold about a point: what juts out, what is flat on top, not too far.
	auto Seek = [&](int32 Limb, const FVector& About, FVector& Hold)
	{
		const FVector Wander = Right * (5.0 * FMath::Sin(FVector::DotProduct(About, Up) * 0.13 + Limb * 2.1));
		double Best = -UE_BIG_NUMBER;
		for (const FVector2D& Try : { FVector2D(0, 0), FVector2D(9, 0), FVector2D(-9, 0), FVector2D(0, 9), FVector2D(0, -9), FVector2D(7, 15), FVector2D(-7, 15), FVector2D(0, -17) })
		{
			const FVector From = About + Wander + Right * Try.X + Up * Try.Y + Out * 25.0;
			FHitResult Hit;
			if (!Who.GetWorld()->LineTraceSingleByChannel(Hit, From, From - Out * 125.0, ECC_WorldStatic, Query) || Hit.bStartPenetrating) continue;
			const double Worth = 22.0 * Hit.ImpactNormal.Z - 0.35 * Hit.Distance - 0.4 * Try.Size();
			if (Worth <= Best) continue;
			Best = Worth;
			Hold = Hit.ImpactPoint;
		}
		return Best > -UE_BIG_NUMBER;
	};

	if (!bOn)
	{
		bOn = true;
		Side = 0.0;
		for (int32 i = 0; i < 4; ++i)
		{
			FVector Hold = Place(i) - Out * 45.0;
			Seek(i, Place(i), Hold);
			Limbs[i] = { Hold, Hold, 1.0 };
		}
	}
	bool bFree = true;
	double Behind[4];
	for (int32 i = 0; i < 4; ++i)
	{
		Limbs[i].Share = FMath::Min(1.0, Limbs[i].Share + Dt / StepSeconds);
		bFree &= Limbs[i].Share >= 1.0;
		const FVector Off = FVector::VectorPlaneProject(Place(i) - Limbs[i].To, Out);
		// Under way what counts is how far it trails; at rest, how far it is at all.
		Behind[i] = Way.Size() > 20.0 ? FVector::DotProduct(Off, Way.GetSafeNormal()) + 10.0 : Off.Size() - 12.0;
	}
	if (const int32 Hand = bFree ? Next(Behind, LastHand) : INDEX_NONE; Hand != INDEX_NONE)
	{
		LastHand = Hand;
		for (const int32 Limb : { Hand, 3 - Hand })
		{
			FVector Hold;
			// Put down where it will be half a step ahead of its place.
			if (!Seek(Limb, Place(Limb) + Way * (StepSeconds * 1.5), Hold) && !Seek(Limb, Place(Limb), Hold)) continue;
			Limbs[Limb] = { Limbs[Limb].To, Hold, 0.0 };
		}
	}

	// The layer is read after the body has moved on by one frame.
	FTransform Mesh = Who.GetMesh()->GetComponentTransform();
	Mesh.AddToTranslation(Velocity * Dt);
	auto At = [&Mesh](const FVector& P) { return Mesh.InverseTransformPosition(P); };
	auto Dir = [&Mesh](const FVector& D) { return Mesh.InverseTransformVectorNoScale(D); };
	// The hips go over to the side that carries.
	Side = FMath::FInterpTo(Side, bFree ? 0.0 : LastHand == 0 ? 1.0 : -1.0, double(Dt), 7.0);
	const FVector Body = Middle + Velocity * Dt - Out * 20.0 + Right * (Side * 5.0);
	Pose.Seat = At(Body - Up * 8.0);
	Pose.Right = Dir(Right);
	Pose.Lean = 4.0;
	for (int32 i = 0; i < 2; ++i)
	{
		const double Aside = i ? 1.0 : -1.0;
		const FLimb& Hand = Limbs[i];
		const FLimb& Foot = Limbs[2 + i];
		Pose.Hands[i] = At(Swing(Hand.From, Hand.To, Out, Hand.Share) + Out * 5.0 - Up * 9.0);
		Pose.Feet[i] = At(Swing(Foot.From, Foot.To, Out, Foot.Share) + Out * 13.0 + Up * 5.0);
		Pose.Elbows[i] = At(Body + Right * (Aside * 60.0) - Up * 5.0 + Out * 25.0);
		Pose.Knees[i] = At(Body + Right * (Aside * 70.0) - Up * 15.0 - Out * 25.0);
		Pose.Shaft[i] = Dir(Right * -Aside);
		Pose.Fingers[i] = Dir(Up - Out * 0.25);
		Pose.Grip[i] = 0.2 + 0.3 * FMath::Abs(2.0 * Hand.Share - 1.0);
	}
}
