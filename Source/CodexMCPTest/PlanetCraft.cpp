#include "PlanetCraft.h"
#include "PlanetFleet.h"
#include "PlanetInput.h"
#include "PlanetMoves.h"
#include "PlanetNav.h"
#include "PlanetSystemView.h"
#include "ProceduralPlanet.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

APlanetCraft::APlanetCraft()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetCollisionProfileName(TEXT("PhysicsActor"));
	Body->SetEnableGravity(false);
	SetRootComponent(Body);

	Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
	Boom->SetupAttachment(Body);
	Boom->SetUsingAbsoluteRotation(true);
	Boom->bUsePawnControlRotation = false;
	Boom->bEnableCameraLag = true;
	Boom->CameraLagSpeed = 12.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(90.f);

	AutoPossessAI = EAutoPossessAI::Disabled;
}

void APlanetCraft::Setup(AProceduralPlanet* InPlanet, EPlanetCraftKind InKind, UStaticMesh* Mesh, float Scale)
{
	Planet = InPlanet;
	Kind = InKind;
	Body->SetStaticMesh(Mesh);
	Body->SetWorldScale3D(FVector(Scale));
	if (Mesh)
	{
		const FBoxSphereBounds Bounds = Mesh->GetBounds();
		Keel = FMath::Max(0.0, (Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale);
		Boom->TargetArmLength = float(FMath::Max(600.0, Bounds.SphereRadius * Scale * 2.6));
		Boom->SocketOffset = FVector(0.0, 0.0, Bounds.SphereRadius * Scale * 0.5);
	}
	Arm = Boom->TargetArmLength;
	if (const PlanetFleet::FMachine* Machine = PlanetFleet::Find(Kind))
	{
		// These are drawn with their pivot on the ground (the submarine in its middle): the camera looks over it.
		if (Machine->Wheelbase > 0.0) Keel = 0.0;
		Middle = Machine->bWater ? 0.0 : Machine->Seat.Z + 30.0;
		Boom->SetRelativeLocation(FVector(0.0, 0.0, Middle));
	}
	if (const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind))
	{
		for (const PlanetFleet::FTurning& Part : Machine->Turning)
		{
			UStaticMeshComponent* Mesh2 = NewObject<UStaticMeshComponent>(this);
			Mesh2->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Part.Mesh));
			Mesh2->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh2->SetupAttachment(Body);
			Mesh2->SetRelativeLocation(Part.Place);
			Mesh2->RegisterComponent();
			Parts.Add(Mesh2);
			PartAngles.Add(0.0);
		}
	}
	Planet->AddRider(this);
}

bool APlanetCraft::FindSeat(FVector& Seat) const
{
	const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind);
	if (Machine) Seat = Machine->Seat;
	return Machine != nullptr;
}

void APlanetCraft::SetInside(bool bNewInside)
{
	FVector Seat;
	bInside = bNewInside && FindSeat(Seat);
	// The eyes of someone seated are 70 cm over the pelvis.
	Boom->SetRelativeLocation(bInside ? Seat + FVector(16.0, 0.0, 72.0) : FVector(0.0, 0.0, Middle));
	Boom->TargetArmLength = bInside ? 0.f : Arm;
	Boom->SocketOffset = bInside ? FVector::ZeroVector : FVector(0.0, 0.0, Arm * 0.19);
	Boom->bDoCollisionTest = !bInside;
	Boom->bEnableCameraLag = !bInside;
	Camera->SetFieldOfView(90.f);
}

void APlanetCraft::TurnParts(float Dt)
{
	const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind);
	if (!Machine) return;
	// A big propeller takes its time to start and to stop.
	Engine = FMath::FInterpTo(Engine, !bDriven ? 0.0 : Kind == EPlanetCraftKind::Submarine || Kind == EPlanetCraftKind::Boat ? FMath::Clamp(Speed / 600.0, -1.0, 1.0) : 1.0, Dt, 1.2f);
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const PlanetFleet::FTurning& Part = Machine->Turning[i];
		PartAngles[i] = FMath::Fmod(PartAngles[i] + (Part.Radius > 0.0 ? (bDriven ? Speed / Part.Radius : 0.0) : Part.Turns * Engine * 2.0 * UE_DOUBLE_PI) * Dt, 2.0 * UE_DOUBLE_PI);
		const FQuat Steer = Part.bSteers ? FQuat(FVector::UpVector, Steering) : FQuat::Identity;
		Parts[i]->SetRelativeRotation(Steer * FQuat(Part.Axis, PartAngles[i]));
	}
}

