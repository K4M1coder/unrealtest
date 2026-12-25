#include "PlanetSurge.h"
#include "PlanetShape.h"
#include "PlanetWaves.h"

namespace
{
	PlanetSurge::FQuake SurgeOfTheMoment;
	double Bump(double T, double From, double Up, double To, double Down)
	{
		return FMath::SmoothStep(From, From + Up, T) * (1.0 - FMath::SmoothStep(To, To + Down, T));
	}
}

void PlanetSurge::Set(const FQuake& Event) { SurgeOfTheMoment = Event; }
const PlanetSurge::FQuake& PlanetSurge::Get() { return SurgeOfTheMoment; }

double PlanetSurge::Rings(double T)
{
	// Same table as the EDGE shaders. The great wave stands up in three seconds, a wall sixty metres thick; the others rise slowly.
	if (T <= 0.0 || T >= Over) return 0.0;
	return -0.45 * Bump(T, 0.0, Ebb, Arrival, 3.0) + 1.0 * Bump(T, Arrival, 3.0, 105.0, 70.0) - 0.22 * Bump(T, 140.0, 40.0, 195.0, 25.0)
		+ 0.7 * Bump(T, 200.0, 14.0, 235.0, 70.0) - 0.12 * Bump(T, 280.0, 30.0, 320.0, 20.0) + 0.35 * Bump(T, 330.0, 25.0, 375.0, 85.0);
}

double PlanetSurge::Since(const FQuake& Event, const FVector& Local, double Time)
{
	// No front is a straight line: seconds it comes early or late.
	const double Ragged = 1.1 * FMath::Sin(FVector::DotProduct(Local, FVector(0.00037, -0.00052, 0.00029)))
		+ 0.6 * FMath::Sin(FVector::DotProduct(Local, FVector(-0.0011, 0.0009, 0.0013))) + 0.25 * FMath::Sin(FVector::DotProduct(Local, FVector(0.0031, 0.0027, -0.0024)));
	return Time - Event.Start - FVector::Dist(Local, Event.Source) / Event.Speed + Ragged;
}

double PlanetSurge::StormRise(double SeaState)
{
	return 120.0 * FMath::Clamp((SeaState - 1.2) / 0.55, 0.0, 1.0);
}

double PlanetSurge::Sill(const FPlanetShape& Shape, const FVector& Dir)
{
	return FMath::Min(0.004 * FMath::Max(0.0, Shape.Continent(Dir)) * Shape.Radius / 2.2, 3000.0);
}

double PlanetSurge::Flow(const FQuake& Event, const FVector& Local, double Time, double DepthCm, double Open, double Sill)
{
	if (!Event.IsSet()) return 0.0;
	const double Rate = Level(Event, Local, Time + 0.5, DepthCm, Open, 1.0, Sill) - Level(Event, Local, Time - 0.5, DepthCm, Open, 1.0, Sill);
	return Rate > 0.0 ? 800.0 * (1.0 - FMath::Exp(-Rate / 120.0)) : -260.0 * (1.0 - FMath::Exp(Rate / 10.0));
}

double PlanetSurge::Level(const FQuake& Event, const FVector& Local, double Time, double DepthCm, double Open, double SeaState, double Sill)
{
	double Out = StormRise(SeaState) * (1.0 - Open);
	if (Event.IsSet())
	{
		// In deep water it is long and low; it stands up as the bed rises (Green's law, held to what the vertices tell).
		const double Deep = FMath::Clamp(DepthCm / 1500.0, 0.0, 1.0);
		const double Far = 1.0 / FMath::Sqrt(0.5 + FVector::Dist(Local, Event.Source) / 4.0e6);
		Out += Event.Height * Far * (1.0 - 0.7 * Deep) * (1.0 - 0.6 * Open) * Rings(Since(Event, Local, Time) - FMath::Max(-DepthCm, 0.0) / 60.0);
	}
	return Out > 0.0 ? FMath::Max(Out - Sill, 0.0) : Out * FMath::Clamp(1.0 - Sill / 300.0, 0.0, 1.0);
}

double PlanetSurge::Mud(const FQuake& Event, const FVector& Local, double Time, double DepthCm, double Open)
{
	if (!Event.IsSet()) return 0.0;
	const double T = Since(Event, Local, Time) - FMath::Max(-DepthCm, 0.0) / 60.0;
	return FMath::Clamp(Event.Height / 200.0, 0.0, 1.0) * Bump(T, 66.0, 8.0, 400.0, 60.0) * (1.0 - Open) * FMath::Clamp(1.4 - DepthCm / 1500.0, 0.0, 1.0);
}

