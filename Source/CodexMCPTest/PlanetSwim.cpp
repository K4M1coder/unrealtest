#include "PlanetSwim.h"

PlanetSwim::FState PlanetSwim::Step(const FState& Before, const FInput& In, double Dt)
{
	const double Speed = In.Velocity.Size();
	const double Vertical = FVector::DotProduct(In.Velocity, In.Up);
	const double Level = (In.Velocity - In.Up * Vertical).Size();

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
