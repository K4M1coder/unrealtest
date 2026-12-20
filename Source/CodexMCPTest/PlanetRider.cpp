#include "PlanetRider.h"

PlanetRider::FHold PlanetRider::InCar(const FVector& Seat)
{
	FHold Out;
	for (int32 i = 0; i < 2; ++i)
	{
		const double Side = i == 0 ? -1.0 : 1.0;
		Out.Hands[i] = Seat + FVector(46.0, 16.0 * Side, 42.0);
		Out.Feet[i] = Seat + FVector(70.0, 9.0 * Side, -8.0);
	}
	Out.Lean = Seat.Z < 40.0 ? -22.0 : -6.0;   // lying back in a sports car
	return Out;
}

PlanetRider::FHold PlanetRider::Hold(EPlanetCraftKind Kind, const FVector& Seat, double Turn, double FootDown)
{
	FHold Out = InCar(Seat);
	auto Both = [](FVector (&To)[2], double X, double Y, double Z, double Middle = 0.0)
	{
		To[0] = FVector(X, Middle - Y, Z);
		To[1] = FVector(X, Middle + Y, Z);
	};
	switch (Kind)
	{
	case EPlanetCraftKind::Bicycle:
	{
		Both(Out.Hands, 11.0, 30.0, 110.0);
		// SM_Crank: the right pedal 10 cm ahead and 14 under the axle when Turn is zero, the left one opposite.
		for (int32 i = 0; i < 2; ++i)
		{
			const double Side = i == 0 ? -1.0 : 1.0;
			const double C = FMath::Cos(Turn), N = FMath::Sin(Turn);
			const double X = 10.0 * Side, Z = -14.0 * Side;
			// Same way round as the wheels: the top goes ahead.
			Out.Feet[i] = FVector(-6.0 + X * C + Z * N - 9.0, 13.0 * Side, 30.0 - X * N + Z * C + 10.0);
		}
		Out.Lean = 30.0;
		break;
	}
	case EPlanetCraftKind::Motorbike:
		Both(Out.Hands, 24.0, 36.0, 107.0);
		Both(Out.Feet, -22.0, 23.0, 39.0);
		Out.Lean = 22.0;
		break;
	case EPlanetCraftKind::Car:
		Both(Out.Hands, 24.0, 16.0, 88.0, Seat.Y);
		Both(Out.Feet, 48.0, 9.0, 41.0, Seat.Y);
		break;
	case EPlanetCraftKind::Helicopter:
		// Collective on the left of the seat, cyclic between the knees.
		Out.Hands[0] = FVector(82.0, Seat.Y - 25.0, 94.0);
		Out.Hands[1] = FVector(90.0, Seat.Y + 3.0, 110.0);
		Both(Out.Feet, 136.0, 10.0, 78.0, Seat.Y);
		Out.Lean = 2.0;
		break;
	case EPlanetCraftKind::Submarine:
		Both(Out.Hands, 124.0, 29.0, -18.0);
		Both(Out.Feet, 152.0, 13.0, -62.0);
		Out.Lean = 4.0;
		break;
	case EPlanetCraftKind::Plane:
		Both(Out.Hands, 46.0, 11.0, 134.0, Seat.Y);
		Both(Out.Feet, 76.0, 10.0, 90.0, Seat.Y);
		Out.Lean = 2.0;
		break;
	case EPlanetCraftKind::Boat:
		Both(Out.Hands, 8.0, 15.0, 120.0, Seat.Y);
		Both(Out.Feet, 8.0, 13.0, 61.0, Seat.Y);
		Out.Lean = 4.0;
		break;
	case EPlanetCraftKind::Hybrid:
		Both(Out.Hands, 34.0, 27.0, 92.0);
		Both(Out.Feet, 74.0, 12.0, 60.0);
		Out.Lean = -8.0;
		break;
	}
	if (Kind == EPlanetCraftKind::Bicycle || Kind == EPlanetCraftKind::Motorbike)
	{
		// The machine leans 8 degrees that way: the ground is that much nearer.
		Out.Feet[0] = FMath::Lerp(Out.Feet[0], FVector(Seat.X + 14.0, -36.0, 16.0), FootDown);
		Out.Lean *= 1.0 - 0.6 * FootDown;
	}
	return Out;
}

FVector PlanetRider::Bend(const FVector& Root, double Upper, double Lower, FVector& Goal, const FVector& Pole)
{
	FVector Way = Goal - Root;
	double Far = Way.Size();
	Way = Far > 1.0 ? Way / Far : (Pole - Root).GetSafeNormal();
	// Never quite straight: a locked limb pops.
	Far = FMath::Clamp(Far, FMath::Abs(Upper - Lower) + 1.0, (Upper + Lower) * 0.985);
	Goal = Root + Way * Far;
	const double Along = (Upper * Upper - Lower * Lower + Far * Far) / (2.0 * Far);
	const double Aside = FMath::Sqrt(FMath::Max(0.0, Upper * Upper - Along * Along));
	FVector Out = FVector::VectorPlaneProject(Pole - Root, Way);
	if (!Out.Normalize())
	{
		FVector Other;
		Way.FindBestAxisVectors(Out, Other);
	}
	return Root + Way * Along + Out * Aside;
}

PlanetRider::FPose PlanetRider::Pose(const FHold& Hold, const FVector& Seat, const FTransform& ToMesh, double Weight)
{
	FPose Out;
	Out.Weight = Weight;
	Out.Lean = Hold.Lean;
	Out.Seat = ToMesh.TransformPosition(Seat);
	Out.Right = ToMesh.TransformVectorNoScale(FVector::RightVector);
	for (int32 i = 0; i < 2; ++i)
	{
		const double Side = i == 0 ? -1.0 : 1.0;
		Out.Hands[i] = ToMesh.TransformPosition(Hold.Hands[i]);
		Out.Feet[i] = ToMesh.TransformPosition(Hold.Feet[i]);
		// Elbows hang down and out, knees point up and ahead.
		Out.Elbows[i] = ToMesh.TransformPosition(Seat + FVector(10.0, 60.0 * Side, -5.0));
		Out.Knees[i] = ToMesh.TransformPosition((Seat + Hold.Feet[i]) * 0.5 + FVector(50.0, 12.0 * Side, 60.0));
	}
	return Out;
}

void PlanetRider::FGlide::Start(const FTransform& Where, const FTransform& Goal)
{
	From = Where;
	Time = 0.0;
	// A step up takes half a second, crossing to the other side a little more.
	Length = FMath::Clamp(0.45 + FVector::Dist(Where.GetLocation(), Goal.GetLocation()) / 700.0, 0.5, 1.1);
}

double PlanetRider::FGlide::Share() const
{
	return Length > 0.0 ? FMath::SmoothStep(0.0, 1.0, FMath::Clamp(Time / Length, 0.0, 1.0)) : 1.0;
}

FTransform PlanetRider::FGlide::At(const FTransform& Goal) const
{
	const double T = Share();
	FTransform Out = Goal;
	const double Hop = FMath::Min(30.0, FVector::Dist(From.GetLocation(), Goal.GetLocation()) * 0.2);
	Out.SetLocation(FMath::Lerp(From.GetLocation(), Goal.GetLocation(), T) + FVector(0.0, 0.0, Hop * FMath::Sin(PI * T)));
	Out.SetRotation(FQuat::Slerp(From.GetRotation(), Goal.GetRotation(), FMath::Min(1.0, T * 1.4)));
	return Out;
}