double PlanetSurge::Lift(double DepthCm, double SoakedS)
{
	// A closed body of a tonne and a half and seven square metres: it leaves the ground in half a metre of water; the doors let it in within two minutes.
	const double Air = FMath::Lerp(1.0, 0.45, FMath::SmoothStep(40.0, 150.0, SoakedS));
	return 1.7 * Air * FMath::Clamp(DepthCm / 80.0, 0.0, 1.0);
}

double PlanetSurge::Swash(const FVector& Local, double DepthCm, double SurfHsCm, double Slope, double PeriodS, double Time)
{
	if (SurfHsCm < 10.0 || DepthCm > 120.0) return 0.0;
	// Run-up of a wave of this height on this slope (Hunt): the slope times the root of the height by the length.
	const double Length = 156.0 * PeriodS * PeriodS;
	const double Up = FMath::Min(FMath::Clamp(Slope, 0.02, 0.25) * FMath::Sqrt(SurfHsCm * Length), 0.7 * SurfHsCm);
	const double Bays = FMath::Sin(FVector::DotProduct(Local, FVector(0.0021, 0.0013, -0.0028))) + 0.6 * FMath::Sin(FVector::DotProduct(Local, FVector(-0.0009, 0.0041, 0.0017)));
	const double Beat = Time / FMath::Max(PeriodS, 0.5) + 0.06 * Bays;
	// Up in a third of the time, back in the rest: water that falls through sand and slides away.
	const double X = Beat - FMath::FloorToDouble(Beat);
	constexpr double Rush = 0.34;
	const double Run = X < Rush ? 0.5 - 0.5 * FMath::Cos(UE_DOUBLE_PI * X / Rush) : 0.5 + 0.5 * FMath::Cos(UE_DOUBLE_PI * (X - Rush) / (1.0 - Rush));
	const double Group = 0.8 + 0.2 * FMath::Sin(UE_DOUBLE_TWO_PI * Time / (6.0 * FMath::Max(PeriodS, 0.5)));
	return Up * Run * Group * (0.8 + 0.12 * Bays) * (1.0 - FMath::SmoothStep(20.0, 120.0, DepthCm));
}

bool PlanetSurge::FindSource(const FPlanetShape& Shape, const FVector& Around, double Least, double Reach, FVector& OutDir)
{
	if (Shape.IsDry()) return false;
	FVector East, North;
	Around.FindBestAxisVectors(East, North);
	double Deepest = -0.55 * Shape.OceanDepth;
	bool bFound = false;
	for (double Far = Least; Far <= Reach && !bFound; Far *= 1.35)
		for (int32 i = 0; i < 24; ++i)
		{
			const double A = UE_DOUBLE_TWO_PI * i / 24.0;
			const FVector Dir = (Around * FMath::Cos(Far / Shape.Radius) + (East * FMath::Cos(A) + North * FMath::Sin(A)) * FMath::Sin(Far / Shape.Radius)).GetSafeNormal();
			const double H = Shape.Height(Dir);
			if (H < Deepest) Deepest = H, OutDir = Dir, bFound = true;
		}
	return bFound;
}

PlanetSurge::FQuake PlanetSurge::EventFor(const FPlanetShape& Shape, const FVector& Around, int64 SlotNumber)
{
	FQuake Out;
	FRandomStream Luck(int32(HashCombineFast(uint32(Shape.Seed) * 7919u, uint32(SlotNumber))));
	Luck.FRand();
	const double Draw = Luck.FRand(), Size = Luck.FRand(), When = Luck.FRandRange(0.1f, 0.7f), Far = Luck.FRandRange(1.0e6f, 5.0e6f);
	FVector Dir;
	if (Draw >= 0.25 || !FindSource(Shape, Around, Far, 3.0 * Far, Dir)) return Out;
	Out.Source = Dir * Shape.Radius;
	Out.Start = (double(SlotNumber) + When) * Slot;
	// Six in ten hardly wet the beach, one in ten goes far inland.
	Out.Height = Size < 0.6 ? FMath::Lerp(40.0, 150.0, Size / 0.6) : Size < 0.9 ? FMath::Lerp(150.0, 450.0, (Size - 0.6) / 0.3) : FMath::Lerp(450.0, 1000.0, (Size - 0.9) / 0.1);
	Out.Speed = FMath::Clamp(FMath::Sqrt(981.0 * 0.6 * Shape.OceanDepth), 1200.0, 2500.0);
	return Out;
}