void APlanetCraft::Park()
{
	if (!Planet) return;
	const FVector Dir = Planet->DirectionAt(GetActorLocation());
	const double Ground = Planet->GetShape().Height(Dir);
	const bool bShip = Kind == EPlanetCraftKind::Boat || Kind == EPlanetCraftKind::Submarine;
	const double Draft = Kind == EPlanetCraftKind::Boat ? 30.0 : PlanetFleet::Afloat;
	const double Level = Planet->GetShape().WaterLevel(Dir);
	const double Rest = bShip && Ground < Level - Draft - (Kind == EPlanetCraftKind::Submarine ? Keel : 0.0) ? Level - Draft : FMath::Max(Level, Ground) + Keel + (Keel > 0.0 ? 5.0 : 0.0);

	const FVector Up = Planet->UpAt(GetActorLocation());
	if (Kind == EPlanetCraftKind::Submarine && Ground < Level && Planet->AltitudeAt(GetActorLocation()) < Level - PlanetFleet::Afloat)
	{
		// Left under water, it stays where it is.
		bFlying = false;
		Speed = Bank = Climb = Yawing = 0.0;
		SetActorLocation(GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	const FVector Location = Planet->GetActorLocation() + Up * (Planet->Radius + Rest);
	FVector Forward = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Forward.IsNearlyZero()) Forward = FVector::ForwardVector;
	SetActorLocationAndRotation(Location, FRotationMatrix::MakeFromZX(Up, Forward).ToQuat(), false, nullptr, ETeleportType::TeleportPhysics);
	bFlying = false;
	Speed = Bank = Climb = Yawing = Steering = 0.0;
}

void APlanetCraft::SetDriven(bool bNewDriven)
{
	if (!bNewDriven) LeaveCosmic();
	Course = INDEX_NONE;
	bDriven = bNewDriven;
	if (!bDriven) SetInside(false);
	if (bDriven)
	{
		Body->SetSimulatePhysics(true);
		Body->SetEnableGravity(false);
		Boom->SetWorldRotation(FRotator(-12.0, GetActorRotation().Yaw, 0.0));
	}
	else
	{
		Body->SetSimulatePhysics(false);
		// Left high up, the craft stays there (space walk); lower, it settles on the surface.
		// Simulation detaches the root; moving the actor puts the camera back on it.
		if (Planet && Planet->AltitudeAt(GetActorLocation()) - Planet->SpaceBase() > PlanetMoves::SpaceAltitude)
		{
			SetActorLocation(GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
		}
		else
		{
			Park();
		}
	}
}

FVector APlanetCraft::GetVelocity() const
{
	if (bCosmic) return Drift;
	return Body->IsSimulatingPhysics() ? Body->GetPhysicsLinearVelocity() : FVector::ZeroVector;
}

void APlanetCraft::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TurnParts(FMath::Min(DeltaSeconds, 0.05f));
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!bDriven || !PC || !Planet || !Body->IsSimulatingPhysics()) return;
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	FPlanetIntent In = UPlanetInput::Read(PC);
	if (bCosmic)
	{
		TickCosmic(In, PC, Dt);
		return;
	}
	if (Course != INDEX_NONE)
	{
		// Touching the controls takes them back. Otherwise: straight up, out of the air.
		if (!In.Move.IsNearlyZero() || In.Lift != 0.0 || Kind != EPlanetCraftKind::Hybrid) Course = INDEX_NONE;
		else
		{
			bFlying = true;
			In.Lift = 1.0;
			In.bBoost = true;
		}
	}
	if (Kind == EPlanetCraftKind::Plane)
	{
		TickPlane(In, PC, Dt);
		return;
	}
	const PlanetFleet::FMachine* Machine = PlanetFleet::Find(Kind);
	if (Machine && Machine->Wheelbase > 0.0)
	{
		TickRoad(In, PC, Dt);
		return;
	}
	const double Throttle = In.Move.X, Steer = In.Move.Y, Lift = In.Lift;
	const bool bBoost = In.bBoost;

	const FVector Up = Planet->UpAt(GetActorLocation());
	const double Altitude = Planet->AltitudeAt(GetActorLocation());
	const double Ground = Planet->GroundAt(GetActorLocation());
	const double WaterTop = Planet->WaterLevelAt(GetActorLocation());
	const double Surface = FMath::Max(WaterTop, Ground);
	const double Clearance = Altitude - Keel - Surface;
	const bool bOverWater = Ground < WaterTop - 30.0;

	FVector Heading = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Heading.IsNearlyZero()) Heading = FVector::ForwardVector;
	const FVector Velocity = Body->GetPhysicsLinearVelocity();
	double Vertical = FVector::DotProduct(Velocity, Up);

	double TargetSpeed = 0.0, Accel = 600.0, TurnRate = 45.0, Pitch = 0.0, Roll = 0.0;
	FVector Stream = FVector::ZeroVector;

	if (Kind == EPlanetCraftKind::Hybrid && In.bModePressed)
	{
		bFlying = !bFlying;
	}

	switch (Kind)
	{
	case EPlanetCraftKind::Boat:
	{
		const bool bAfloat = bOverWater && Altitude - WaterTop < 150.0;
		TargetSpeed = bAfloat ? Throttle * (bBoost ? 2600.0 : 1500.0) : 0.0;
		Accel = bAfloat ? 500.0 : 1400.0;
		TurnRate = 40.0 * FMath::Clamp(FMath::Abs(Speed) / 500.0, 0.15, 1.0);
		if (bAfloat)
		{
			const double Swell = Planet->SeaHeightAt(GetActorLocation());
			Stream = Planet->CurrentAt(GetActorLocation());
			Vertical = FMath::FInterpTo(Vertical, (-30.0 + Swell - (Altitude - Keel)) * 3.0, Dt, 6.f);
			Pitch = FMath::Clamp(Speed / 1500.0, -1.0, 1.0) * 4.0;
			Roll = Steer * FMath::Clamp(Speed / 1500.0, 0.0, 1.0) * 8.0;
		}
		else
		{
			Vertical = Clearance > 2.0 ? Vertical - 980.0 * Dt : FMath::Max(0.0, -Clearance * 4.0);
		}
		break;
	}
	case EPlanetCraftKind::Hybrid:
	{
		// Above the start of space it speeds up with height: orbit and back in a minute or two (D7).
		const double Scale = bFlying ? PlanetMoves::ClimbScale(Altitude - Planet->SpaceBase() - PlanetMoves::SpaceAltitude) : 1.0;
		TargetSpeed = Throttle * (bFlying ? (bBoost ? 7000.0 : 3500.0) * Scale : (bBoost ? 3200.0 : 1800.0));
		Accel = bFlying ? 1800.0 * Scale : 1100.0;
		TurnRate = 70.0;
		if (bFlying)
		{
			Vertical = FMath::FInterpTo(Vertical, Lift * FMath::Max(1600.0 * Scale, PlanetMoves::LiftSpeed(Clearance)), Dt, 3.f);
			Pitch = -Throttle * 6.0;
		}
		else
		{
			// Ride height spring over ground or water.
			Vertical = FMath::FInterpTo(Vertical, (90.0 - Clearance) * 3.5 + Lift * 500.0, Dt, 8.f);
			Pitch = Throttle * 2.0;
		}
		Roll = Steer * FMath::Clamp(Speed / 1800.0, -1.0, 1.0) * 14.0;
		break;
	}
	case EPlanetCraftKind::Helicopter:
	{
		// The rotor must turn before it lifts; no air, no lift.
		const double Air = FMath::Min(1.0, Planet->GetShape().AirShare * 2.0) * FMath::SmoothStep(0.5, 0.9, Engine);
		bFlying = Clearance > 25.0;
		TargetSpeed = bFlying ? Throttle * (bBoost ? Machine->Sprint : Machine->Cruise) : 0.0;
		Accel = bFlying ? Machine->Push : 1500.0;
		TurnRate = bFlying ? 60.0 : 0.0;
		const double Rise = Lift * (Lift < 0.0 ? FMath::Clamp(Clearance * 0.8, 150.0, 1400.0) : 1400.0);
		const bool bDown = Clearance < 5.0 && Lift <= 0.0;
		Vertical = Air < 0.2 ? Vertical - 980.0 * Planet->GetGravityShare() * Dt : bDown ? FMath::Max(0.0, -Clearance * 4.0) : FMath::FInterpTo(Vertical, Rise * Air, Dt, 2.f);
		if (Clearance < 2.0) Vertical = FMath::Max(Vertical, -Clearance * 4.0);
		// It goes where it leans: nose down to speed up, nose up to slow down.
		Climb = FMath::FInterpTo(Climb, bFlying ? FMath::Clamp((TargetSpeed - Speed) / 250.0, -14.0, 14.0) + Speed / Machine->Sprint * 8.0 : 0.0, Dt, 2.f);
		Pitch = -Climb;
		Roll = bFlying ? Steer * (6.0 + 20.0 * FMath::Clamp(Speed / Machine->Cruise, 0.0, 1.0)) : 0.0;
		break;
	}
	case EPlanetCraftKind::Submarine:
	{
		const double Depth = Planet->SeaHeightAt(GetActorLocation()) - Altitude;
		if (bOverWater && Ground < WaterTop - Keel)
		{
			TargetSpeed = Throttle * (bBoost ? Machine->Sprint : Machine->Cruise) * (Throttle < 0.0 ? 0.4 : 1.0);
			Accel = Machine->Push;
			TurnRate = 28.0 * FMath::Clamp(FMath::Abs(Speed) / 300.0, 0.25, 1.0);
			Vertical = FMath::FInterpTo(Vertical, PlanetFleet::Dive(Lift, Depth, Altitude - Keel - Ground), Dt, 2.5f);
			Stream = Planet->CurrentAt(GetActorLocation());
			Pitch = FMath::Clamp(Vertical / 450.0, -1.0, 1.0) * 16.0 * FMath::Clamp(FMath::Abs(Speed) / 500.0, 0.2, 1.0);
			Roll = Steer * FMath::Clamp(Speed / Machine->Cruise, -1.0, 1.0) * 10.0;
		}
		else
		{
			// Aground.
			TargetSpeed = 0.0;
			Accel = 900.0;
			Vertical = Altitude - Keel - Ground > 2.0 ? Vertical - 980.0 * Dt : FMath::Max(0.0, (Ground - Altitude + Keel) * 4.0);
		}
		break;
	}
	default:
		break;
	}

	Speed = FMath::FInterpConstantTo(Speed, TargetSpeed, Dt, Accel);

	// Out of the air and of the pull of the ground: from here it travels between worlds.
	if (Kind == EPlanetCraftKind::Hybrid && bFlying && Planet->Systems && Altitude - Planet->SpaceBase() > PlanetMoves::ZeroGAltitude)
	{
		bCosmic = true;
		Planet->bAdrift = true;
		Drift = Velocity;
		Speed = FMath::Max(0.0, FVector::DotProduct(Velocity, GetActorForwardVector()));
		FreeLook = 10.0;
		return;
	}

	// Never sink into terrain whose collision is not there yet.
	if (Clearance < -40.0 && !((Kind == EPlanetCraftKind::Boat || Kind == EPlanetCraftKind::Submarine) && bOverWater))
	{
		SetActorLocation(GetActorLocation() - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		Vertical = FMath::Max(0.0, Vertical);
	}
	// The ceiling is under the start of space for the boat; only the hybrid goes to orbit (D7).
	if (Kind != EPlanetCraftKind::Hybrid && Altitude > Planet->SpaceBase() + PlanetMoves::SpaceAltitude - 5000.0) Vertical = FMath::Min(Vertical, 0.0);

	Body->SetPhysicsLinearVelocity(Heading * Speed + Stream + Up * Vertical);

	// Attitude: heading turned by the rudder, then pitched and banked.
	const FVector NewHeading = Heading.RotateAngleAxis(Steer * TurnRate * Dt * (Speed < -10.0 ? -1.0 : 1.0), Up);
	const FQuat Level = FRotationMatrix::MakeFromZX(Up, NewHeading).ToQuat();
	const FQuat Target = Level * FRotator(Pitch, 0.0, Roll).Quaternion();
	FQuat Delta = Target * GetActorQuat().Inverse();
	Delta.EnforceShortestArcWith(FQuat::Identity);
	FVector Axis;
	double Angle;
	Delta.ToAxisAndAngle(Axis, Angle);
	Body->SetPhysicsAngularVelocityInRadians(Axis * Angle * 6.0);

	TickCamera(PC, NewHeading, Dt, false);
}

