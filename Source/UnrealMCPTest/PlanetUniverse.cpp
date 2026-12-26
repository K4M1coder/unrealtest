#include "PlanetUniverse.h"

FUniversePosition FUniversePosition::Moved(const FVector& Offset) const
{
	FUniversePosition Result = *this;
	auto Carry = [](int64& Sector, double& Local, double By)
	{
		Local += By;
		const double Whole = FMath::FloorToDouble(Local / SectorSize);
		Sector += int64(Whole);
		Local -= Whole * SectorSize;
	};
	Carry(Result.Sector.X, Result.Local.X, Offset.X);
	Carry(Result.Sector.Y, Result.Local.Y, Offset.Y);
	Carry(Result.Sector.Z, Result.Local.Z, Offset.Z);
	return Result;
}

FVector FUniversePosition::To(const FUniversePosition& Other) const
{
	// Sectors are subtracted as whole numbers first, so nothing is lost to their size.
	return FVector(
		double(Other.Sector.X - Sector.X) * SectorSize + (Other.Local.X - Local.X),
		double(Other.Sector.Y - Sector.Y) * SectorSize + (Other.Local.Y - Local.Y),
		double(Other.Sector.Z - Sector.Z) * SectorSize + (Other.Local.Z - Local.Z));
}

FVector PlanetRebaseShift(const FVector& Pivot, double Limit)
{
	return Pivot.SizeSquared() > FMath::Square(Limit) ? -Pivot : FVector::ZeroVector;
}
