#include "PlanetFleet.h"

namespace
{
	/** Sideways pull the tyres hold, in weights. */
	constexpr double TyreGrip = 0.85;
	using EMove = PlanetFleet::EMove;
	const FVector AlongX = FVector::ForwardVector, AcrossY = FVector::RightVector, UpZ = FVector::UpVector;

#define PART(Name) TEXT("/Game/ProceduralPlanet/Explorer/" Name "." Name)

	const TCHAR* const BikeWheel = TEXT("/Game/ProceduralPlanet/Explorer/SM_WheelBicycle.SM_WheelBicycle");
	const TCHAR* const MotoWheel = TEXT("/Game/ProceduralPlanet/Explorer/SM_WheelMotorbike.SM_WheelMotorbike");
	const TCHAR* const CarWheel = TEXT("/Game/ProceduralPlanet/Explorer/SM_WheelCar.SM_WheelCar");

	PlanetFleet::FTurning Wheel(const TCHAR* Mesh, double X, double Y, double Radius, bool bSteers, double Travel = 0.0, int32 On = INDEX_NONE)
	{
		PlanetFleet::FTurning Out;
		Out.Mesh = Mesh;
		Out.Place = FVector(X, Y, Radius);
		Out.Radius = Radius;
		Out.bSteers = bSteers;
		Out.Travel = Travel;
		Out.On = On;
		return Out;
	}

	/** A part on a hinge. */
	PlanetFleet::FTurning Hinge(const TCHAR* Mesh, const FVector& Place, const FVector& Axis, PlanetFleet::EMove By, double Swing, int32 On = INDEX_NONE)
	{
		PlanetFleet::FTurning Out;
		Out.Mesh = Mesh;
		Out.Place = Place;
		Out.Axis = Axis.GetSafeNormal();
		Out.By = By;
		Out.Swing = Swing;
		Out.On = On;
		return Out;
	}

