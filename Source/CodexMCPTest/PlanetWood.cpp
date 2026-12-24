#include "PlanetWood.h"
#include "PlanetCraft.h"

namespace
{
	/** Height of a tree over the thickness of its foot. */
	constexpr double Slender = 50.0;
	/** J/m3: a 20 cm trunk takes 40 kJ. */
	constexpr double Toughness = 5.0e6;
	/** Share of it left in wood that has lain on the ground for years. */
	constexpr double Rotten = 0.1;
	/** Under this speed, m/s, a vehicle only leans on a trunk. */
	constexpr double LeanSpeed = 3.0;
	/** What branches push back with at rest, Pa. */
	constexpr double Stiff = 250.0;
	constexpr double HalfAir = 0.6;

	PlanetWood::FHull Make(double Mass, double Area, double Half, double Front, double Top, double Span, double SpanAt, double Hold, bool bOpen = false)
	{
		PlanetWood::FHull Out;
		Out.Mass = Mass;
		Out.Area = Area;
		Out.Half = Half;
		Out.Front = Front;
		Out.Top = Top;
		Out.Span = Span;
		Out.SpanAt = SpanAt;
		Out.Hold = Hold;
		Out.bOpen = bOpen;
		return Out;
	}
}

double PlanetWood::CrownShare(const FString& Mesh)
{
	if (Mesh.Contains(TEXT("Spruce"))) return 0.05;
	return Mesh.Contains(TEXT("Pine")) ? 0.5 : 0.35;
}

bool PlanetWood::IsDeadWood(const FString& Mesh)
{
	return Mesh.Contains(TEXT("Debris")) || Mesh.Contains(TEXT("Stump")) || Mesh.Contains(TEXT("Log_"));
}

const PlanetWood::FHull& PlanetWood::Hull(EPlanetCraftKind Kind)
{
	static const FHull Boat = Make(900.0, 3.0, 1.1, 3.0, 1.6, 0.0, 0.0, 8.0);
	static const FHull Plane = []()
	{
		FHull Out = Make(1200.0, 9.0, 0.7, 2.6, 2.3, 4.9, 2.1, 8.0);
		Out.Run = 40.0;
		Out.Climb = 0.3;
		return Out;
	}();
	static const FHull Hybrid = Make(3000.0, 9.0, 1.2, 3.2, 1.8, 2.9, 0.9, 14.0);
	static const FHull Bicycle = Make(90.0, 0.6, 0.35, 0.9, 1.7, 0.0, 0.0, 4.0, true);
	static const FHull Motorbike = Make(280.0, 0.9, 0.4, 1.1, 1.6, 0.0, 0.0, 5.0, true);
	static const FHull Car = Make(1400.0, 2.2, 0.9, 2.1, 1.5, 0.0, 0.0, 11.0);
	static const FHull Helicopter = Make(1500.0, 8.0, 0.9, 1.9, 2.6, 5.2, 2.9, 5.0);
	static const FHull Submarine = Make(8000.0, 6.0, 1.2, 3.0, 2.6, 0.0, 0.0, 8.0);
	switch (Kind)
	{
	case EPlanetCraftKind::Boat: return Boat;
	case EPlanetCraftKind::Plane: return Plane;
	case EPlanetCraftKind::Hybrid: return Hybrid;
	case EPlanetCraftKind::Bicycle: return Bicycle;
	case EPlanetCraftKind::Motorbike: return Motorbike;
	case EPlanetCraftKind::Helicopter: return Helicopter;
	case EPlanetCraftKind::Submarine: return Submarine;
	default: return Car;
	}
}

double PlanetWood::Trunk(const FTree& Tree, double At)
{
	if (Tree.Height <= 0.0) return 0.0;
	return Tree.Height / Slender * FMath::Clamp(1.0 - At / Tree.Height, 0.0, 1.0);
}

double PlanetWood::BreakEnergy(double Thickness)
{
	return Toughness * Thickness * Thickness * Thickness;
}

double PlanetWood::Meets(const FHull& Hull, const FTree& Tree, double Side, double Foot)
{
	const double Off = FMath::Abs(Side) - Trunk(Tree, 0.0) * 0.5;
	// The lowest part in line with it, never under its foot (the ground rises towards the tree).
	const double Low = FMath::Max(Foot, 0.0);
	if (Off < Hull.Half && Low < Tree.Height && Foot + Hull.Top > 0.0) return Low;
	const double Wing = Foot + Hull.SpanAt;
	return Hull.Span > 0.0 && Off < Hull.Span && Wing > 0.0 && Wing < Tree.Height ? Wing : -1.0;
}

PlanetWood::FStrike PlanetWood::Strike(const FHull& Hull, const FTree& Tree, double At, double Speed, double Spent)
{
	FStrike Out;
	const double Left = Speed * Speed - 2.0 * FMath::Max(0.0, BreakEnergy(Trunk(Tree, At)) - Spent) / Hull.Mass;
	Out.bBreaks = Speed > 0.0 && Left > 0.0;
	Out.bFalls = Out.bBreaks && At < Tree.Height * 0.5;
	Out.Speed = Out.bBreaks ? FMath::Sqrt(Left) : 0.0;
	return Out;
}

double PlanetWood::Wound(const FHull& Hull, double Speed)
{
	return Speed > LeanSpeed ? 0.5 * Hull.Mass * Speed * Speed : 0.0;
}

double PlanetWood::DeadThickness(const FVector& Size)
{
	// Roots and broken branches make the box wider than the wood.
	return FMath::Clamp(0.4 * FMath::Min3(Size.X, Size.Y, Size.Z), 0.1, 0.6);
}

