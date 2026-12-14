#include "PlanetSwim.h"

#include "GameFramework/CharacterMovementComponent.h"

FRotator PlanetSwim::Facing(const FRotator& Body, const FVector& Velocity, const FVector& Up, double Dt)
{
	const FVector Planar = FVector::VectorPlaneProject(Velocity, Up);
	return Planar.Size() > HeadingSpeed ? FMath::RInterpTo(Body, Planar.Rotation(), float(Dt), 5.f) : Body;
}

void PlanetSwim::ReleaseFromView(UCharacterMovementComponent& Move)
{
	Move.bUseControllerDesiredRotation = false;
	Move.bOrientRotationToMovement = false;
}

PlanetSwim::FState PlanetSwim::Step(const FState& Before, const FInput& In, double Dt)
{
	double Vertical = FVector::DotProduct(In.Velocity, In.Up);
	const double Level = (In.Velocity - In.Up * Vertical).Size();
	// At the surface the body bobs; only a real dive or a climb out of the depths counts as moving.
	if (!In.bHeadUnder && FMath::Abs(Vertical) < DiveSpeed) Vertical = 0.0;
	const double Speed = FMath::Sqrt(Level * Level + Vertical * Vertical);

	FState After = Before;
	After.bStroking = Speed > (Before.bStroking ? StrokeStop : StrokeStart);
	After.bCrawling = After.bStroking && !In.bHeadUnder && Speed > (Before.bCrawling ? CrawlStop : CrawlStart);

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

	// A view from the front is let go rather than wrung the neck for.
	const double Followed = FMath::Clamp((150.0 - FMath::Abs(In.LookYaw)) / 50.0, 0.0, 1.0);
	After.LookYaw = FMath::Lerp(Before.LookYaw, FMath::Clamp(In.LookYaw, -MaxLookYaw, MaxLookYaw) * Followed, Blend);
	After.LookPitch = FMath::Lerp(Before.LookPitch, FMath::Clamp(In.LookPitch, -MaxLookPitch, MaxLookPitch) * Followed, Blend);
	// Slower than the rest: the legs follow the turn late.
	const double Swing = After.bStroking ? FMath::Clamp(In.TurnRate * 0.15, -MaxLegSwing, MaxLegSwing) : 0.0;
	After.LegSwing = FMath::Lerp(Before.LegSwing, Swing, 1.0 - FMath::Exp(-2.0 * Dt));
	return After;
}

double PlanetSwim::PlayRate(double Speed, double Length, int32 Cycles, double Reach)
{
	return FMath::Clamp(Speed / Reach * Length / FMath::Max(1, Cycles), 0.7, 1.6);
}

FTransform PlanetSwim::Tilted(const FState& State, const FTransform& Base, const FVector& Pivot)
{
	// A positive roll drops the right side; a swell rising to the right lifts it.
	const FQuat Turn = FRotator(State.Pitch + State.SurfacePitch, 0.0, State.Roll - State.SurfaceRoll).Quaternion();
	return FTransform(Turn * Base.GetRotation(), Pivot + Turn.RotateVector(Base.GetLocation() - Pivot), Base.GetScale3D());
}

double PlanetSwim::ArmRoll(double ReachLeft, double ReachRight, double Gait)
{
	// The body rolls towards the arm stretched ahead, which lifts the shoulder of the one coming back.
	return MaxStrokeRoll * FMath::Clamp((ReachRight - ReachLeft) / 2.0, -1.0, 1.0) * FMath::Clamp(Gait, 0.0, 1.0);
}

PlanetSwim::FLayer PlanetSwim::Layer(const FState& State, const FBody& Body, double Roll)
{
	const FVector Axis = Body.Axis.GetSafeNormal();
	const FVector Right = FVector::VectorPlaneProject(Body.Right, Axis).GetSafeNormal();
	const FVector Front = FVector::CrossProduct(Right, Axis);
	auto About = [](const FVector& Pivot, double Degrees) { return FQuat(Pivot, FMath::DegreesToRadians(Degrees)); };
	constexpr double HipShare = 0.4;

	FLayer Out;
	// Right side to the front is a turn about the axis taken backwards.
	Out.Hips = About(-Axis, Roll * HipShare);
	Out.Spine = About(-Axis, Roll * (1.0 - HipShare) / SpineBones);
	// Neck and head take half each: the roll of the chest undone, then the look.
	Out.Head = About(Axis, (Roll + State.LookYaw) / 2.0) * About(-Right, State.LookPitch / 2.0);
	Out.Legs = About(Front, State.LegSwing);
	return Out;
}

FQuat PlanetSwim::Turned(const FQuat& Local, const FQuat& Parent, const FQuat& Turn)
{
	return Parent.Inverse() * Turn * Parent * Local;
}
