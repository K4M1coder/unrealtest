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
	// Crawl to go fast at the surface; the breaststroke otherwise, and always below.
	const double Crawl = In.bHeadUnder ? 0.0 : FMath::Clamp(Gait - 1.0, 0.0, 1.0);
	const double Slow = 1.0 - FMath::Exp(-2.5 * Dt);
	After.Crawl = FMath::Lerp(Before.Crawl, Crawl, Slow);
	After.Wet = FMath::Lerp(Before.Wet, In.bInWater ? 1.0 : 0.0, 1.0 - FMath::Exp(-6.0 * Dt));
	After.Phase = FMath::Frac(Before.Phase + FMath::Max(TreadingRate, Speed / FMath::Lerp(BreastLength, CrawlLength, After.Crawl)) * Dt);

	// A view from the front is let go rather than wrung the neck for.
	const double Followed = FMath::Clamp((150.0 - FMath::Abs(In.LookYaw)) / 50.0, 0.0, 1.0);
	After.LookYaw = FMath::Lerp(Before.LookYaw, FMath::Clamp(In.LookYaw, -MaxLookYaw, MaxLookYaw) * Followed, Blend);
	After.LookPitch = FMath::Lerp(Before.LookPitch, FMath::Clamp(In.LookPitch, -MaxLookPitch, MaxLookPitch) * Followed, Blend);
	// Slower than the rest: the legs follow the turn late.
	const double Swing = After.bStroking ? FMath::Clamp(In.TurnRate * 0.15, -MaxLegSwing, MaxLegSwing) : 0.0;
	After.LegSwing = FMath::Lerp(Before.LegSwing, Swing, 1.0 - FMath::Exp(-2.0 * Dt));
	return After;
}

namespace
{
	/** One moment of a stroke, for one side. The breaststroke: glide, sweep out, sweep in, hands forward while the heels come up, whip of the legs. */
	struct FStrokeKey
	{
		double At;
		FVector Upper, Fore, Thigh, Shin;
		double Toes, Rise;
	};
	const FStrokeKey BreastKeys[] = {
		{ 0.00, { 0.12, 1.0, 0.0 }, { 0.0, 1.0, 0.05 }, { 0.06, -1.0, 0.02 }, { 0.02, -1.0, -0.03 }, 55.0, 0.0 },
		{ 0.22, { 0.12, 1.0, 0.0 }, { 0.0, 1.0, 0.05 }, { 0.06, -1.0, 0.02 }, { 0.02, -1.0, -0.03 }, 55.0, 0.0 },
		{ 0.36, { 0.60, 0.8, 0.12 }, { 0.50, 0.8, 0.30 }, { 0.06, -1.0, 0.03 }, { 0.02, -1.0, -0.06 }, 50.0, 3.0 },
		{ 0.48, { 0.75, 0.45, 0.45 }, { -0.25, 0.55, 0.80 }, { 0.10, -1.0, 0.12 }, { 0.06, -0.92, -0.35 }, 35.0, 12.0 },
		{ 0.58, { 0.35, 0.35, 0.85 }, { -0.35, 0.90, 0.20 }, { 0.26, -0.85, 0.35 }, { 0.14, -0.45, -0.85 }, 10.0, 14.0 },
		{ 0.68, { 0.20, 0.85, 0.40 }, { -0.12, 1.0, 0.05 }, { 0.40, -0.70, 0.52 }, { 0.25, 0.10, -0.95 }, -10.0, 7.0 },
		{ 0.77, { 0.12, 1.0, 0.05 }, { -0.02, 1.0, 0.03 }, { 0.48, -0.78, 0.38 }, { 0.62, -0.35, -0.68 }, -15.0, 1.0 },
		{ 0.86, { 0.12, 1.0, 0.0 }, { 0.0, 1.0, 0.04 }, { 0.32, -0.95, 0.12 }, { 0.40, -0.90, -0.20 }, 20.0, -2.0 },
		{ 0.94, { 0.12, 1.0, 0.0 }, { 0.0, 1.0, 0.05 }, { 0.10, -1.0, 0.02 }, { 0.04, -1.0, -0.05 }, 50.0, -1.0 },
	};

