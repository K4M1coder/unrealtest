#include "PlanetSwim.h"

PlanetSwim::FState PlanetSwim::Step(const FState& Before, const FInput& In, double Dt)
{
	double Vertical = FVector::DotProduct(In.Velocity, In.Up);
	const double Level = (In.Velocity - In.Up * Vertical).Size();
	// At the surface the body bobs; only a real dive or a climb out of the depths counts as moving.
	if (!In.bHeadUnder && FMath::Abs(Vertical) < DiveSpeed) Vertical = 0.0;
	const double Speed = FMath::Sqrt(Level * Level + Vertical * Vertical);

	FState After = Before;
	After.bStroking = Speed > (Before.bStroking ? StrokeStop : StrokeStart);

	const double Gait = After.bStroking
		? 1.0 + FMath::Clamp((Speed - CruiseSpeed) / (SprintSpeed - CruiseSpeed), 0.0, 1.0) : 0.0;
	const double Pitch = After.bStroking ? FMath::RadiansToDegrees(FMath::Atan2(Vertical, Level)) : 0.0;
	const double Roll = After.bStroking ? FMath::Clamp(In.TurnRate * 0.25, -MaxRoll, MaxRoll) : 0.0;
	// Under water the swell is overhead: the body no longer lies on it.
	const double SurfacePitch = In.bHeadUnder ? 0.0 : FMath::RadiansToDegrees(FMath::Atan(In.SlopeForward));
	const double SurfaceRoll = In.bHeadUnder ? 0.0 : FMath::RadiansToDegrees(FMath::Atan(In.SlopeRight));

	const double Blend = 1.0 - FMath::Exp(-4.0 * Dt);
	After.Gait = FMath::Lerp(Before.Gait, Gait, Blend);
	After.Pitch = FMath::Lerp(Before.Pitch, Pitch, Blend);
	After.Roll = FMath::Lerp(Before.Roll, Roll, Blend);
	After.SurfacePitch = FMath::Lerp(Before.SurfacePitch, SurfacePitch, Blend);
	After.SurfaceRoll = FMath::Lerp(Before.SurfaceRoll, SurfaceRoll, Blend);
	After.Phase = FMath::Frac(Before.Phase + FMath::Max(TreadingRate, Speed / CycleLength) * Dt);
	return After;
}

double PlanetSwim::PlayRate(double Speed, double Length)
{
	return FMath::Clamp(Speed / CycleLength * Length, 0.7, 1.6);
}

FTransform PlanetSwim::Tilted(const FState& State, const FTransform& Base, const FVector& Pivot)
{
	// A positive roll drops the right side; a swell rising to the right lifts it.
	const FQuat Turn = FRotator(State.Pitch + State.SurfacePitch, 0.0, State.Roll - State.SurfaceRoll).Quaternion();
	return FTransform(Turn * Base.GetRotation(), Pivot + Turn.RotateVector(Base.GetLocation() - Pivot), Base.GetScale3D());
}