PlanetWood::FStrike PlanetWood::StrikeDead(const FHull& Hull, double Thickness, double Speed, double Spent)
{
	FStrike Out;
	const double Left = Speed * Speed - 2.0 * FMath::Max(0.0, Rotten * BreakEnergy(Thickness) - Spent) / Hull.Mass;
	Out.bBreaks = Speed > 0.0 && Left > 0.0;
	Out.Speed = Out.bBreaks ? FMath::Sqrt(Left) : 0.0;
	return Out;
}

PlanetWood::FBrush PlanetWood::Brush(const FHull& Hull, const FTree& Tree, double Side, double Along, double Foot)
{
	FBrush Out;
	const double Deep = Tree.Height - Tree.CrownBase;
	if (Deep <= 0.0 || Tree.Crown <= 0.0) return Out;
	const double Low = FMath::Max(Foot, Tree.CrownBase), High = FMath::Min(Foot + Hull.Top, Tree.Height);
	if (High <= Low || Hull.Top <= 0.0) return Out;
	// Widest a third of the way up, closing to a point at the top.
	const double Up = ((Low + High) * 0.5 - Tree.CrownBase) / Deep;
	const double Round = Tree.Crown * (Up < 0.33 ? 0.6 + 0.4 * Up / 0.33 : 1.0 - (Up - 0.33) / 0.67);
	const double Wide2 = Round * Round - Along * Along;
	if (Wide2 <= 0.0) return Out;
	const double Wide = FMath::Sqrt(Wide2), Reach = Hull.Reach();
	const double From = FMath::Max(Side - Wide, -Reach), To = FMath::Min(Side + Wide, Reach);
	if (To <= From) return Out;
	Out.Share = (To - From) / (2.0 * Reach) * (High - Low) / Hull.Top;
	Out.Arm = (From + To) * 0.5;
	return Out;
}

PlanetWood::FBrush PlanetWood::Sum(const FBrush& A, const FBrush& B)
{
	FBrush Out;
	const double Share = A.Share + B.Share;
	if (Share <= 0.0) return Out;
	Out.Share = FMath::Min(1.0, Share);
	Out.Arm = (A.Arm * A.Share + B.Arm * B.Share) / Share;
	return Out;
}

PlanetWood::FDrag PlanetWood::Drag(const FHull& Hull, const FBrush& Brush, double Speed)
{
	FDrag Out;
	if (Speed <= 0.0 || Brush.Share <= 0.0) return Out;
	// Almost at rest the branches only lean on it: no push of their own.
	const double Force = Brush.Share * Hull.Area * (Stiff * FMath::Min(1.0, Speed / 2.0) + HalfAir * Speed * Speed);
	const double Inertia = Hull.Mass * FMath::Square(FMath::Max(Hull.Reach(), 1.0)) / 3.0;
	Out.Slow = Force / Hull.Mass;
	Out.Yaw = Force * Brush.Arm / Inertia;
	Out.Roll = Out.Yaw * 0.6;
	return Out;
}

void PlanetWood::Count(FStrip& Strip, const FHull& Hull, const FTree& Tree, double Side, double Along)
{
	double Length, Needed;
	if (Hull.Climb <= 0.0)
	{
		Length = FMath::Sqrt(Side * Side + Along * Along) - Tree.Crown;
		Needed = Hull.Reach() + 1.5;
	}
	else
	{
		if (Along < 0.0 || FMath::Abs(Side) > Hull.Reach() + 1.0 + Tree.Crown * 0.7) return;
		Length = FMath::Max(0.0, Along - Tree.Crown * 0.7);
		Needed = Hull.Run + (Tree.Height + 2.0) / Hull.Climb;
	}
	if (Length - Needed < Strip.Length - Strip.Needed)
	{
		Strip.Length = Length;
		Strip.Needed = Needed;
	}
}

void PlanetWood::FTopple::Step(double Height, double Pull, double End, double Dt)
{
	if (bDown || Height <= 0.0) return;
	// A rod on its foot; the crown brakes it in the air. Small steps: the same fall at any frame rate.
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Dt * 120.0), 1, 24);
	const double H = Dt / Steps;
	for (int32 i = 0; i < Steps; ++i)
	{
		Rate += (1.5 * Pull / Height * FMath::Sin(FMath::Max(Angle, 0.02)) - 0.35 * Rate * FMath::Abs(Rate)) * H;
		Angle += Rate * H;
		if (Angle < End) continue;
		Angle = End;
		// The branches spring back a little, once or twice.
		Rate = Rate > 0.25 ? -0.18 * Rate : 0.0;
		if (Rate == 0.0) { bDown = true; return; }
	}
}

void PlanetWood::FTopple::Push(double Past, double At, double End, double Dt)
{
	if (bDown || Past <= 0.0 || Dt <= 0.0) return;
	const double Least = FMath::Min(End, FMath::Atan(Past / FMath::Max(At, 0.8)));
	if (Least <= Angle) return;
	Rate = FMath::Max(Rate, FMath::Min((Least - Angle) / Dt, 2.0));
	Angle = Least;
}

double PlanetWood::Dragged(double Speed, double Height, double Seconds)
{
	constexpr double Fade = 0.25;
	return FMath::Min(Speed * Fade, Height * 0.5) * (1.0 - FMath::Exp(-FMath::Max(0.0, Seconds) / Fade));
}

double PlanetWood::Jolt(double Before, double After, double Dt)
{
	const double Lost = Before - After - 30.0 * Dt;
	return Lost > 2.0 ? Lost : 0.0;
}

bool PlanetWood::FStrain::Take(double Loss, double Hold, double Dt)
{
	Taken = Taken * FMath::Exp(-Dt) + Loss;
	return Taken > Hold;
}
