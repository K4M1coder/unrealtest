#include "PlanetCraft.h"
#include "PlanetInput.h"
#include "PlanetMoves.h"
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
	Planet->AddRider(this);
}

void APlanetCraft::Park()
{
	if (!Planet) return;
	const FVector Dir = Planet->DirectionAt(GetActorLocation());
	const double Ground = Planet->GetShape().Height(Dir);
	const double Draft = Kind == EPlanetCraftKind::Boat ? 30.0 : 0.0;
	const double Level = Planet->GetShape().WaterLevel(Dir);
	const double Rest = Kind == EPlanetCraftKind::Boat && Ground < Level - Draft ? Level - Draft : FMath::Max(Level, Ground) + Keel + 5.0;

	const FVector Up = Planet->UpAt(GetActorLocation());
	const FVector Location = Planet->GetActorLocation() + Up * (Planet->Radius + Rest);
	FVector Forward = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Forward.IsNearlyZero()) Forward = FVector::ForwardVector;
	SetActorLocationAndRotation(Location, FRotationMatrix::MakeFromZX(Up, Forward).ToQuat(), false, nullptr, ETeleportType::TeleportPhysics);
	bFlying = false;
	Speed = Bank = Climb = 0.0;
}

void APlanetCraft::SetDriven(bool bNewDriven)
{
	bDriven = bNewDriven;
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
	return Body->IsSimulatingPhysics() ? Body->GetPhysicsLinearVelocity() : FVector::ZeroVector;
}

void APlanetCraft::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!bDriven || !PC || !Planet || !Body->IsSimulatingPhysics()) return;
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);

	const FPlanetIntent In = UPlanetInput::Read(PC);
	if (Kind == EPlanetCraftKind::Plane)
	{
		TickPlane(In, PC, Dt);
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
	FVector Drift = FVector::ZeroVector;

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
			Drift = Planet->CurrentAt(GetActorLocation());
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
			Vertical = FMath::FInterpTo(Vertical, Lift * 1600.0 * Scale, Dt, 3.f);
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
	}

	Speed = FMath::FInterpConstantTo(Speed, TargetSpeed, Dt, Accel);

	// Never sink into terrain whose collision is not there yet.
	if (Clearance < -40.0 && !(Kind == EPlanetCraftKind::Boat && bOverWater))
	{
		SetActorLocation(GetActorLocation() - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		Vertical = FMath::Max(0.0, Vertical);
	}
	// The ceiling is under the start of space for the boat; only the hybrid goes to orbit (D7).
	if (Kind != EPlanetCraftKind::Hybrid && Altitude > Planet->SpaceBase() + PlanetMoves::SpaceAltitude - 5000.0) Vertical = FMath::Min(Vertical, 0.0);

	Body->SetPhysicsLinearVelocity(Heading * Speed + Drift + Up * Vertical);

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