	PlanetFleet::FTurning Blades(const TCHAR* Mesh, const FVector& Place, const FVector& Axis, double Turns, int32 On = INDEX_NONE, double Leans = 0.0)
	{
		PlanetFleet::FTurning Out;
		Out.Mesh = Mesh;
		Out.Place = Place;
		Out.Axis = Axis;
		Out.Turns = Turns;
		Out.By = PlanetFleet::EMove::Engine;
		Out.On = On;
		Out.Swing = Leans;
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
			// Fork and handlebar turn about the head tube and carry the wheel, as far as both arms can follow. The cranks come third, geared down: PlanetRider reads their angle.
			M.Turning = { Hinge(PART("SM_BikeFork"), FVector(38.0, 0.0, 84.0), FVector(-6.0, 0.0, 22.0), EMove::Steer, 25.0),
				Wheel(BikeWheel, 54.0, 0.0, 34.0, false, 0.0, 0),
				Wheel(PART("SM_Crank"), -6.0, 0.0, 90.0, false),
				Wheel(BikeWheel, -52.0, 0.0, 34.0, false),
				Hinge(PART("SM_BikeStand"), FVector(-14.0, -6.0, 28.0), AcrossY, EMove::Stand, 85.0) };
			M.Turning[2].Place = FVector(-6.0, 0.0, 30.0);
			M.Turning[2].By = EMove::Crank;
			M.Grip[0] = M.Grip[1] = 0;
			M.Lamp = FVector(50.0, 0.0, 88.0);
			M.Back = 130.0;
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
			M.Turning = { Hinge(PART("SM_MotoFork"), FVector(49.0, 0.0, 92.0), FVector(-26.0, 0.0, 63.0), EMove::Steer, 23.0),
				Wheel(MotoWheel, 74.0, 0.0, 33.0, false, 7.0, 0),
				Wheel(MotoWheel, -72.0, 0.0, 33.0, false, 7.0),
				Hinge(PART("SM_MotoStand"), FVector(-16.0, -16.0, 30.0), AcrossY, EMove::Stand, 85.0) };
			M.Grip[0] = M.Grip[1] = 0;
			M.Lamp = FVector(70.0, 0.0, 90.0);
			M.Back = 110.0;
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
				Wheel(CarWheel, -128.0, -74.0, 32.0, false), Wheel(CarWheel, -128.0, 74.0, 32.0, false),
				Hinge(PART("SM_CarHelm"), FVector(34.0, -36.0, 86.0), FVector(-0.906, 0.0, 0.423), EMove::Steer, 150.0),
				Hinge(PART("SM_CarDoor"), FVector(52.0, -77.0, 60.0), UpZ, EMove::Door, 62.0) };
			for (int32 i = 0; i < 4; ++i) M.Turning[i].Travel = 11.0;
			M.Grip[0] = M.Grip[1] = 4;
			M.Lamp = FVector(200.0, 0.0, 62.0);
			M.Back = 700.0;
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
			M.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_RotorMain.SM_RotorMain"), FVector(0.0, 0.0, 292.0), FVector::UpVector, 6.0, INDEX_NONE, 7.0),
				Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_RotorTail.SM_RotorTail"), FVector(-560.0, 24.0, 218.0), FVector::RightVector, 14.0),
				Hinge(PART("SM_Stick"), FVector(102.0, -38.0, 70.0), AcrossY, EMove::Stick, 14.0),
				Hinge(PART("SM_Stick"), FVector(102.0, 38.0, 70.0), AcrossY, EMove::Stick, 14.0),
				Hinge(PART("SM_Collective"), FVector(52.0, -64.0, 84.0), AcrossY, EMove::Lift, -14.0) };
			M.Grip[0] = 4;
			M.Grip[1] = 2;
			M.Lamp = FVector(146.0, 0.0, 56.0);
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
			M.Turning = { Blades(TEXT("/Game/ProceduralPlanet/Explorer/SM_Screw.SM_Screw"), FVector(-292.0, 0.0, 0.0), FVector::ForwardVector, 4.0),
				Hinge(PART("SM_SubPlanes"), FVector(-222.0, 0.0, 0.0), AcrossY, EMove::Pitch, 28.0),
				Hinge(PART("SM_SubRudder"), FVector(-222.0, 0.0, 0.0), UpZ, EMove::Yaw, -28.0),
				Hinge(PART("SM_Stick"), FVector(128.0, -30.0, -60.0), AcrossY, EMove::Stick, 16.0),
				Hinge(PART("SM_Stick"), FVector(128.0, 30.0, -60.0), AcrossY, EMove::Stick, 16.0),
				Hinge(PART("SM_SubHatch"), FVector(-80.0, 0.0, 142.0), AcrossY, EMove::Door, -100.0) };
			M.Grip[0] = 3;
			M.Grip[1] = 4;
			M.Lamp = FVector(100.0, 92.0, 62.0);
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
		Boat.Turning = { Hinge(PART("SM_BoatMotor"), FVector(-282.0, 0.0, 60.0), UpZ, EMove::Steer, -32.0),
			Blades(PART("SM_Outboard"), FVector(-306.0, 0.0, 6.0), FVector::ForwardVector, 9.0, 0),
			Hinge(PART("SM_BoatHelm"), FVector(14.0, 0.0, 117.0), FVector(-0.866, 0.0, 0.5), EMove::Steer, 130.0),
			Hinge(PART("SM_Lever"), FVector(34.0, 34.0, 108.0), AcrossY, EMove::Throttle, 32.0) };
		Boat.Grip[0] = Boat.Grip[1] = 2;
		Boat.Lamp = FVector(312.0, 0.0, 108.0);
		FMachine& Plane = Out.Add(EPlanetCraftKind::Plane);
		Plane.Seat = FVector(8.0, -27.0, 104.0);
		Plane.Turning = { Blades(PART("SM_Propeller"), FVector(240.0, 0.0, 124.0), FVector::ForwardVector, 17.0),
			Hinge(PART("SM_PlaneYoke"), FVector(55.0, -27.0, 128.0), -AlongX, EMove::Roll, 65.0),
			Hinge(PART("SM_PlaneYoke"), FVector(55.0, 27.0, 128.0), -AlongX, EMove::Roll, 65.0),
			Hinge(PART("SM_AileronL"), FVector(-26.6, 0.0, 214.0), FVector(-0.031, 1.0, -0.022), EMove::Roll, -22.0),
			Hinge(PART("SM_AileronR"), FVector(-26.6, 0.0, 214.0), FVector(0.031, 1.0, 0.022), EMove::Roll, 22.0),
			Hinge(PART("SM_FlapL"), FVector(-26.6, 0.0, 214.0), FVector(-0.031, 1.0, -0.022), EMove::Flaps, -34.0),
			Hinge(PART("SM_FlapR"), FVector(-26.6, 0.0, 214.0), FVector(0.031, 1.0, 0.022), EMove::Flaps, -34.0),
			Hinge(PART("SM_Elevator"), FVector(-374.0, 0.0, 172.0), AcrossY, EMove::Pitch, 26.0),
			Hinge(PART("SM_Rudder"), FVector(-378.7, 0.0, 236.0), FVector(-0.344, 0.0, 1.0), EMove::Yaw, -26.0),
			Wheel(PART("SM_PlaneWheel"), 62.0, -112.0, 33.0, false), Wheel(PART("SM_PlaneWheel"), 62.0, 112.0, 33.0, false),
			Hinge(PART("SM_TailWheel"), FVector(-352.0, 0.0, 60.0), UpZ, EMove::Yaw, -35.0),
			Hinge(PART("SM_PlaneDoor"), FVector(54.0, -55.0, 130.0), UpZ, EMove::Door, 70.0) };
		Plane.Grip[0] = Plane.Grip[1] = 1;
		Plane.Lamp = FVector(242.0, 0.0, 100.0);
		FMachine& Hybrid = Out.Add(EPlanetCraftKind::Hybrid);
		Hybrid.Seat = FVector(0.0, 0.0, 66.0);
		Hybrid.Turning = { Hinge(PART("SM_Nacelle"), FVector(-30.0, -206.0, 84.0), AcrossY, EMove::Tilt, -90.0),
			Hinge(PART("SM_Nacelle"), FVector(-30.0, 206.0, 84.0), AcrossY, EMove::Tilt, -90.0),
			Blades(PART("SM_Fan"), FVector(-8.0, -206.0, 84.0), FVector::ForwardVector, 11.0, 0),
			Blades(PART("SM_Fan"), FVector(-8.0, 206.0, 84.0), FVector::ForwardVector, -11.0, 1),
			// Throttle under the left hand, stick under the right one.
			Hinge(PART("SM_Throttle"), FVector(34.0, -27.0, 68.0), AcrossY, EMove::Throttle, 20.0),
			Hinge(PART("SM_Stick"), FVector(44.0, 28.0, 60.0), AcrossY, EMove::Stick, 18.0),
			Hinge(PART("SM_HybridCanopy"), FVector(-68.0, 0.0, 112.0), AcrossY, EMove::Door, -52.0),
			Hinge(PART("SM_HybridLeg"), FVector(130.0, -56.0, 48.0), AcrossY, EMove::Legs, 96.0), Hinge(PART("SM_HybridLeg"), FVector(130.0, 56.0, 48.0), AcrossY, EMove::Legs, 96.0),
			Hinge(PART("SM_HybridLeg"), FVector(-150.0, -56.0, 48.0), AcrossY, EMove::Legs, 96.0), Hinge(PART("SM_HybridLeg"), FVector(-150.0, 56.0, 48.0), AcrossY, EMove::Legs, 96.0),
			// The right one goes away from the pilot to turn right.
			Hinge(PART("SM_Pedal"), FVector(84.0, -12.0, 68.0), AcrossY, EMove::Pedals, 14.0), Hinge(PART("SM_Pedal"), FVector(84.0, 12.0, 68.0), AcrossY, EMove::Pedals, -14.0) };
		Hybrid.Grip[0] = 4;
		Hybrid.Grip[1] = 5;
		Hybrid.Lamp = FVector(300.0, 0.0, 58.0);
		return Out;
	}();
	return Others.Find(Kind);
}

