#include "PlanetGear.h"

namespace
{
	using PlanetGear::FArms;

	struct FGearKey { double At; FArms Arms; };

	FArms GearAlong(TConstArrayView<FGearKey> Keys, double Time)
	{
		if (Time <= Keys[0].At) return Keys[0].Arms;
		for (int32 i = 1; i < Keys.Num(); ++i)
		{
			if (Time < Keys[i].At) return PlanetGear::Blend(Keys[i - 1].Arms, Keys[i].Arms, FMath::SmoothStep(Keys[i - 1].At, Keys[i].At, Time));
		}
		return Keys.Last().Arms;
	}

	/** Both hands on one handle, the left under the right. */
	FArms OnHandle(const FVector& Right, const FVector& Along, const FVector& Edge, double Turn, double Lean, double Hold = 1.0)
	{
		FArms A;
		const FVector Shaft = Along.GetSafeNormal();
		A.Hands[1] = Right;
		A.Hands[0] = Right - Shaft * 19.0;
		for (int32 i = 0; i < 2; ++i)
		{
			A.Shaft[i] = Shaft;
			A.Fingers[i] = FVector::VectorPlaneProject(Edge, Shaft).GetSafeNormal();
			A.Hold[i] = Hold;
			A.Grip[i] = i == 1 ? 1.0 : Hold;
		}
		A.Turn = Turn;
		A.Lean = Lean;
		return A;
	}

	/** The rod in the right hand, the left where it was. */
	FArms OnRod(const FVector& Right, const FVector& Along, double Turn, double Hold = 1.0)
	{
		FArms A;
		A.Hands[1] = Right;
		A.Shaft[1] = Along.GetSafeNormal();
		// The knuckles look away from the player, under the rod.
		A.Fingers[1] = FVector::VectorPlaneProject(FVector(0.8, -0.1, -0.7), A.Shaft[1]).GetSafeNormal();
		A.Elbows[1] = FVector(-20.0, 42.0, -40.0);
		A.Hold[1] = Hold;
		A.Grip[1] = 1.0;
		A.Turn = Turn;
		return A;
	}
}

const TCHAR* PlanetGear::NameOf(EGear Gear)
{
	switch (Gear)
	{
	case EGear::Axe: return TEXT("hache");
	case EGear::Bow: return TEXT("arc");
	case EGear::Rod: return TEXT("canne à pêche");
	default: return TEXT("mains libres");
	}
}

PlanetGear::EGear PlanetGear::After(EGear Gear)
{
	return EGear((int32(Gear) + 1) % int32(EGear::Count));
}

PlanetGear::FArms PlanetGear::Blend(const FArms& A, const FArms& B, double Share)
{
	const double S = FMath::Clamp(Share, 0.0, 1.0);
	FArms R;
	for (int32 i = 0; i < 2; ++i)
	{
		// An arm only one of them holds is where that one has it.
		const double P = A.Hold[i] <= 0.0 ? 1.0 : B.Hold[i] <= 0.0 ? 0.0 : S;
		R.Hands[i] = FMath::Lerp(A.Hands[i], B.Hands[i], P);
		R.Elbows[i] = FMath::Lerp(A.Elbows[i], B.Elbows[i], P);
		const FQuat From = FRotationMatrix::MakeFromXZ(A.Shaft[i], A.Fingers[i]).ToQuat(), To = FRotationMatrix::MakeFromXZ(B.Shaft[i], B.Fingers[i]).ToQuat();
		const FQuat Now = FQuat::Slerp(From, To, P);
		R.Shaft[i] = Now.GetAxisX();
		R.Fingers[i] = Now.GetAxisZ();
		R.Hold[i] = FMath::Lerp(A.Hold[i], B.Hold[i], S);
		R.Grip[i] = FMath::Lerp(A.Grip[i], B.Grip[i], S);
	}
	R.Turn = FMath::Lerp(A.Turn, B.Turn, S);
	R.Lean = FMath::Lerp(A.Lean, B.Lean, S);
	return R;
}

PlanetGear::FArms PlanetGear::Carry(EGear Gear)
{
	FArms A;
	A.Grip[0] = Gear == EGear::Bow ? 1.0 : 0.0;
	A.Grip[1] = Gear == EGear::Axe || Gear == EGear::Rod ? 1.0 : 0.0;
	return A;
}

