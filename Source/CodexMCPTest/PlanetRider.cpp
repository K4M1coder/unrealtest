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

PlanetRider::FWayIn PlanetRider::WayIn(EPlanetCraftKind Kind)
{
	FWayIn Out;
	switch (Kind)
	{
	case EPlanetCraftKind::Bicycle: Out = { 42.0, 6.0, 6.0, 1.1, true }; break;
	case EPlanetCraftKind::Motorbike: Out = { 50.0, 8.0, 8.0, 1.2, true }; break;
	case EPlanetCraftKind::Car: Out = { 128.0, 4.0, 30.0, 1.5, false }; break;
	case EPlanetCraftKind::Helicopter: Out = { 130.0, 12.0, 26.0, 1.7, false }; break;
	case EPlanetCraftKind::Plane: Out = { 108.0, 14.0, 26.0, 1.7, false }; break;
	case EPlanetCraftKind::Boat: Out = { 140.0, 45.0, 10.0, 1.8, false }; break;
	case EPlanetCraftKind::Hybrid: Out = { 112.0, 45.0, 14.0, 1.8, false }; break;
	case EPlanetCraftKind::Submarine: Out = { 130.0, 170.0, 10.0, 2.0, false }; break;
	}
	return Out;
}

PlanetRider::FStance PlanetRider::Upright(const FVector& Pelvis, double Under)
{
	FStance Out;
	Out.Pelvis = Pelvis;
	for (int32 i = 0; i < 2; ++i)
	{
		const double Side = i == 0 ? -1.0 : 1.0;
		Out.Feet[i] = Pelvis + FVector(-3.0, 11.0 * Side, 9.0 - Under);   // ankles
		Out.Hands[i] = Pelvis + FVector(4.0, 27.0 * Side, -6.0);
	}
	return Out;
}

PlanetRider::FStance PlanetRider::Seated(const FHold& Hold, const FVector& Seat)
{
	FStance Out;
	Out.Pelvis = Seat;
	Out.Lean = Hold.Lean;
	for (int32 i = 0; i < 2; ++i)
	{
		Out.Feet[i] = Hold.Feet[i];
		Out.Hands[i] = Hold.Hands[i];
	}
	return Out;
}

PlanetRider::FStance PlanetRider::Step(const FStance& Stand, const FStance& Sat, const FWayIn& Way, double Share)
{
	auto Part = [Share](double From, double To) { return FMath::SmoothStep(From, To, Share); };
	auto Arch = [](double W) { return FMath::Sin(UE_DOUBLE_PI * W); };
	FStance Out;
	// Standing on the left of it, looking ahead: the right foot is the near one.
	const double Side = Stand.Pelvis.Y <= Sat.Pelvis.Y ? -1.0 : 1.0;
	const int32 Near = Side < 0.0 ? 1 : 0, Far = 1 - Near;

	const double Hips = Way.bAstride ? Part(0.1, 0.7) : Part(0.15, 0.85);
	Out.Pelvis = FMath::Lerp(Stand.Pelvis, Sat.Pelvis, Hips) + FVector(0.0, 0.0, Way.Over * Arch(Hips));
	Out.Lean = FMath::Lerp(Stand.Lean, Sat.Lean, Hips) + Way.Duck * Arch(Part(0.05, 0.95));

	const double First = Part(0.0, 0.55), Second = Part(0.5, 1.0);
	Out.Feet[Near] = FMath::Lerp(Stand.Feet[Near], Sat.Feet[Near], First);
	Out.Feet[Far] = FMath::Lerp(Stand.Feet[Far], Sat.Feet[Far], Second);
	if (Way.bAstride)
	{
		// Behind the saddle and over it.
		const FVector Top(Sat.Pelvis.X - 55.0, Sat.Pelvis.Y, Sat.Pelvis.Z + 10.0);
		const FVector Half = (Stand.Feet[Near] + Sat.Feet[Near]) * 0.5;
		Out.Feet[Near] += (Top - Half) * FMath::Square(Arch(First));
		Out.Feet[Far].Z += 6.0 * Arch(Second);
	}
	else
	{
		Out.Feet[Near].Z += (14.0 + Way.Over) * Arch(First);
		Out.Feet[Far].Z += (14.0 + Way.Over) * Arch(Second);
	}

	if (Way.bAstride)
	{
		for (int32 i = 0; i < 2; ++i) Out.Hands[i] = FMath::Lerp(Stand.Hands[i], Sat.Hands[i], Part(0.0, 0.35));
	}
	else
	{
		// The near hand holds the frame of the door until the body is in.
		const FVector Frame(Sat.Pelvis.X + 34.0, FMath::Lerp(Stand.Pelvis.Y, Sat.Pelvis.Y, 0.45), Sat.Pelvis.Z + 52.0);
		Out.Hands[Near] = FMath::Lerp(FMath::Lerp(Stand.Hands[Near], Frame, Part(0.0, 0.25)), Sat.Hands[Near], Part(0.6, 1.0));
		Out.Hands[Far] = FMath::Lerp(Stand.Hands[Far] + (Out.Pelvis - Stand.Pelvis), Sat.Hands[Far], Part(0.45, 0.95));
	}
	return Out;
}

PlanetRider::FPose PlanetRider::Pose(const FStance& Stance, const FTransform& ToMesh, double Weight)
{
	FHold Hold;
	Hold.Lean = Stance.Lean;
	for (int32 i = 0; i < 2; ++i)
	{
		Hold.Hands[i] = Stance.Hands[i];
		Hold.Feet[i] = Stance.Feet[i];
	}
	return Pose(Hold, Stance.Pelvis, ToMesh, Weight);
}

FVector2D PlanetRider::Route(const FVector2D& From, const FVector2D& To, const FBox2D& Body)
{
	auto Crosses = [&Body](const FVector2D& A, const FVector2D& B)
	{
		// Slabs, inside by more than a corner is cut: walking along a side is free.
		double In = 0.0, Out = 1.0;
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			const double Low = Body.Min[Axis] + 13.0, High = Body.Max[Axis] - 13.0, Way = B[Axis] - A[Axis];
			if (FMath::Abs(Way) < 1.0e-6)
			{
				if (A[Axis] <= Low || A[Axis] >= High) return false;
				continue;
			}
			const double T0 = (Low - A[Axis]) / Way, T1 = (High - A[Axis]) / Way;
			In = FMath::Max(In, FMath::Min(T0, T1));
			Out = FMath::Min(Out, FMath::Max(T0, T1));
		}
		return In < Out;
	};
	if (!Crosses(From, To)) return To;
	const FVector2D Corners[4] = { Body.Min, FVector2D(Body.Max.X, Body.Min.Y), Body.Max, FVector2D(Body.Min.X, Body.Max.Y) };
	// Round one end or the other, by one corner or two.
	FVector2D Best = To;
	double Shortest = TNumericLimits<double>::Max();
	for (int32 i = 0; i < 4; ++i)
	{
		if (Crosses(From, Corners[i])) continue;
		const double Reach = FVector2D::Distance(From, Corners[i]);
		for (const int32 Next : { i, (i + 1) % 4, (i + 3) % 4 })
		{
			if (Crosses(Corners[Next], To)) continue;
			const double Long = Reach + FVector2D::Distance(Corners[i], Corners[Next]) + FVector2D::Distance(Corners[Next], To);
			// Already at this corner: on to the next.
			if (Long < Shortest)
			{
				Shortest = Long;
				Best = Reach < 12.0 ? (Next == i ? To : Corners[Next]) : Corners[i];
			}
		}
	}
	return Best;
}
