#include "PlanetCraft.h"
#include "ProceduralPlanet.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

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

void APlanetCraft::Setup(AProceduralPlanet* InPlanet, EPlanetCraftKind InKind, UStaticMesh* Mesh, float Scale, UNiagaraSystem* Trail)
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
	if (Trail)
	{
		Exhaust = NewObject<UNiagaraComponent>(this, TEXT("Exhaust"));
		Exhaust->SetupAttachment(Body);
		Exhaust->SetAsset(Trail);
		Exhaust->SetAutoActivate(false);
		Exhaust->RegisterComponent();
		if (Mesh)
		{
			Exhaust->SetRelativeLocation(FVector(Mesh->GetBounds().Origin.X - Mesh->GetBounds().BoxExtent.X, 0.0, 0.0));
		}
	}
	Planet->AddRider(this);
}

void APlanetCraft::Park()
{
	if (!Planet) return;
	const FVector Dir = Planet->DirectionAt(GetActorLocation());
	const double Ground = Planet->GetShape().Height(Dir);
	const double Draft = Kind == EPlanetCraftKind::Boat ? 30.0 : 0.0;
	const double Rest = Kind == EPlanetCraftKind::Boat && Ground < -Draft ? -Draft : FMath::Max(0.0, Ground) + Keel + 5.0;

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
		// Simulation detaches the root; put the camera back on it.
		Park();
	}
	if (Exhaust) Exhaust->Deactivate();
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

	auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	double Throttle = (Down(EKeys::W) || Down(EKeys::Z) || Down(EKeys::Up) ? 1.0 : 0.0) - (Down(EKeys::S) || Down(EKeys::Down) ? 1.0 : 0.0);
	double Steer = (Down(EKeys::D) || Down(EKeys::Right) ? 1.0 : 0.0) - (Down(EKeys::A) || Down(EKeys::Q) || Down(EKeys::Left) ? 1.0 : 0.0);
	double Lift = (Down(EKeys::SpaceBar) ? 1.0 : 0.0) - (Down(EKeys::LeftControl) || Down(EKeys::C) ? 1.0 : 0.0);
	Throttle = FMath::Clamp(Throttle + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY), -1.0, 1.0);
	Steer = FMath::Clamp(Steer + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX), -1.0, 1.0);
	Lift = FMath::Clamp(Lift + PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) - PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis), -1.0, 1.0);
	const bool bBoost = Down(EKeys::LeftShift) || Down(EKeys::Gamepad_FaceButton_Left);

	const FVector Up = Planet->UpAt(GetActorLocation());
	const double Altitude = Planet->AltitudeAt(GetActorLocation());
	const double Ground = Planet->GroundAt(GetActorLocation());
	const double Surface = FMath::Max(0.0, Ground);
	const double Clearance = Altitude - Keel - Surface;
	const bool bOverWater = Ground < -30.0;

	FVector Heading = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Heading.IsNearlyZero()) Heading = FVector::ForwardVector;
	const FVector Velocity = Body->GetPhysicsLinearVelocity();
	double Vertical = FVector::DotProduct(Velocity, Up);

	double TargetSpeed = 0.0, Accel = 600.0, TurnRate = 45.0, Pitch = 0.0, Roll = 0.0;

	if (Kind == EPlanetCraftKind::Hybrid && PC->WasInputKeyJustPressed(EKeys::F))
	{
		bFlying = !bFlying;
	}

	switch (Kind)
	{
	case EPlanetCraftKind::Boat:
	{
		const bool bAfloat = bOverWater && Altitude < 150.0;
		TargetSpeed = bAfloat ? Throttle * (bBoost ? 2600.0 : 1500.0) : 0.0;
		Accel = bAfloat ? 500.0 : 1400.0;
		TurnRate = 40.0 * FMath::Clamp(FMath::Abs(Speed) / 500.0, 0.15, 1.0);
		if (bAfloat)
		{
			const double Swell = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.3) * 6.0;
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
	case EPlanetCraftKind::Plane:
	{
		// Throttle is a lever: it stays where the pilot leaves it.
		Speed = FMath::Clamp(Speed + Throttle * (bBoost ? 1500.0 : 800.0) * Dt, 0.0, bBoost ? 9000.0 : 6000.0);
		TargetSpeed = Speed;
		Accel = 2000.0;
		const bool bHasLift = Speed > 1800.0;
		bFlying = Clearance > 60.0 || (bHasLift && Lift > 0.0);
		Climb = FMath::FInterpTo(Climb, Lift * 28.0, Dt, 2.5f);
		Bank = FMath::FInterpTo(Bank, bFlying ? Steer * 38.0 : 0.0, Dt, 2.5f);
		TurnRate = bFlying ? 40.0 : 35.0 * FMath::Clamp(Speed / 600.0, 0.0, 1.0);
		if (bFlying)
		{
			const double Sink = bHasLift ? 0.0 : (1800.0 - Speed) * 0.8;
			Vertical = FMath::FInterpTo(Vertical, Speed * FMath::Sin(FMath::DegreesToRadians(Climb)) - Sink, Dt, 3.f);
			Pitch = Climb;
			Roll = Bank;
		}
		else
		{
			Vertical = Clearance > 2.0 ? Vertical - 980.0 * Dt : FMath::Max(0.0, -Clearance * 4.0);
		}
		break;
	}
	case EPlanetCraftKind::Hybrid:
	{
		TargetSpeed = Throttle * (bFlying ? (bBoost ? 7000.0 : 3500.0) : (bBoost ? 3200.0 : 1800.0));
		Accel = bFlying ? 1800.0 : 1100.0;
		TurnRate = 70.0;
		if (bFlying)
		{
			Vertical = FMath::FInterpTo(Vertical, Lift * 1600.0, Dt, 3.f);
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

	if (Kind != EPlanetCraftKind::Plane)
	{
		Speed = FMath::FInterpConstantTo(Speed, TargetSpeed, Dt, Accel);
	}

	// Never sink into terrain whose collision is not there yet.
	if (Clearance < -40.0 && !(Kind == EPlanetCraftKind::Boat && bOverWater))
	{
		SetActorLocation(GetActorLocation() - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		Vertical = FMath::Max(0.0, Vertical);
	}
	if (Altitude > 120000.0) Vertical = FMath::Min(Vertical, 0.0);

	Body->SetPhysicsLinearVelocity(Heading * Speed + Up * Vertical);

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

	// Camera orbits with the mouse and drifts back behind the craft.
	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	FRotator View = Boom->GetComponentRotation();
	View.Yaw += MouseX * 2.5 + PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX) * 120.0 * Dt;
	View.Pitch = FMath::Clamp(View.Pitch + MouseY * 2.5 + PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY) * 80.0 * Dt, -70.0, 40.0);
	if (FMath::IsNearlyZero(MouseX) && FMath::Abs(Speed) > 200.0)
	{
		View.Yaw = FMath::FixedTurn(float(View.Yaw), float(NewHeading.Rotation().Yaw), float(60.0 * Dt));
	}
	View.Roll = 0.0;
	Boom->SetWorldRotation(View);
	PC->SetControlRotation(View);

	if (Exhaust)
	{
		const bool bThrust = FMath::Abs(Speed) > 300.0 || (Kind == EPlanetCraftKind::Hybrid);
		if (bThrust != Exhaust->IsActive()) bThrust ? Exhaust->Activate() : Exhaust->Deactivate();
	}
}