PlanetGear::FArms PlanetGear::Swing(double Time)
{
	static const TArray<FGearKey> Keys = {
		{ 0.00, OnHandle(FVector(30.0, 14.0, -40.0), FVector(0.50, 0.30, 0.80), FVector(0.8, -0.2, -0.5), 4.0, 0.0, 0.0) },
		{ 0.10, OnHandle(FVector(28.0, 18.0, -28.0), FVector(0.25, 0.35, 0.90), FVector(0.9, -0.2, -0.3), 14.0, 0.0) },
		// Cocked: hands by the right shoulder, the head behind it.
		{ 0.31, OnHandle(FVector(16.0, 34.0, 2.0), FVector(-0.50, 0.45, 0.74), FVector(0.8, -0.1, 0.6), 38.0, -4.0) },
		// The bit in the wood, across the trunk at the height of the hips.
		{ SwingImpact, OnHandle(FVector(47.0, 0.0, -36.0), FVector(0.92, 0.28, -0.26), FVector(0.1, -0.86, -0.5), -16.0, 14.0) },
		{ 0.62, OnHandle(FVector(47.0, 0.0, -37.0), FVector(0.92, 0.26, -0.28), FVector(0.1, -0.86, -0.5), -16.0, 14.0) },
		{ 0.84, OnHandle(FVector(34.0, 10.0, -38.0), FVector(0.70, 0.30, 0.55), FVector(0.6, -0.5, -0.6), 0.0, 4.0) },
		{ SwingLength, OnHandle(FVector(30.0, 14.0, -40.0), FVector(0.50, 0.30, 0.80), FVector(0.8, -0.2, -0.5), 4.0, 0.0, 0.0) } };
	return GearAlong(Keys, Time);
}

double PlanetGear::Grasp(double Time)
{
	constexpr double Walk = 56.0, Strike = 25.0;
	return Time < 0.0 || Time >= SwingLength ? Walk
		: FMath::Lerp(Walk, Strike, FMath::SmoothStep(0.05, 0.38, Time) * (1.0 - FMath::SmoothStep(0.70, SwingLength, Time)));
}

int32 PlanetGear::Blows(double Thickness)
{
	return FMath::Clamp(FMath::RoundToInt32(3.0 + 24.0 * Thickness), 3, 16);
}

int32 PlanetGear::Logs(double Length)
{
	return FMath::Clamp(FMath::RoundToInt32(Length * 0.5), 2, 12);
}

PlanetGear::FArms PlanetGear::Draw(double Share)
{
	const double S = FMath::Clamp(Share, 0.0, 1.0);
	FArms A;
	A.Hands[0] = FVector(66.0, -2.0, 0.0);
	A.Elbows[0] = FVector(30.0, -20.0, -25.0);
	A.Shaft[0] = FVector::UpVector;
	A.Fingers[0] = FVector::ForwardVector;
	// From the string at rest back to the cheek, in line with the arrow.
	A.Hands[1] = FMath::Lerp(FVector(39.0, 0.0, -1.0), FVector(-6.0, 6.0, 6.0), S);
	A.Elbows[1] = FVector(-50.0, 42.0, 14.0);
	A.Shaft[1] = FVector::UpVector;
	A.Fingers[1] = FVector::ForwardVector;
	A.Hold[0] = A.Hold[1] = 1.0;
	A.Grip[0] = 1.0;
	A.Grip[1] = 0.75;
	A.Turn = 58.0;
	return A;
}

double PlanetGear::Launch(double Share)
{
	const double S = FMath::Clamp(Share, 0.0, 1.0);
	// The energy stored grows as the square of the draw, the speed as its root.
	return S < 0.33 ? 0.0 : ArrowSpeed * S;
}

void PlanetGear::Fly(FArrow& Arrow, const FVector& Down, double Air, double Dt)
{
	constexpr double Drag = 1.6e-5;   // per cm: a tenth of its speed in 65 m
	const FVector Pull = Down - Arrow.Speed * (Arrow.Speed.Size() * Drag * Air);
	const FVector Later = Arrow.Speed + Pull * Dt;
	Arrow.Place += (Arrow.Speed + Later) * (0.5 * Dt);
	Arrow.Speed = Later;
}

int32 PlanetGear::Arrows(double SizeCm)
{
	return SizeCm < 90.0 ? 1 : SizeCm < 260.0 ? 2 : SizeCm < 420.0 ? 4 : 8;
}

PlanetGear::FArms PlanetGear::Cast(double Time)
{
	static const TArray<FGearKey> Keys = {
		{ 0.00, OnRod(FVector(34.0, 20.0, -32.0), FVector(0.80, 0.0, 0.60), 0.0, 0.0) },
		{ 0.12, OnRod(FVector(32.0, 21.0, -24.0), FVector(0.70, 0.0, 0.72), 6.0) },
		{ 0.38, OnRod(FVector(12.0, 27.0, 8.0), FVector(-0.45, 0.10, 0.89), 24.0) },
		{ CastRelease, OnRod(FVector(38.0, 17.0, 6.0), FVector(0.62, 0.0, 0.78), 2.0) },
		{ 0.68, OnRod(FVector(48.0, 13.0, -14.0), FVector(0.96, 0.0, 0.28), -6.0) },
		{ CastLength, OnRod(FVector(36.0, 16.0, -32.0), FVector(0.84, 0.0, 0.54), 0.0) } };
	return GearAlong(Keys, Time);
}

