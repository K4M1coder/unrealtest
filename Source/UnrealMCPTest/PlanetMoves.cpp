#include "PlanetMoves.h"

FVector PlanetMoves::SlideStep(const FVector& Velocity, const FVector& FloorNormal, const FVector& Wish, double Dt)
{
	FVector Out = Velocity + FVector::VectorPlaneProject(FVector(0.0, 0.0, -980.0), FloorNormal) * Dt * 0.8;

	// Steering rotates the horizontal heading; it never adds speed.
	const FVector Flat(Out.X, Out.Y, 0.0);
	const FVector Target = FVector(Wish.X, Wish.Y, 0.0).GetSafeNormal();
	const double Speed = Flat.Size();
	if (Speed > 1.0 && !Target.IsNearlyZero())
	{
		const double Angle = FMath::Atan2(FVector::CrossProduct(Flat, Target).Z, FVector::DotProduct(Flat, Target));
		const double Turn = FMath::Clamp(Angle, -Dt * PI / 3.0, Dt * PI / 3.0);
		const FVector Rotated = Flat.RotateAngleAxisRad(Turn, FVector::UpVector);
		Out.X = Rotated.X;
		Out.Y = Rotated.Y;
	}
	return Out.GetClampedToMaxSize(SlideMaxSpeed);
}

FVector PlanetMoves::WallBounce(const FVector& Velocity, const FVector& WallNormal)
{
	const FVector Normal = FVector(WallNormal.X, WallNormal.Y, 0.0).GetSafeNormal();
	const FVector Flat(Velocity.X, Velocity.Y, 0.0);
	const double Into = FVector::DotProduct(Flat, Normal);
	const FVector Along = Flat - Normal * Into;
	return Along + Normal * FMath::Max(450.0, FMath::Abs(Into)) + FVector(0.0, 0.0, 520.0);
}

double PlanetMoves::DriftGrip(double Grip, bool bHandbrake, double Dt)
{
	return bHandbrake ? DriftGripShare : FMath::Min(1.0, Grip + Dt * (1.0 - DriftGripShare) / DriftRecovery);
}

double PlanetMoves::FloatDraft(bool bStroking)
{
	return bStroking ? SwimDraft : SwimIdleDraft;
}

bool PlanetMoves::HeadUnder(double Feet)
{
	return Feet < -(SwimIdleDraft + 40.0);
}

double PlanetMoves::Breathe(double Breath, bool bUnderwater, double Dt)
{
	return FMath::Clamp(Breath + (bUnderwater ? -Dt / BreathSeconds : Dt / 6.0), 0.0, 1.0);
}

double PlanetMoves::ClimbScale(double AboveSpace)
{
	// One more unit of speed every 250 m above the start of space, up to MaxClimbScale.
	return FMath::Clamp(1.0 + FMath::Max(0.0, AboveSpace) / 25000.0, 1.0, MaxClimbScale);
}

double PlanetMoves::GravityShare(double Altitude)
{
	return FMath::Clamp((ZeroGAltitude - Altitude) / (ZeroGAltitude - SpaceAltitude), 0.0, 1.0);
}

double PlanetMoves::CruiseScale(double Radius)
{
	return FMath::Clamp(FMath::Sqrt(FMath::Max(Radius, 1.0) / 300000.0), 1.0, 8.0);
}

double PlanetMoves::LiftSpeed(double Clearance)
{
	return FMath::Min(1600.0 + 0.25 * FMath::Max(0.0, Clearance - 1000.0), 16000.0);
}
