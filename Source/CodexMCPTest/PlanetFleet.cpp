#include "PlanetFleet.h"

namespace
{
	/** Sideways pull the tyres hold, in weights. */
	constexpr double TyreGrip = 0.85;

	const TCHAR* const BikeWheel = TEXT("/Game/ProceduralPlanet/Explorer/SM_WheelBicycle.SM_WheelBicycle");
	const TCHAR* const MotoWheel = TEXT("/Game/ProceduralPlanet/Explorer/SM_WheelMotorbike.SM_WheelMotorbike");
	const TCHAR* const CarWheel = TEXT("/Game/ProceduralPlanet/Explorer/SM_WheelCar.SM_WheelCar");

	PlanetFleet::FTurning Wheel(const TCHAR* Mesh, double X, double Y, double Radius, bool bSteers)
	{
		PlanetFleet::FTurning Out;
		Out.Mesh = Mesh;
		Out.Place = FVector(X, Y, Radius);
		Out.Radius = Radius;
		Out.bSteers = bSteers;
		return Out;
	}

	PlanetFleet::FTurning Blades(const TCHAR* Mesh, const FVector& Place, const FVector& Axis, double Turns)
	{
		PlanetFleet::FTurning Out;
		Out.Mesh = Mesh;
		Out.Place = Place;
		Out.Axis = Axis;
		Out.Turns = Turns;
		return Out;
	}

	TMap<EPlanetCraftKind, PlanetFleet::FMachine> Build()
	{
		TMap<EPlanetCraftKind, PlanetFleet::FMachine> Out;
		{
			PlanetFleet::FMachine& M = Out.Add(EPlanetCraftKind::Bicycle);
			M.Mesh = TEXT("/Game/ProceduralPlanet/Explorer/SM_Bicycle.SM_Bicycle");
			M.Name = TEXT("vélo");
			M.Seat = FVector(-22.0, 0.0, 98.0);
			// The cranks come third, geared down: PlanetRider reads their angle.
			M.Turning = { Wheel(BikeWheel, 54.0, 0.0, 34.0, true), Wheel(BikeWheel, -52.0, 0.0, 34.0, false), Wheel(TEXT("/Game/ProceduralPlanet/Explorer/SM_Crank.SM_Crank"), -6.0, 0.0, 90.0, false) };
			M.Turning[2].Place = FVector(-6.0, 0.0, 30.0);
			M.Cruise = 650.0;
			M.Sprint = 1150.0;
			M.Push = 220.0;
			M.Brake = 500.0;
			M.Wheelbase = 106.0;
			M.Lock = 40.0;
			M.bLeans = true;
			M.Distance = 700.0;
		}
		{
			PlanetFleet::FMachine& M = Out.Add(EPlanetCraftKind::Motorbike);
			M.Mesh = TEXT("/Game/ProceduralPlanet/Explorer/SM_Motorbike.SM_Motorbike");
			M.Name = TEXT("moto");
			M.Seat = FVector(-28.0, 0.0, 88.0);
			M.Turning = { Wheel(MotoWheel, 74.0, 0.0, 33.0, true), Wheel(MotoWheel, -72.0, 0.0, 33.0, false) };
			M.Cruise = 2600.0;
			M.Sprint = 4600.0;
			M.Push = 750.0;
			M.Brake = 1000.0;
			M.Wheelbase = 146.0;
			M.Lock = 32.0;
			M.bLeans = true;
			M.Distance = 1300.0;
		}
		{
			PlanetFleet::FMachine& M = Out.Add(EPlanetCraftKind::Car);
			M.Mesh = TEXT("/Game/ProceduralPlanet/Explorer/SM_TownCar.SM_TownCar");
			M.Name = TEXT("voiture");
			M.Seat = FVector(-22.0, -36.0, 46.0);
			M.Turning = { Wheel(CarWheel, 128.0, -74.0, 32.0, true), Wheel(CarWheel, 128.0, 74.0, 32.0, true),
				Wheel(CarWheel, -128.0, -74.0, 32.0, false), Wheel(CarWheel, -128.0, 74.0, 32.0, false) };
			M.Cruise = 2200.0;
			M.Sprint = 3900.0;
			M.Push = 420.0;
			M.Brake = 900.0;
			M.Wheelbase = 256.0;
			M.Lock = 34.0;
			M.Distance = 1900.0;
		}
		{
			PlanetFleet::FMachine& M = Out.Add(EPlanetCraftKind::Helicopter);
			M.Mesh = TEXT("/Game/ProceduralPlanet/Explorer/SM_Helicopter.SM_Helicopter");
			M.Name = TEXT("hélicoptère");
			M.Seat = FVector(70.0, -38.0, 92.0);
			M.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_RotorMain.SM_RotorMain"), FVector(0.0, 0.0, 292.0), FVector::UpVector, 6.0),
				Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_RotorTail.SM_RotorTail"), FVector(-560.0, 24.0, 218.0), FVector::RightVector, 14.0) };
			M.Cruise = 5000.0;
			M.Sprint = 8000.0;
			M.Push = 900.0;
			M.Brake = 900.0;
			M.Distance = 3200.0;
		}
		{
			PlanetFleet::FMachine& M = Out.Add(EPlanetCraftKind::Submarine);
			M.Mesh = TEXT("/Game/ProceduralPlanet/Explorer/SM_Submarine.SM_Submarine");
			M.Name = TEXT("sous-marin");
			M.Seat = FVector(105.0, 0.0, -38.0);
			M.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_Screw.SM_Screw"), FVector(-292.0, 0.0, 0.0), FVector::ForwardVector, 4.0) };
			M.Cruise = 900.0;
			M.Sprint = 1700.0;
			M.Push = 260.0;
			M.Brake = 350.0;
			M.Distance = 1200.0;
			M.bWater = true;
			M.Depth = 2500.0;
		}
		return Out;
	}
}