void APlanetCraft::TickRoad(const FPlanetIntent& In, APlayerController* PC, float Dt)
{
	const PlanetFleet::FMachine& Machine = *PlanetFleet::Find(Kind);
	const FVector Location = GetActorLocation(), Up = Planet->UpAt(Location);
	FVector Heading = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Heading.IsNearlyZero()) Heading = FVector::ForwardVector;
	const FVector Side = FVector::CrossProduct(Up, Heading);
	const double Gravity = 980.0 * Planet->GetGravityShare();

	// The ground under each axle, and under each side of a car.
	const double Half = Machine.Wheelbase * 0.5;
	const double Front = Planet->GroundAt(Location + Heading * Half), Rear = Planet->GroundAt(Location - Heading * Half);
	const double Ground = (Front + Rear) * 0.5;
	const double Altitude = Planet->AltitudeAt(Location), Clearance = Altitude - Ground;
	const double Slope = (Front - Rear) / Machine.Wheelbase;
	const double Tilt = Machine.bLeans ? 0.0 : (Planet->GroundAt(Location + Side * 74.0) - Planet->GroundAt(Location - Side * 74.0)) / 148.0;
	const double Water = FMath::Max(0.0, Planet->WaterLevelAt(Location) - Ground);
	bFlying = Clearance > 12.0;

	// What stopped it (a tree, a rock) stops the wheels too.
	const FVector Velocity = Body->GetPhysicsLinearVelocity();
	const double Along = FVector::DotProduct(Velocity, Heading);
	if (FMath::Abs(Along) < FMath::Abs(Speed) - 150.0) Speed = Along;
	double Vertical = FVector::DotProduct(Velocity, Up);

	PlanetFleet::FRoad Road;
	Road.Speed = Speed;
	Road.YawRate = Yawing;
	Road.Lean = Bank;
	const double Level = FMath::Sin(FMath::Atan(Slope));
	if (bFlying)
	{
		// In the air nothing pushes nor turns it.
		Vertical -= Gravity * Dt;
		Yawing *= FMath::Exp(-1.5 * Dt);
	}
	else
	{
		Road = PlanetFleet::Roll(Machine, Road, In.Move.X, In.Move.Y, In.bBoost, Level, Water, FMath::Max(Gravity, 50.0), Dt);
		Speed = Road.Speed;
		Yawing = Road.YawRate;
		// Follows the ground; over a bump taken fast it leaves it.
		const double Follow = FMath::Min(Speed * FMath::Clamp(Slope, -1.0, 1.0), 900.0) - Clearance * 12.0;
		Vertical = Follow < Vertical - Gravity * Dt ? FMath::Max(Follow, Vertical - Gravity * Dt * 2.0) : Follow;
	}
	if (Clearance < -40.0)
	{
		SetActorLocation(Location - Up * Clearance, false, nullptr, ETeleportType::TeleportPhysics);
		Vertical = FMath::Max(0.0, Vertical);
	}
	Body->SetPhysicsLinearVelocity(Heading * Speed + Up * Vertical);

	Bank = FMath::FInterpTo(Bank, Road.Lean, Dt, 8.f);
	Climb = FMath::FInterpTo(Climb, bFlying ? Climb * 0.98 : FMath::Atan(Slope), Dt, 12.f);
	const double Wheels = FMath::DegreesToRadians(Machine.Lock) / (1.0 + FMath::Square(Speed / 900.0));
	Steering = FMath::FInterpTo(Steering, In.Move.Y * Wheels, Dt, 8.f);
	const FVector NewHeading = Heading.RotateAngleAxis(FMath::RadiansToDegrees(Yawing) * Dt, Up);
	const FQuat Target = FRotationMatrix::MakeFromZX(Up, NewHeading).ToQuat()
		* FRotator(FMath::RadiansToDegrees(Climb), 0.0, FMath::RadiansToDegrees(Bank - FMath::Atan(Tilt))).Quaternion();
	FQuat Delta = Target * GetActorQuat().Inverse();
	Delta.EnforceShortestArcWith(FQuat::Identity);
	FVector Axis;
	double Angle;
	Delta.ToAxisAndAngle(Axis, Angle);
	Body->SetPhysicsAngularVelocityInRadians(Axis * Angle * 12.0);
	TickCamera(PC, NewHeading, Dt, false);
}