TArrayView<const EPlanetCraftKind> PlanetFleet::Kinds()
{
	static const EPlanetCraftKind All[] = { EPlanetCraftKind::Bicycle, EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Helicopter, EPlanetCraftKind::Submarine };
	return All;
}

PlanetFleet::FRoad PlanetFleet::Roll(const FMachine& Machine, const FRoad& Now, double Throttle, double Steer, bool bSprint, double Slope, double WaterCm, double Gravity, double Dt, bool bHandbrake)
{
	FRoad Out = Now;
	// Water takes the speed away, and drowns it past the hubs.
	const double Dry = 1.0 - 0.9 * FMath::SmoothStep(15.0, 90.0, WaterCm);
	const double Top = (Throttle < 0.0 ? FMath::Min(Machine.Back, Machine.Cruise * 0.4) : bSprint ? Machine.Sprint : Machine.Cruise) * Dry;
	const bool bBraking = Throttle * Now.Speed < 0.0 && FMath::Abs(Now.Speed) > 20.0;
	const double Wanted = Throttle * Top;
	double Rate = FMath::IsNearlyZero(Throttle) ? 130.0 : bBraking || FMath::Abs(Wanted) < FMath::Abs(Now.Speed) ? Machine.Brake : Machine.Push;
	// The engine gives less as it nears its top speed.
	if (!bBraking && !FMath::IsNearlyZero(Throttle) && FMath::Abs(Wanted) >= FMath::Abs(Now.Speed)) Rate *= FMath::Clamp(1.4 - FMath::Abs(Now.Speed) / FMath::Max(Top, 1.0), 0.25, 1.0);
	Out.Speed = FMath::FInterpConstantTo(Now.Speed, bHandbrake ? 0.0 : Wanted, Dt, bHandbrake ? Machine.Brake * 0.55 : Rate);
	const double Thrown = (Out.Speed - Now.Speed) / FMath::Max(Dt, 1.0e-4) / FMath::Max(Gravity, 1.0);
	// The slope holds it back or carries it along; at rest the brake holds.
	if (FMath::Abs(Out.Speed) > 30.0 || !FMath::IsNearlyZero(Throttle)) Out.Speed -= FMath::Clamp(Slope, -0.7, 0.7) * Gravity * 0.35 * Dt;
	// Steeper than about 40 degrees it is no longer a road but a wall.
	const double Wall = FMath::SmoothStep(0.6, 0.8, Slope * FMath::Sign(Out.Speed));
	Out.Speed *= FMath::Exp(-6.0 * Wall * Dt);
	Out.Speed = FMath::Clamp(Out.Speed, -FMath::Max(Top, 400.0), Machine.Sprint * 1.15);

	// The wheels turn it, as tight as the tyres can hold at that speed.
	const double Wheels = FMath::Tan(FMath::DegreesToRadians(Machine.Lock)) / FMath::Max(1.0, Machine.Wheelbase);
	const double Hold = (bHandbrake && !Machine.bLeans ? 1.9 : 1.0) * TyreGrip * Gravity / FMath::Max(FMath::Square(Out.Speed), 1.0);
	const double Yaw = Steer * Out.Speed * FMath::Min(Wheels, Hold);
	Out.YawRate = FMath::Lerp(Now.YawRate, Yaw, 1.0 - FMath::Exp(-7.0 * Dt));
	// The rear wheels locked, the tail goes on the way it was going; rolling again they catch it.
	Out.Slide = bHandbrake && !Machine.bLeans ? PlanetHandling::Skid(Now.Slide, Out.YawRate, Out.Speed, 1.8, Dt) : Now.Slide * FMath::Exp(-4.5 * Dt);
	// Pushed hard the nose comes up, braked it goes down; a motorbike at full throttle lifts its front wheel.
	double Nose = FMath::Clamp(Thrown, -1.2, 1.2) * (Machine.bLeans ? 0.035 : 0.05);
	if (Machine.bLeans && Throttle > 0.0) Nose += FMath::Clamp((Thrown - 0.5) * 0.9, 0.0, 0.24);
	Out.Nose = FMath::Lerp(Now.Nose, Nose, 1.0 - FMath::Exp(-5.0 * Dt));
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

FQuat PlanetFleet::Turn(const FTurning& Part, const PlanetHandling::FControls& C, double Angle, double Most)
{
	const double Swing = FMath::DegreesToRadians(FMath::Clamp(Part.Swing, -Most, Most));
	auto Lean = [&C](double By) { return FQuat(FVector::RightVector, -C.Pitch * By) * FQuat(FVector::ForwardVector, -C.Roll * By); };
	double Share = 0.0;
	switch (Part.By)
	{
	case EMove::Road: return (Part.bSteers ? FQuat(FVector::UpVector, C.Steer * FMath::DegreesToRadians(34.0)) : FQuat::Identity) * FQuat(Part.Axis, Angle);
	case EMove::Crank: return FQuat(Part.Axis, Angle);
	case EMove::Engine: return Lean(Swing) * FQuat(Part.Axis, Angle);
	case EMove::Stick: return Lean(Swing);
	case EMove::Steer: Share = C.Steer; break;
	case EMove::Pitch: Share = C.Pitch; break;
	case EMove::Roll: Share = C.Roll; break;
	case EMove::Yaw: Share = C.Yaw; break;
	case EMove::Throttle: Share = C.Throttle; break;
	case EMove::Lift: Share = C.Lift; break;
	case EMove::Flaps: Share = C.Flaps; break;
	case EMove::Legs: Share = 1.0 - C.Gear; break;
	case EMove::Tilt: Share = C.Tilt; break;
	case EMove::Stand: Share = 1.0 - C.Stand; break;
	case EMove::Door: Share = C.Door; break;
	case EMove::Pedals: Share = C.Yaw; break;
	}
	return FQuat(Part.Axis, Share * Swing);
}

FVector PlanetFleet::From(const FMachine& Machine, int32 Part)
{
	const FTurning& P = Machine.Turning[Part];
	return Machine.Turning.IsValidIndex(P.On) ? P.Place - Machine.Turning[P.On].Place : P.Place;
}