PlanetGear::FArms PlanetGear::Fish(double Tension, double Crank, double Reeling)
{
	const double T = FMath::Clamp(Tension, 0.0, 1.0);
	FArms A = OnRod(FMath::Lerp(FVector(36.0, 16.0, -32.0), FVector(27.0, 16.0, -20.0), T), FMath::Lerp(FVector(0.84, 0.0, 0.54), FVector(0.45, 0.0, 0.89), T), 0.0);
	A.Lean = -8.0 * T;
	const double Turn = Crank * UE_DOUBLE_TWO_PI;
	// The reel hangs under the rod, ahead of the right hand, its handle on the left.
	const FVector Reel = A.Hands[1] + A.Shaft[1] * 13.0 + A.Fingers[1] * 7.0 + FVector(0.0, -9.0, 0.0);
	A.Hands[0] = Reel + (A.Shaft[1] * FMath::Cos(Turn) + A.Fingers[1] * FMath::Sin(Turn)) * 4.5 - FVector(8.0, 4.0, 2.0);
	A.Elbows[0] = FVector(-10.0, -42.0, -42.0);
	A.Shaft[0] = FVector(0.0, -0.3, 0.95).GetSafeNormal();
	A.Fingers[0] = FVector::VectorPlaneProject(FVector(0.7, 0.7, 0.0), A.Shaft[0]).GetSafeNormal();
	A.Hold[0] = A.Grip[0] = FMath::Clamp(Reeling, 0.0, 1.0);
	return A;
}

void PlanetGear::FFishing::Throw()
{
	Go(EFishing::Flying);
	Line = Tension = Pull = Slack = 0.0;
}

void PlanetGear::FFishing::Afloat(double Away, int32 Seed)
{
	FRandomStream Rng(Seed);
	Go(EFishing::Waiting);
	Line = Away;
	Bites = Rng.FRandRange(5.0, 18.0);
	Beat = Rng.FRandRange(0.0, 6.0);
}

void PlanetGear::FFishing::Step(bool bReel, bool bStrike, bool bFish, double Dt)
{
	Time += Dt;
	switch (Phase)
	{
	case EFishing::Waiting:
		Tension = 0.05;
		if (bStrike) Go(EFishing::Idle);   // reeled in empty
		else if (bFish && Time > Bites) Go(EFishing::Bite);
		break;
	case EFishing::Bite:
		Tension = 0.25;
		if (bStrike)
		{
			Go(EFishing::Fight);
			Tension = 0.35;
			Slack = 0.0;
		}
		else if (Time > 1.8)
		{
			// Gone with the bait: another will come.
			Go(EFishing::Waiting);
			Bites += 4.0;
		}
		break;
	case EFishing::Fight:
	{
		// It runs, tires, and runs again, a little less each time.
		const double Tired = FMath::Exp(-Time / 25.0);
		Pull = (0.35 + 0.45 * FMath::Max(0.0, FMath::Sin((Time + Beat) * 1.7)) + 0.2 * FMath::Max(0.0, FMath::Sin((Time + Beat) * 0.6))) * (0.45 + 0.55 * Tired);
		if (bReel)
		{
			Line -= (1.7 - 1.3 * Pull) * Dt;
			Tension += (0.95 * Pull - 0.16) * Dt;
		}
		else
		{
			Line += Pull * 0.7 * Dt;
			Tension -= 0.55 * Dt;
		}
		Slack = Tension <= 0.02 ? Slack + Dt : 0.0;
		Tension = FMath::Max(0.0, Tension);
		if (Tension >= 1.0 || Slack > 3.5 || Line > 60.0) Go(EFishing::Lost);
		else if (Line < 2.2) Go(EFishing::Landed);
		break;
	}
	case EFishing::Landed:
	case EFishing::Lost:
		Tension = FMath::Max(0.0, Tension - Dt);
		if (Time > 3.0) Go(EFishing::Idle);
		break;
	default:
		break;
	}
}

PlanetGear::FArms PlanetGear::Lamp()
{
	FArms A;
	A.Hands[0] = FVector(33.0, -11.0, -25.0);
	A.Elbows[0] = FVector(-6.0, -50.0, -34.0);
	A.Shaft[0] = FVector::ForwardVector;
	A.Fingers[0] = FVector(0.0, 0.94, 0.34).GetSafeNormal();
	A.Hold[0] = A.Grip[0] = 1.0;
	return A;
}

double PlanetGear::Burn(double Fuel, double Rain, double Dt)
{
	return FMath::Max(0.0, Fuel - Dt * (1.0 + 7.0 * FMath::Square(FMath::Clamp(Rain, 0.0, 1.0))));
}

double PlanetGear::Flames(double Fuel, double Age)
{
	return FMath::SmoothStep(0.0, 6.0, Age) * FMath::SmoothStep(0.0, 70.0, Fuel);
}

double PlanetGear::Flicker(double Time)
{
	return 1.0 + 0.09 * FMath::Sin(Time * 11.3) + 0.07 * FMath::Sin(Time * 17.9 + 1.3) + 0.05 * FMath::Sin(Time * 29.7 + 0.4);
}