void APlanetCraft::SetCosmicVelocity(const FVector& World)
{
	Drift = World;
	Speed = FVector::DotProduct(World, GetActorForwardVector());
}

void APlanetCraft::SetCourse(int32 Target)
{
	Course = Kind == EPlanetCraftKind::Hybrid && Planet && Planet->Systems && Target >= 0 && Target < Planet->Systems->GetBodyCount()
		&& (bCosmic || Target != Planet->Systems->GetReference()) ? Target : INDEX_NONE;
}

void APlanetCraft::LeaveCosmic()
{
	if (!bCosmic || !Planet) return;
	bCosmic = false;
	Planet->bAdrift = false;
	// The vertical of the place becomes that of the world: the view turns with everything else, nobody notices.
	const FQuat Before = GetActorQuat();
	Planet->Recenter(GetActorLocation());
	const FQuat Turn = GetActorQuat() * Before.Inverse();
	Boom->SetWorldRotation(Turn * Boom->GetComponentQuat());
	Drift = Turn.RotateVector(Drift).GetClampedToMaxSize(PlanetNav::SlowSpeed);
	const FVector Up = Planet->UpAt(GetActorLocation());
	Speed = FVector::DotProduct(Drift, FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal());
	if (Body->IsSimulatingPhysics()) Body->SetPhysicsLinearVelocity(Drift);
}

