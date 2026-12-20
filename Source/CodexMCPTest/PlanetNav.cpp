#include "PlanetNav.h"
#include "PlanetSystem.h"

double PlanetNav::TopSpeed(double Room, bool bBoost)
{
	// So many times the room left, every second: the same time to cross each power of ten.
	return SlowSpeed + FMath::Max(0.0, Room) * (bBoost ? 0.8 : 0.35);
}

FVector PlanetNav::Aim(const FVector& From, const FVector& Goal, double Radius)
{
	const FVector Straight = (Goal - From).GetSafeNormal();
	const double Along = -FVector::DotProduct(From, Straight);
	const double Safe = Radius * 1.15, Here = From.Size();
	// Moving away from the world, or past it before the goal.
	if (Along <= 0.0 || Along >= (Goal - From).Size()) return Straight;
	const FVector Nearest = From + Straight * Along;
	if (Nearest.Size() >= Safe) return Straight;

	// Round it on the side the way already leans to; any side when it aims at the very middle.
	const FVector Up = From.GetSafeNormal();
	FVector Side = FVector::VectorPlaneProject(Straight, Up).GetSafeNormal();
	if (Side.IsZero())
	{
		FVector Other;
		Up.FindBestAxisVectors(Side, Other);
	}
	if (Here <= Safe) return (Side + Up * FMath::Clamp(3.0 * (Safe - Here) / (Safe - Radius), 0.2, 3.0)).GetSafeNormal();
	// The line that grazes the sphere of safety.
	const double Sine = Safe / Here;
	return (Side * Sine - Up * FMath::Sqrt(FMath::Max(0.0, 1.0 - Sine * Sine))).GetSafeNormal();
}

double PlanetNav::Shown(double Distance)
{
	constexpr double Real = 2.0e9;
	return Distance <= Real ? Distance : Real * (1.0 + FMath::Loge(Distance / Real));
}

double PlanetNav::Sunlight(double StarMass, double Distance)
{
	const double Light = FMath::Pow(FMath::Max(StarMass, 1.0e-3), 3.5);
	const double Real = Light * FMath::Square(PlanetSystem::Astronomical / FMath::Max(Distance, 1.0));
	// The eye gets used to most of the difference: kept whole, half the worlds would be burnt or black.
	return FMath::Clamp(FMath::Pow(Real, 0.6), 0.12, 2.2);
}