	/** One arm of the crawl, the legs apart: entry, catch, pull under the chest, push, out by the elbow, over the water with the hand hanging, reach. */
	const FStrokeKey CrawlKeys[] = {
		{ 0.00, { 0.20, 1.00, 0.00 }, { 0.05, 1.00, 0.15 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.13, { 0.30, 0.85, 0.42 }, { 0.05, 0.62, 0.78 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.26, { 0.45, 0.12, 0.88 }, { -0.30, -0.12, 0.95 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.38, { 0.32, -0.72, 0.62 }, { -0.05, -0.75, 0.66 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.50, { 0.28, -1.00, 0.08 }, { 0.16, -0.90, 0.42 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.62, { 0.62, -0.62, -0.48 }, { 0.26, -0.42, 0.87 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.75, { 0.80, 0.12, -0.58 }, { 0.22, 0.35, 0.91 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
		{ 0.88, { 0.48, 0.82, -0.30 }, { 0.10, 0.85, 0.52 }, { 0.0, -1.0, 0.0 }, { 0.0, -1.0, 0.0 }, 0.0, 0.0 },
	};

	FStrokeKey StrokeAt(TConstArrayView<FStrokeKey> Keys, double Phase)
	{
		const int32 Num = Keys.Num();
		int32 i = Num - 1;
		while (i > 0 && Keys[i].At > Phase) --i;
		const FStrokeKey& A = Keys[(i + Num - 1) % Num], & B = Keys[i], & C = Keys[(i + 1) % Num], & D = Keys[(i + 2) % Num];
		auto Gap = [](double From, double To) { return To > From ? To - From : To - From + 1.0; };
		const double Length = Gap(B.At, C.At), T = (Phase - B.At) / Length;
		// Through every key without a corner, the slopes told by the neighbours' own spacing.
		const double Back = Gap(A.At, B.At), On = Gap(C.At, D.At);
		auto Curve = [&](const auto& a, const auto& b, const auto& c, const auto& d)
		{
			const auto InSlope = (c - a) * (Length / (Back + Length)), OutSlope = (d - b) * (Length / (Length + On));
			const double T2 = T * T, T3 = T2 * T;
			return b * (2.0 * T3 - 3.0 * T2 + 1.0) + InSlope * (T3 - 2.0 * T2 + T) + c * (3.0 * T2 - 2.0 * T3) + OutSlope * (T3 - T2);
		};
		return { Phase, Curve(A.Upper, B.Upper, C.Upper, D.Upper), Curve(A.Fore, B.Fore, C.Fore, D.Fore), Curve(A.Thigh, B.Thigh, C.Thigh, D.Thigh),
			Curve(A.Shin, B.Shin, C.Shin, D.Shin), Curve(A.Toes, B.Toes, C.Toes, D.Toes), Curve(A.Rise, B.Rise, C.Rise, D.Rise) };
	}
}

PlanetSwim::FLimbs PlanetSwim::Limbs(const FState& State)
{
	const double Stroking = FMath::Clamp(State.Gait, 0.0, 1.0);
	const double Tread = 1.0 - Stroking, Crawl = Stroking * FMath::Clamp(State.Crawl, 0.0, 1.0), Breast = Stroking - Crawl;
	const FStrokeKey B = StrokeAt(BreastKeys, FMath::Frac(State.Phase));
	const double Turn = State.Phase * UE_DOUBLE_TWO_PI;
	FLimbs Out;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Offset = Side * UE_DOUBLE_PI;

		// Crawl: one arm half a cycle behind the other; four beats of the legs, from the hip, the knee giving a little late.
		const FStrokeKey Arm = StrokeAt(CrawlKeys, FMath::Frac(State.Phase + 0.5 * Side));
		const double Beat = 2.0 * Turn + Offset;
		const double Hip = FMath::DegreesToRadians(3.0 + 13.0 * FMath::Sin(Beat));
		const double Knee = Hip - FMath::DegreesToRadians(16.0 + 14.0 * FMath::Cos(Beat - 0.5));
		const FVector CrawlThigh(0.06, -FMath::Cos(Hip), FMath::Sin(Hip)), CrawlShin(0.03, -FMath::Cos(Knee), FMath::Sin(Knee));

		// Treading: the hands scull out and in, each shin draws its circle.
		const double Sweep = FMath::Sin(2.0 * Turn), E = 2.0 * Turn + Offset;
		const FVector TreadUpper(0.8 + 0.12 * Sweep, -0.3, 0.45), TreadFore(0.1 + 0.65 * Sweep, 0.12 * FMath::Cos(2.0 * Turn), 0.9);
		const FVector TreadThigh(0.5, -0.55 + 0.2 * FMath::Cos(E), 0.75 + 0.25 * FMath::Sin(E));
		const FVector TreadShin(0.3 + 0.5 * FMath::Cos(E), -0.85, -0.35 + 0.5 * FMath::Sin(E));

		auto Mix = [&](const FVector& T, const FVector& Br, const FVector& C) { return (T.GetSafeNormal() * Tread + Br.GetSafeNormal() * Breast + C.GetSafeNormal() * Crawl).GetSafeNormal(); };
		Out.Upper[Side] = Mix(TreadUpper, B.Upper, Arm.Upper);
		Out.Fore[Side] = Mix(TreadFore, B.Fore, Arm.Fore);
		Out.Thigh[Side] = Mix(TreadThigh, B.Thigh, CrawlThigh);
		Out.Shin[Side] = Mix(TreadShin, B.Shin, CrawlShin);
		Out.Toes[Side] = 15.0 * Tread + B.Toes * Breast + (52.0 - 8.0 * FMath::Cos(Beat)) * Crawl;
	}
	Out.Rise = B.Rise * Breast;
	return Out;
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