void APlanetCraft::TickCosmic(const FPlanetIntent& In, APlayerController* PC, float Dt)
{
	UPlanetSystemComponent& Space = *Planet->Systems;
	const FVector Location = GetActorLocation();
	if (Space.IsLeaping())
	{
		// Between two stars: the ship holds its heading until it comes out.
		Course = INDEX_NONE;
		Speed = 0.0;
		Drift = FVector::ZeroVector;
		Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, 115.f, Dt, 1.5f));
		TickCamera(PC, GetActorForwardVector(), Dt, true);
		return;
	}
	const double Above = Planet->AltitudeAt(Location) - Planet->SpaceBase() - PlanetMoves::SpaceAltitude;
	if (Above < 5000.0)
	{
		if (Course == Space.GetReference()) Course = INDEX_NONE;
		LeaveCosmic();
		return;
	}
	if (!In.Move.IsNearlyZero() || In.Lift != 0.0) Course = INDEX_NONE;

	const double Room = FMath::Min(Above - 5000.0, Space.RoomAround(Location));
	const FVector Forward = GetActorForwardVector(), Right = GetActorRightVector(), Top = GetActorUpVector();
	double Throttle = In.Move.X;
	FVector Spin = Top * FMath::DegreesToRadians(In.Move.Y * 45.0) - Right * FMath::DegreesToRadians(In.Lift * 45.0);
	if (Course != INDEX_NONE)
	{
		const FVector Centre = Planet->GetActorLocation();
		FVector Goal = Space.GetBodyCentre(Course);
		if (Course == Space.GetReference())
		{
			// Over the lit side, on the side one comes from.
			const FVector Site = ((Location - Centre).GetSafeNormal() + Space.GetSunDirection() * 1.2).GetSafeNormal();
			Goal = Centre + Site * double(Planet->Radius);
			if (FVector::DotProduct((Location - Centre).GetSafeNormal(), Site) > 0.96 || Above < Planet->Radius * 0.3) Goal = Centre;
		}
		const FVector Way = Course == Space.GetReference() && Goal == Centre ? (Centre - Location).GetSafeNormal()
			: PlanetNav::Aim(Location - Centre, Goal - Centre, double(Planet->Radius) + Planet->GetShape().MountainHeight);
		const FQuat Turn = FQuat::FindBetweenNormals(Forward, Way);
		FVector Axis;
		double Angle;
		Turn.ToAxisAndAngle(Axis, Angle);
		Spin = Axis * FMath::Clamp(Angle * 2.5, 0.0, FMath::DegreesToRadians(70.0));
		Throttle = FMath::Clamp((FVector::DotProduct(Forward, Way) - 0.9) * 12.0, 0.0, 1.0);
	}
	else if (FMath::IsNearlyZero(In.Move.Y))
	{
		// Near a world the wings come level with its horizon by themselves.
		const FVector Up = Planet->UpAt(Location);
		const FVector Level = FVector::VectorPlaneProject(Up, Forward);
		if (Above < Planet->Radius * 2.0 && Level.Size() > 0.3) Spin += Forward * (FVector::DotProduct(FVector::CrossProduct(Top, Level.GetSafeNormal()), Forward) * 0.6);
	}
	Body->SetPhysicsAngularVelocityInRadians(Spin);

	const double Wanted = Throttle * PlanetNav::TopSpeed(Room, In.bBoost || Course != INDEX_NONE);
	// Quick to slow down: it must hold what the room allows at every moment.
	Speed = FMath::Lerp(Speed, Wanted, 1.0 - FMath::Exp(-(FMath::Abs(Wanted) < FMath::Abs(Speed) ? 4.0 : 1.2) * Dt));
	Drift = FMath::Lerp(Drift, Forward * Speed, 1.0 - FMath::Exp(-4.0 * Dt));
	Drift = Drift.GetClampedToMaxSize(PlanetNav::TopSpeed(Room, true));
	Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Planet->Slide(-Drift * Dt, this);
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, float(90.0 + 14.0 * FMath::Clamp(FMath::Loge(FMath::Max(1.0, Drift.Size() / 1.0e6)) / 8.0, 0.0, 1.0)), Dt, 3.f));
	TickCamera(PC, Forward, Dt, true);
}