const PlanetFleet::FMachine* PlanetFleet::Find(EPlanetCraftKind Kind)
{
	static const TMap<EPlanetCraftKind, FMachine> All = Build();
	return All.Find(Kind);
}

const PlanetFleet::FMachine* PlanetFleet::Fit(EPlanetCraftKind Kind)
{
	if (const FMachine* Machine = Find(Kind)) return Machine;
	static const TMap<EPlanetCraftKind, FMachine> Others = []()
	{
		TMap<EPlanetCraftKind, FMachine> Out;
		FMachine& Boat = Out.Add(EPlanetCraftKind::Boat);
		Boat.Seat = FVector(-28.0, 0.0, 92.0);
		Boat.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_Outboard.SM_Outboard"), FVector(-306.0, 0.0, 6.0), FVector::ForwardVector, 9.0) };
		FMachine& Plane = Out.Add(EPlanetCraftKind::Plane);
		Plane.Seat = FVector(8.0, -27.0, 104.0);
		Plane.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_Propeller.SM_Propeller"), FVector(240.0, 0.0, 124.0), FVector::ForwardVector, 17.0) };
		FMachine& Hybrid = Out.Add(EPlanetCraftKind::Hybrid);
		Hybrid.Seat = FVector(0.0, 0.0, 66.0);
		Hybrid.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_Fan.SM_Fan"), FVector(-30.0, -205.0, 78.0), FVector::ForwardVector, 11.0),
			Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_Fan.SM_Fan"), FVector(-30.0, 205.0, 78.0), FVector::ForwardVector, -11.0) };
		return Out;
	}();
	return Others.Find(Kind);
}

TArrayView<const EPlanetCraftKind> PlanetFleet::Kinds()
{
	static const EPlanetCraftKind All[] = { EPlanetCraftKind::Bicycle, EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Helicopter, EPlanetCraftKind::Submarine };
	return All;
}

PlanetFleet::FRoad PlanetFleet::Roll(const FMachine& Machine, const FRoad& Now, double Throttle, double Steer, bool bSprint, double Slope, double WaterCm, double Gravity, double Dt)
{
	FRoad Out = Now;
	// Water takes the speed away, and drowns it past the hubs.
	const double Dry = 1.0 - 0.9 * FMath::SmoothStep(15.0, 90.0, WaterCm);
	const double Top = (Throttle < 0.0 ? FMath::Min(400.0, Machine.Cruise * 0.4) : bSprint ? Machine.Sprint : Machine.Cruise) * Dry;
	const bool bBraking = Throttle * Now.Speed < 0.0 && FMath::Abs(Now.Speed) > 20.0;
	const double Wanted = Throttle * Top;
	double Rate = FMath::IsNearlyZero(Throttle) ? 130.0 : bBraking || FMath::Abs(Wanted) < FMath::Abs(Now.Speed) ? Machine.Brake : Machine.Push;
	// The engine gives less as it nears its top speed.
	if (!bBraking && !FMath::IsNearlyZero(Throttle) && FMath::Abs(Wanted) >= FMath::Abs(Now.Speed)) Rate *= FMath::Clamp(1.4 - FMath::Abs(Now.Speed) / FMath::Max(Top, 1.0), 0.25, 1.0);
	Out.Speed = FMath::FInterpConstantTo(Now.Speed, Wanted, Dt, Rate);
	// The slope holds it back or carries it along; at rest the brake holds.
	if (FMath::Abs(Out.Speed) > 30.0 || !FMath::IsNearlyZero(Throttle)) Out.Speed -= FMath::Clamp(Slope, -0.7, 0.7) * Gravity * 0.35 * Dt;
	// Steeper than about 40 degrees it is no longer a road but a wall.
	const double Wall = FMath::SmoothStep(0.6, 0.8, Slope * FMath::Sign(Out.Speed));
	Out.Speed *= FMath::Exp(-6.0 * Wall * Dt);
	Out.Speed = FMath::Clamp(Out.Speed, -FMath::Max(Top, 400.0), Machine.Sprint * 1.15);

	// The wheels turn it, as tight as the tyres can hold at that speed.
	const double Wheels = FMath::Tan(FMath::DegreesToRadians(Machine.Lock)) / FMath::Max(1.0, Machine.Wheelbase);
	const double Hold = TyreGrip * Gravity / FMath::Max(FMath::Square(Out.Speed), 1.0);
	const double Yaw = Steer * Out.Speed * FMath::Min(Wheels, Hold);
	Out.YawRate = FMath::Lerp(Now.YawRate, Yaw, 1.0 - FMath::Exp(-7.0 * Dt));
	// On two wheels the weight and the turn must line up with the wheels; on four the body sways a little outwards.
	const double Balance = FMath::Atan2(Out.YawRate * Out.Speed, FMath::Max(Gravity, 1.0));
	Out.Lean = Machine.bLeans ? Balance : -0.08 * Balance;
	return Out;
}

double PlanetFleet::Dive(double Lift, double Depth, double Room)
{
	double Up = Lift * 450.0;
	// Near the surface it comes up by itself and stays there until asked to dive.
	if (Lift >= 0.0 && Depth < Afloat + 120.0) Up = (Depth - Afloat) * 2.0;
	if (Depth < Afloat) Up = FMath::Min(Up, (Depth - Afloat) * 3.0);
	// Not into the bottom.
	if (Room < 150.0) Up = FMath::Max(Up, (60.0 - Room) * 3.0);
	return FMath::Clamp(Up, -450.0, 450.0);
}