void APlanetCraft::TickCamera(APlayerController* PC, const FVector& Heading, float Dt, bool bChase)
{
	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	const float PadX = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX), PadY = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	const bool bLooking = !FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY) || FMath::Abs(PadX) > 0.15f || FMath::Abs(PadY) > 0.15f;
	FreeLook = bLooking ? 0.0 : FreeLook + Dt;

	if (bChase && FreeLook > 1.5)
	{
		// Behind and a little above the plane, turning with it through loops and rolls.
		const FQuat Want = GetActorQuat() * FRotator(-10.0, 0.0, 0.0).Quaternion();
		Boom->SetWorldRotation(FQuat::Slerp(Boom->GetComponentQuat(), Want, FMath::Clamp(5.0 * Dt, 0.0, 1.0)));
		PC->SetControlRotation(Boom->GetComponentRotation());
		return;
	}
	FRotator View = Boom->GetComponentRotation();
	View.Yaw += MouseX * 2.5 + PadX * 120.0 * Dt;
	View.Pitch = FMath::Clamp(View.Pitch + MouseY * 2.5 + PadY * 80.0 * Dt, -70.0, 40.0);
	if (!bLooking && FMath::Abs(Speed) > 200.0)
	{
		View.Yaw = FMath::FixedTurn(float(View.Yaw), float(Heading.Rotation().Yaw), float(60.0 * Dt));
	}
	View.Roll = FMath::FInterpTo(View.Roll, 0.0, Dt, 4.f);
	Boom->SetWorldRotation(View);
	PC->SetControlRotation(View);
}

void APlanetCraft::TickPlane(const FPlanetIntent& In, APlayerController* PC, float Dt)
{
	const double Cruise = PlanetMoves::CruiseScale(Planet->Radius);
	const double Throttle = In.Move.X, Steer = In.Move.Y, Stick = In.Lift;
	const FVector Location = GetActorLocation();
	const FVector Up = Planet->UpAt(Location);
	const double Altitude = Planet->AltitudeAt(Location);
	const double Surface = FMath::Max(Planet->WaterLevelAt(Location), Planet->GroundAt(Location));
	const double Clearance = Altitude - Keel - Surface;

	// Speed: the throttle is a lever; the burst is a kick of speed, then the afterburner while the key is held.
	const double Normal = 6000.0 * Cruise, Afterburner = 9000.0 * Cruise, Stall = 1200.0 * Cruise;
	BurstCooldown = FMath::Max(0.0, BurstCooldown - Dt);
	const bool bBoostPressed = In.bBoost && !bBoostHeld;
	bBoostHeld = In.bBoost;
	if (bBoostPressed && BurstCooldown <= 0.0 && Speed > Stall * 0.5)
	{
		Speed += 2500.0 * Cruise;
		BurstCooldown = 2.5;
		Burst = 1.0;
	}
	Burst = FMath::Max(0.0, Burst - Dt / 1.2);
	// The engine pushes up to the top speed of the moment, never past it; above it (after a burst or a dive,
	// or with the afterburner off) the air brakes the plane back down.
	const double Cap = In.bBoost ? Afterburner : Normal;
	const double Push = Throttle * (In.bBoost ? 2400.0 : 900.0) * Cruise * Dt;
	if (Push < 0.0 || Speed < Cap) Speed = FMath::Min(Speed + Push, FMath::Max(Speed, Cap));
	if (Speed > Cap) Speed = FMath::Max(Cap, Speed - 1800.0 * Cruise * Dt);
	Speed = FMath::Max(0.0, Speed);

	const FVector Forward = GetActorForwardVector(), Right = GetActorRightVector(), Top = GetActorUpVector();
	const double NoseUp = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FVector::DotProduct(Forward, Up), -1.0, 1.0)));
	const double BankDeg = FMath::RadiansToDegrees(FMath::Atan2(-FVector::DotProduct(Right, Up), FVector::DotProduct(Top, Up)));

	const bool bWasFlying = bFlying;
	bFlying = Clearance > 60.0 || (Speed > Stall && Stick > 0.0);
	if (!bFlying)
	{
		// Taxi: level on the ground, steered like a car.
		Speed = FMath::Max(0.0, Speed - (Throttle < 0.0 ? 0.0 : 150.0 * Dt));
		FVector Heading = FVector::VectorPlaneProject(Forward, Up).GetSafeNormal();
		if (Heading.IsNearlyZero()) Heading = FVector::ForwardVector;
		const double Vertical = Clearance > 2.0 ? FVector::DotProduct(Body->GetPhysicsLinearVelocity(), Up) - 980.0 * Dt : FMath::Max(0.0, -Clearance * 4.0);
		if (Clearance < -40.0)
		{
			SetActorLocation(Location - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		Body->SetPhysicsLinearVelocity(Heading * Speed + Up * Vertical);
		const FVector NewHeading = Heading.RotateAngleAxis(Steer * 35.0 * FMath::Clamp(Speed / 600.0, 0.0, 1.0) * Dt, Up);
		FQuat Delta = FRotationMatrix::MakeFromZX(Up, NewHeading).ToQuat() * GetActorQuat().Inverse();
		Delta.EnforceShortestArcWith(FQuat::Identity);
		FVector Axis;
		double Angle;
		Delta.ToAxisAndAngle(Axis, Angle);
		Body->SetPhysicsAngularVelocityInRadians(Axis * Angle * 6.0);
		Camera->SetFieldOfView(90.f);
		TickCamera(PC, NewHeading, Dt, false);
		return;
	}

	// Rates, degrees per second: positive pitch raises the nose, positive roll lowers the right wing.
	// Held stick: the nose comes round, a held stick is a loop. Held A/D: bank to 70 degrees and turn.
	// A/D tapped twice: a full roll.
	const int32 Side = Steer > 0.5 ? 1 : Steer < -0.5 ? -1 : 0;
	const double Now = GetWorld()->GetTimeSeconds();
	if (Side != 0 && Side != SteerSide)
	{
		if (Side == LastTapSide && Now - LastTapTime < 0.3) RollLeft = 360.0 * Side;
		LastTapSide = Side;
		LastTapTime = Now;
	}
	SteerSide = Side;
	const bool bLevelFlight = FMath::Abs(NoseUp) < 75.0;
	double PitchRate = Stick * 95.0;
	double RollRate = 0.0;
	if (!FMath::IsNearlyZero(RollLeft))
	{
		RollRate = FMath::Sign(RollLeft) * 420.0;
		const double Step = FMath::Min(FMath::Abs(RollLeft), 420.0 * Dt);
		RollLeft -= FMath::Sign(RollLeft) * Step;
	}
	else if (Side != 0)
	{
		RollRate = FMath::Clamp((Steer * 70.0 - BankDeg) * 4.0, -250.0, 250.0);
	}
	else if (FMath::Abs(Stick) < 0.1 && bLevelFlight)
	{
		// Hands off, the plane comes back to level flight by itself.
		RollRate = -FMath::Clamp(BankDeg * 2.0, -180.0, 180.0);
	}
	if (FMath::Abs(Stick) < 0.1 && bLevelFlight) PitchRate = -NoseUp * 1.2;
	// Banked wings turn the plane; too slow, the nose drops.
	const double YawRate = FMath::Sin(FMath::DegreesToRadians(BankDeg)) * FMath::Cos(FMath::DegreesToRadians(NoseUp)) * 55.0;
	if (Speed < Stall) PitchRate = FMath::Min(PitchRate, (-60.0 - NoseUp) * 0.8);
	if (!bWasFlying) PitchRate = FMath::Max(PitchRate, 10.0);

	const FVector Spin = Right * -FMath::DegreesToRadians(PitchRate) + Forward * -FMath::DegreesToRadians(RollRate) + Up * FMath::DegreesToRadians(YawRate);
	Body->SetPhysicsAngularVelocityInRadians(Spin);

	// Climbing costs speed, diving gives it; the plane flies where its nose points.
	Speed = FMath::Max(0.0, Speed - 980.0 * 1.5 * FVector::DotProduct(Forward, Up) * Dt);
	const double Sink = Speed < Stall ? (Stall - Speed) * 0.8 : 0.0;
	const FVector Want = Forward * Speed - Up * Sink;
	FVector Velocity = FMath::Lerp(Body->GetPhysicsLinearVelocity(), Want, FMath::Clamp(4.0 * Dt, 0.0, 1.0));

	// Never through terrain whose collision is not there yet, and never above the start of space.
	if (Clearance < -40.0)
	{
		SetActorLocation(Location - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		Velocity = FVector::VectorPlaneProject(Velocity, Up) + Up * FMath::Max(0.0, FVector::DotProduct(Velocity, Up));
	}
	if (Altitude > Planet->SpaceBase() + PlanetMoves::SpaceAltitude - 5000.0 && FVector::DotProduct(Velocity, Up) > 0.0)
	{
		Velocity = FVector::VectorPlaneProject(Velocity, Up);
	}
	Body->SetPhysicsLinearVelocity(Velocity);

	Camera->SetFieldOfView(float(90.0 + 18.0 * Burst + 8.0 * FMath::Clamp((Speed - Normal) / (Afterburner - Normal), 0.0, 1.0)));
	TickCamera(PC, FVector::VectorPlaneProject(Forward, Up).GetSafeNormal(), Dt, true);
}
