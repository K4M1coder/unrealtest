#include "PlanetCraft.h"
#include "PlanetDrift.h"
#include "NiagaraComponent.h"
#include "PlanetFleet.h"
#include "PlanetInput.h"
#include "PlanetMoves.h"
#include "PlanetNav.h"
#include "PlanetSystemView.h"
#include "PlanetWood.h"
#include "ProceduralPlanet.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlanetCockpitView.h"
#include "PlanetDash.h"
#include "PlanetDashView.h"
#include "PlanetKeys.h"
#include "PlanetReadout.h"
#include "PlanetSticks.h"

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
	// The arm trails by its offset (TrailCamera): the engine's lag follows places, and at 500 m/s a frame 14 ms late shook the craft by 7 m.
	Boom->bEnableCameraLag = false;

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
		for (int32 i = 0; i < Machine->Turning.Num(); ++i)
		{
			const PlanetFleet::FTurning& Part = Machine->Turning[i];
			UStaticMeshComponent* Mesh2 = NewObject<UStaticMeshComponent>(this);
			Mesh2->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Part.Mesh));
			Mesh2->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh2->SetupAttachment(Parts.IsValidIndex(Part.On) ? Parts[Part.On].Get() : Body.Get());
			Mesh2->SetRelativeLocation(PlanetFleet::From(*Machine, i));
			// Wheels, cranks and propellers throw their snow off (UPlanetExposure).
			if (Part.By == PlanetFleet::EMove::Road || Part.By == PlanetFleet::EMove::Crank || Part.By == PlanetFleet::EMove::Engine) Mesh2->ComponentTags.Add(TEXT("PlanetSpins"));
			Mesh2->RegisterComponent();
			Parts.Add(Mesh2);
			PartAngles.Add(0.0);
			PartLifts.Add(0.0);
		}
		if (!Machine->Lamp.IsZero())
		{
			Lamp = NewObject<USpotLightComponent>(this);
			Lamp->SetupAttachment(Body);
			Lamp->SetRelativeLocationAndRotation(Machine->Lamp, FRotator(-5.0, 0.0, 0.0));
			Lamp->SetIntensityUnits(ELightUnits::Candelas);
			Lamp->SetIntensity(Kind == EPlanetCraftKind::Bicycle ? 1500.f : 12000.f);
			Lamp->SetOuterConeAngle(Kind == EPlanetCraftKind::Submarine ? 38.f : 27.f);
			Lamp->SetInnerConeAngle(9.f);
			Lamp->SetAttenuationRadius(Kind == EPlanetCraftKind::Bicycle ? 2500.f : 9000.f);
			Lamp->SetCastShadows(false);
			Lamp->SetVisibility(false);
			Lamp->RegisterComponent();
		}
	}
	if (Kind == EPlanetCraftKind::Hybrid) BuildJets();
	Planet->AddRider(this);
}

namespace
{
	/** Outlets of SM_Hybrid as build_craft.py draws them: part that carries it (-1: the body), place, way out, radius, length at full power, cm. */
	struct FOutlet { int32 On; FVector Place, Way; double Radius, Length; };
	const FOutlet ShipOutlets[] = {
		{ 0, FVector(-58.0, 0.0, 0.0), FVector(-1.0, 0.0, 0.0), 25.0, 230.0 }, { 1, FVector(-58.0, 0.0, 0.0), FVector(-1.0, 0.0, 0.0), 25.0, 230.0 },
		{ -1, FVector(-290.0, 0.0, 84.0), FVector(-1.0, 0.0, 0.0), 24.0, 420.0 },
		{ -1, FVector(-106.0, -34.0, 33.0), FVector(0.0, 0.0, -1.0), 13.0, 95.0 }, { -1, FVector(-106.0, 34.0, 33.0), FVector(0.0, 0.0, -1.0), 13.0, 95.0 },
		{ -1, FVector(174.0, -34.0, 33.0), FVector(0.0, 0.0, -1.0), 13.0, 95.0 }, { -1, FVector(174.0, 34.0, 33.0), FVector(0.0, 0.0, -1.0), 13.0, 95.0 } };
	double PowerOf(int32 Outlet, const PlanetHandling::FBurn& Burn) { return Outlet < 2 ? Burn.Nacelle : Outlet == 2 ? Burn.Main : Burn.Belly; }
	double AfterOf(int32 Outlet, const PlanetHandling::FBurn& Burn) { return Outlet < 3 ? Burn.After : 0.0; }
}

void APlanetCraft::BuildJets()
{
	UStaticMesh* Volume = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlasmaJet.M_PlasmaJet"));
	if (!Volume || !Skin) return;
	for (const FOutlet& Outlet : ShipOutlets)
	{
		USceneComponent* On = Parts.IsValidIndex(Outlet.On) ? static_cast<USceneComponent*>(Parts[Outlet.On].Get()) : Body.Get();
		UStaticMeshComponent* Jet = NewObject<UStaticMeshComponent>(this);
		Jet->SetStaticMesh(Volume);
		Jet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Jet->SetCastShadow(false);
		Jet->SetupAttachment(On);
		Jet->SetVisibility(false);
		Jet->RegisterComponent();
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Skin, this);
		Jet->SetMaterial(0, Own);
		Jets.Add(Jet);
		JetSkins.Add(Own);
		// The two engines and the tail throw light around them; the small ones do not.
		UPointLightComponent* Light = nullptr;
		if (JetLights.Num() < 3)
		{
			Light = NewObject<UPointLightComponent>(this);
			Light->SetupAttachment(On);
			Light->SetRelativeLocation(Outlet.Place + Outlet.Way * 60.0);
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetLightColor(FLinearColor(0.35f, 0.55f, 1.f));
			Light->SetAttenuationRadius(1600.f);
			Light->SetCastShadows(false);
			Light->SetVisibility(false);
			Light->RegisterComponent();
			JetLights.Add(Light);
		}
	}
}

void APlanetCraft::TickJets(float Dt)
{
	if (Jets.IsEmpty()) return;
	Bubble(Dt);
	const PlanetHandling::FBurn Want = PlanetHandling::Burn(bDriven, Controls.Tilt, Controls.Throttle, Controls.Lift, bBoosting);
	// They light up at once and die down a little slower.
	for (const auto& [Now, To] : { TPair<double*, double>(&Burning.Nacelle, Want.Nacelle), TPair<double*, double>(&Burning.Main, Want.Main),
		TPair<double*, double>(&Burning.Belly, Want.Belly), TPair<double*, double>(&Burning.After, Want.After) })
	{
		*Now = FMath::FInterpTo(*Now, To, Dt, To > *Now ? 9.f : 5.f);
	}
	for (int32 i = 0; i < Jets.Num(); ++i)
	{
		const FOutlet& Outlet = ShipOutlets[i];
		const double Power = PowerOf(i, Burning), After = AfterOf(i, Burning);
		const bool bLit = Power > 0.02;
		Jets[i]->SetVisibility(bLit);
		if (JetLights.IsValidIndex(i))
		{
			JetLights[i]->SetVisibility(bLit);
			JetLights[i]->SetIntensity(float(5.0 * Power * (1.0 + 2.0 * After)));
		}
		if (!bLit) continue;
		// The cylinder of the engine is 1 m high and 1 m wide, along Z; the jet starts just inside the outlet.
		// Water puts it out within a hand of the outlet.
		const double Long = Outlet.Length * (0.12 + 0.88 * Power) * (1.0 + 0.9 * After) * (1.0 - 0.8 * Wet), Wide = Outlet.Radius * (1.25 + 0.25 * After);
		Jets[i]->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromZ(Outlet.Way).ToQuat(), Outlet.Place + Outlet.Way * (Long * 0.5), FVector(Wide / 50.0, Wide / 50.0, Long / 100.0)));
		JetSkins[i]->SetScalarParameterValue(TEXT("Power"), float(Power));
		JetSkins[i]->SetScalarParameterValue(TEXT("After"), float(After));
		JetSkins[i]->SetScalarParameterValue(TEXT("Slim"), float(Long / Wide));
	}
}

void APlanetCraft::Bubble(float Dt)
{
	const double Before = WetBefore;
	WetBefore = Wet;
	SplashFor = FMath::Max(0.0, SplashFor - Dt);
	if (!Planet || (Wet <= 0.0 && Before <= 0.0 && !Foam)) return;
	const FVector Up = Planet->UpAt(GetActorLocation()), Going = Body->GetPhysicsLinearVelocity();
	if (!Foam)
	{
		Foam = UPlanetDrift::MakeCloud(*this);
		Splash = UPlanetDrift::MakeCloud(*this);
		for (UNiagaraComponent* C : { Foam.Get(), Splash.Get() }) if (C) C->SetUsingAbsoluteRotation(true);
	}
	if (!Foam || !Splash) return;

	// What its engines boil and what the air it brought down lets go.
	const double Power = FMath::Max3(Burning.Nacelle, Burning.Main, Burning.Belly);
	PlanetDrift::FLook Look;
	Look.Rate = Wet > 0.5 ? float(40.0 * Power + 0.12 * Going.Size()) : 0.f;
	Look.Color = FLinearColor(0.75f, 0.92f, 0.95f, 0.35f);
	Look.Rise = FVector(0.0, 0.0, 90.0);
	Look.Fall = FVector(0.0, 0.0, 40.0);
	Look.Box = FVector(160.0, 160.0, 60.0);
	Look.Small = 5.f;
	Look.Large = 45.f;
	Look.Life = 2.2f;
	Foam->SetWorldLocation(GetActorLocation() - GetActorForwardVector() * 380.0);
	UPlanetDrift::Set(Foam, Look, Going * 0.15);

	// Through the surface: the harder, the higher.
	const double Hard = FMath::Clamp((Going.Size() * 0.35 + FMath::Abs(FVector::DotProduct(Going, Up))) / 2200.0, 0.0, 1.0);
	if (Wet > 0.0 && Wet < 1.0 && Wet != Before && Hard > 0.08)
	{
		SplashFor = 0.25;
		SplashHard = FMath::Max(SplashHard, Hard);
	}
	else if (SplashFor <= 0.0) SplashHard = 0.0;
	PlanetDrift::FLook Sheet = SplashFor > 0.0 ? PlanetDrift::Burst(SplashHard, 400.0) : PlanetDrift::FLook();
	Sheet.Rate *= 4.f;
	Sheet.Rise *= 1.0 + SplashHard;
	Sheet.Box = FVector(420.0, 420.0, 20.0);
	const double Altitude = Planet->AltitudeAt(GetActorLocation());
	// Drops in the air: from below the surface hides them.
	const FVector Seen = Camera->GetComponentLocation();
	if (Planet->AltitudeAt(Seen) < Planet->SeaHeightAt(Seen)) Sheet.Rate = 0.f;
	Splash->SetWorldLocation(GetActorLocation() + Up * (Planet->SeaHeightAt(GetActorLocation()) - Altitude));
	UPlanetDrift::Set(Splash, Sheet, Going * 0.25);

	// It lights its own way down there.
	if (Wet > 0.95 && Before <= 0.95 && !bLights) SetLights(bLitBelow = true);
	else if (Wet < 0.5 && bLitBelow) SetLights(bLitBelow = false);
}

void APlanetCraft::GetJets(TArray<FJet>& Out) const
{
	for (int32 i = 0; i < Jets.Num(); ++i)
	{
		const FOutlet& Outlet = ShipOutlets[i];
		const FTransform On = Jets[i]->GetAttachParent()->GetComponentTransform();
		Out.Add({ On.TransformPosition(Outlet.Place), On.TransformVectorNoScale(Outlet.Way), PowerOf(i, Burning), AfterOf(i, Burning) });
	}
}

TArray<float> APlanetCraft::GetBurn() const
{
	TArray<float> Out;
	for (int32 i = 0; i < Jets.Num(); ++i) Out.Add(float(PowerOf(i, Burning)));
	Out.Add(float(Burning.After));
	return Out;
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
	Boom->SetRelativeLocation(bInside ? Seat + PlanetDash::Eye : FVector(0.0, 0.0, Middle));
	Boom->TargetArmLength = bInside ? 0.f : Arm;
	Boom->SocketOffset = bInside ? FVector::ZeroVector : FVector(0.0, 0.0, Arm * 0.19);
	Boom->bDoCollisionTest = !bInside;
	if (bInside) Boom->TargetOffset = Lag = FVector::ZeroVector;
	const PlanetDash::FCabin* Cabin = PlanetDash::Find(Kind);
	Camera->SetFieldOfView(bInside && Cabin ? float(Cabin->View) : 90.f);
	// Ahead and a little down, over the controls, wherever one was looking from outside.
	Head = FRotator(Cabin ? Cabin->Look : -16.0, 0.0, 0.0);
	Boom->SetUsingAbsoluteRotation(!bInside);
	if (bInside) Boom->SetRelativeRotation(Head);
	else Boom->SetWorldRotation(FRotator(-10.0, GetActorRotation().Yaw, 0.0));
	if (bInside && !Cockpit && Kind == EPlanetCraftKind::Hybrid)
	{
		Cockpit = NewObject<UPlanetCockpitView>(this);
		Cockpit->SetupAttachment(Body);
		Cockpit->RegisterComponent();
	}
	if (Cockpit) Cockpit->Show(bInside);
	if (bInside && !Dash && Cabin)
	{
		Dash = NewObject<UPlanetDashView>(this);
		Dash->SetupAttachment(Body);
		Dash->RegisterComponent();
		TArray<FVector> Places;
		if (const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind)) for (const PlanetFleet::FTurning& Part : Machine->Turning) Places.Add(Part.Place);
		Dash->Build(*Cabin, Body, Parts, Places);
	}
	if (Dash) Dash->Show(bInside);
	DashHeight = Planet ? Planet->AltitudeAt(GetActorLocation()) : 0.0;
	DashClimb = 0.0;
	// The canopy mirrored the engines behind the seat: a blue halo in the middle of the view, at night and in space.
	for (UPointLightComponent* Light : JetLights) Light->SetSpecularScale(bInside ? 0.f : 1.f);
	// From the seat the canopy is all but invisible: seen through both its faces it tinted the whole sky.
	if (const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind); Machine && Kind == EPlanetCraftKind::Hybrid)
	{
		UMaterialInterface* Clear = bInside ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_CockpitGlass.M_CockpitGlass")) : nullptr;
		for (int32 i = 0; i < Parts.Num() && i < Machine->Turning.Num(); ++i)
		{
			const UStaticMesh* Mesh = Parts[i] ? Parts[i]->GetStaticMesh() : nullptr;
			if (Machine->Turning[i].By != PlanetFleet::EMove::Door || !Mesh) continue;
			for (int32 Slot = 0; Slot < Mesh->GetStaticMaterials().Num(); ++Slot)
			{
				const UMaterialInterface* Own = Mesh->GetMaterial(Slot);
				if (Own && Own->GetFName() == TEXT("M_FleetGlass")) Parts[i]->SetMaterial(Slot, Clear);
			}
		}
	}
}

void APlanetCraft::TickDash(float Dt)
{
	if (!Dash || !bInside || !Planet || Dt <= 0.f) return;
	const FVector Here = GetActorLocation(), Up = Planet->UpAt(Here);
	const double Height = Planet->AltitudeAt(Here);
	// From the height itself: the ground wheels run on and the water are not in the velocity of every machine.
	const double Rise = (Height - DashHeight) / Dt;
	DashHeight = Height;
	if (FMath::Abs(Rise) < 40000.0) DashClimb = FMath::FInterpTo(DashClimb, Rise, Dt, 4.f);
	PlanetDash::FReading Now;
	const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind);
	const double Ahead = GetVelocity().Size();
	Now.Speed = Ahead * 0.036;
	Now.Revs = PlanetDash::Revs(Kind, Ahead, Machine && Machine->Sprint > 0.0 ? Machine->Sprint : 4000.0, Controls.Throttle);
	Now.Rotor = bDriven ? 100.0 - 3.0 * FMath::Abs(Controls.Lift) : 0.0;
	Now.Climb = FMath::Abs(DashClimb) < 5.0 ? 0.0 : DashClimb / 100.0;
	Now.Altitude = Height / 100.0;
	Now.Heading = PlanetReadout::Bearing(GetActorForwardVector(), Up, Planet->GetActorUpVector());
	Now.Pitch = GetActorRotation().Pitch;
	Now.Roll = GetActorRotation().Roll;
	Now.Turn = FMath::RadiansToDegrees(GetYawRate());
	// A boat reads the water under it, the submarine what is over it.
	const double Water = Planet->WaterLevelAt(Here);
	Now.Depth = FMath::Max(0.0, Kind == EPlanetCraftKind::Submarine ? Water - Height : Water - Planet->GroundAt(Here)) / 100.0;
	Now.Power = 100.0 * (Kind == EPlanetCraftKind::Helicopter ? FMath::Clamp(0.45 + 0.35 * Controls.Lift + 0.2 * FMath::Abs(Controls.Throttle), 0.0, 1.0) : Controls.Throttle);
	Now.bLights = bLights;
	Dash->Step(Now, Dt);
}

void APlanetCraft::SetLights(bool bOn)
{
	bLights = bOn && Lamp;
	if (Lamp) Lamp->SetVisibility(bLights);
}

FVector APlanetCraft::Held(int32 Hand, const FVector& Place) const
{
	const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind);
	const int32 Part = Machine ? Machine->Grip[Hand] : INDEX_NONE;
	if (Part == INDEX_NONE) return Place;
	const PlanetFleet::FTurning& P = Machine->Turning[Part];
	// Past a quarter of a turn the hands slide along the wheel.
	return P.Place + PlanetFleet::Turn(P, Controls, 0.0, 45.0).RotateVector(Place - P.Place);
}

double APlanetCraft::GetYawRate() const
{
	return Planet && Body->IsSimulatingPhysics() ? FVector::DotProduct(Body->GetPhysicsAngularVelocityInRadians(), Planet->UpAt(GetActorLocation())) : 0.0;
}

TArray<float> APlanetCraft::GetControls() const
{
	const PlanetHandling::FControls& C = Controls;
	return { float(C.Steer), float(C.Pitch), float(C.Roll), float(C.Yaw), float(C.Throttle), float(C.Lift), float(C.Flaps), float(C.Gear), float(C.Tilt), float(C.Stand), float(C.Door) };
}

TArray<float> APlanetCraft::GetPartTurns() const
{
	TArray<float> Out;
	for (const UStaticMeshComponent* Part : Parts) Out.Add(Part ? float(FMath::RadiansToDegrees(Part->GetRelativeRotation().Quaternion().GetAngle())) : 0.f);
	return Out;
}

TArray<float> APlanetCraft::GetMotion() const
{
	if (!Planet) return {};
	const FVector Up = Planet->UpAt(GetActorLocation()), Way = GetVelocity();
	const FVector Ahead = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	const double Rise = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FVector::DotProduct(GetActorForwardVector(), Up), -1.0, 1.0)));
	const double Lean = FMath::RadiansToDegrees(FMath::Atan2(-FVector::DotProduct(GetActorRightVector(), Up), FVector::DotProduct(GetActorUpVector(), Up)));
	return { float(FVector::DotProduct(Way, Ahead)), float(FVector::DotProduct(Way, FVector::CrossProduct(Up, Ahead))), float(FVector::DotProduct(Way, Up)),
		float(FMath::RadiansToDegrees(FVector::DotProduct(Body->GetPhysicsAngularVelocityInRadians(), Up))), float(Rise), float(Lean) };
}

void APlanetCraft::TurnParts(float Dt)
{
	using PlanetFleet::EMove;
	const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind);
	if (!Machine) return;
	DoorTime = FMath::Max(0.0, DoorTime - Dt);
	Controls.Door = FMath::FInterpTo(Controls.Door, DoorTime > 0.0 ? 1.0 : 0.0, Dt, DoorTime > 0.0 ? 9.f : 4.f);
	Controls.Stand = FMath::FInterpConstantTo(Controls.Stand, bDriven ? 0.0 : 1.0, Dt, 2.5f);
	// Parked, nobody holds the controls; the legs of the hybrid come out again.
	if (!bDriven)
	{
		for (double* C : { &Controls.Steer, &Controls.Pitch, &Controls.Roll, &Controls.Yaw, &Controls.Throttle, &Controls.Lift, &Controls.Flaps, &Controls.Tilt }) *C = FMath::FInterpTo(*C, 0.0, Dt, 3.f);
		Controls.Gear = FMath::FInterpConstantTo(Controls.Gear, 1.0, Dt, 0.8f);
	}
	// A big propeller takes its time to start and to stop; that of a ship turns with its throttle.
	const bool bShip = Kind == EPlanetCraftKind::Submarine || Kind == EPlanetCraftKind::Boat;
	const double Asked = !bDriven ? 0.0 : bShip ? (FMath::IsNearlyZero(Controls.Throttle, 0.05) ? FMath::Clamp(Speed / 2500.0, -0.3, 0.3) : Controls.Throttle)
		: Kind == EPlanetCraftKind::Plane ? 0.45 + 0.55 * FMath::Max(0.0, Controls.Throttle) : Kind == EPlanetCraftKind::Hybrid ? 0.5 + 0.5 * FMath::Max(FMath::Abs(Controls.Throttle), FMath::Abs(Controls.Lift)) : 1.0;
	Engine = FMath::FInterpTo(Engine, Asked, Dt, 1.2f);

	// The wheels follow the ground under each of them, as far as their suspension goes.
	const bool bRolling = bDriven && Planet && !bFlying;
	const FTransform Here = GetActorTransform();
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const PlanetFleet::FTurning& Part = Machine->Turning[i];
		double Turned = 0.0;
		if (Part.By == EMove::Road) Turned = bDriven && (Kind != EPlanetCraftKind::Plane || !bFlying) ? Speed / FMath::Max(Part.Radius, 1.0) : 0.0;
		else if (Part.By == EMove::Crank) Turned = bPedals ? Speed / FMath::Max(Part.Radius, 1.0) : 0.0;
		else if (Part.By == EMove::Engine) Turned = Part.Turns * Engine * 2.0 * UE_DOUBLE_PI;
		PartAngles[i] = FMath::Fmod(PartAngles[i] + Turned * Dt, 2.0 * UE_DOUBLE_PI);
		FVector Place = PlanetFleet::From(*Machine, i);
		if (Part.Travel > 0.0)
		{
			double Want = -Part.Travel * 0.5;   // in the air they hang
			if (bRolling)
			{
				const FVector Hub = Here.TransformPosition(Part.Place);
				Want = Planet->GroundAt(Hub) + Part.Radius * FMath::Cos(Bank) - Planet->AltitudeAt(Hub);
			}
			else if (!bDriven) Want = 0.0;
			PartLifts[i] = FMath::FInterpTo(PartLifts[i], FMath::Clamp(Want, -Part.Travel, Part.Travel), Dt, 14.f);
			Place.Z += PartLifts[i];
		}
		Parts[i]->SetRelativeLocationAndRotation(Place, PlanetFleet::Turn(Part, Controls, PartAngles[i]));
	}
	TickJets(Dt);
	if (bLights && Lamp && Planet)
	{
		// By day a headlight adds nothing one can see: the light of this world is a thousand times weaker than the real one, its lamps are not.
		const double Sun = Planet->Systems ? FVector::DotProduct(Planet->Systems->GetSunDirection(), Planet->UpAt(GetActorLocation())) : 0.0;
		Lamp->SetIntensity(float((Kind == EPlanetCraftKind::Bicycle ? 1500.0 : 12000.0) * FMath::Lerp(1.0, 0.02, FMath::SmoothStep(-0.12, 0.15, Sun))));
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
	const double Rest = bShip && Ground < Level - Draft - (Kind == EPlanetCraftKind::Submarine ? Keel : 0.0) ? Level - Draft : FMath::Max(Kind == EPlanetCraftKind::Hybrid ? Level - PlanetHandling::FloatDraft : Level, Ground) + Keel + (Keel > 0.0 ? 5.0 : 0.0);

	const FVector Up = Planet->UpAt(GetActorLocation());
	if ((Kind == EPlanetCraftKind::Submarine || Kind == EPlanetCraftKind::Hybrid) && Ground < Level && Planet->AltitudeAt(GetActorLocation()) < Level - (Kind == EPlanetCraftKind::Hybrid ? PlanetHandling::HullHeight - Keel : PlanetFleet::Afloat))
	{
		// Left under water, it stays where it is.
		bMoored = false;
		bFlying = false;
		Speed = Bank = Climb = Yawing = 0.0;
		SetActorLocation(GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
		return;
	}
	const FVector Location = Planet->GetActorLocation() + Up * (Planet->Radius + Rest);
	FVector Forward = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Forward.IsNearlyZero()) Forward = FVector::ForwardVector;
	FQuat Stance = FRotationMatrix::MakeFromZX(Up, Forward).ToQuat();
	const PlanetFleet::FMachine* Machine = PlanetFleet::Find(Kind);
	if (Machine && Machine->Wheelbase > 0.0)
	{
		// Along the slope it stands on; two wheels lean on their stand, to the left.
		const FVector Half = Forward * (Machine->Wheelbase * 0.5), Out = FVector::CrossProduct(Up, Forward) * 74.0;
		const double Along = (Planet->GroundAt(Location + Half) - Planet->GroundAt(Location - Half)) / Machine->Wheelbase;
		const double Across = Machine->bLeans ? 0.0 : (Planet->GroundAt(Location + Out) - Planet->GroundAt(Location - Out)) / 148.0;
		Stance = Stance * FRotator(FMath::RadiansToDegrees(FMath::Atan(Along)), 0.0, Machine->bLeans ? -9.0 : -FMath::RadiansToDegrees(FMath::Atan(Across))).Quaternion();
	}
	SetActorLocationAndRotation(Location, Stance, false, nullptr, ETeleportType::TeleportPhysics);
	bFlying = false;
	Speed = Bank = Climb = Yawing = Steering = Tank = Slide = Nose = FootDown = 0.0;
	UpsetYaw = UpsetRoll = 0.0;
	Motion = PlanetHandling::FMotion();
	Rates = FVector::ZeroVector;
	bAloft = false;
	bMoored = true;
	MooredAt = Planet->GetActorTransform().InverseTransformPositionNoScale(Location);
	MooredUp = 0.0;
	Ride = PlanetWaves::FRide();
}

void APlanetCraft::TickMoored(float Dt)
{
	if (!bMoored || bWrecked || !Planet || bCosmic || Body->IsSimulatingPhysics()) return;
	const FVector At = GetActorLocation();
	if (FVector::DistSquared(MooredAt, Planet->GetActorTransform().InverseTransformPositionNoScale(At)) > FMath::Square(100.0)) { bMoored = false; return; }
	const APlayerCameraManager* Eye = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->PlayerCameraManager : nullptr;
	if (!Eye || FVector::DistSquared(Eye->GetCameraLocation(), At) > FMath::Square(60000.0)) return;
	const double Ground = Planet->GroundAt(At), Level = Planet->WaterLevelAt(At), Surge = Planet->SurgeAt(At);
	const bool bHull = Kind == EPlanetCraftKind::Boat || Kind == EPlanetCraftKind::Submarine || Kind == EPlanetCraftKind::Hybrid;
	// How deep it sits: as in Park, and half a metre of water under the floor for what was never meant to float.
	const double Draft = Kind == EPlanetCraftKind::Boat ? 30.0 : Kind == EPlanetCraftKind::Submarine ? PlanetFleet::Afloat
		: Kind == EPlanetCraftKind::Hybrid ? PlanetHandling::FloatDraft - Keel : 60.0 - Keel;
	const double Stands = Ground + Keel + (Keel > 0.0 ? 5.0 : 0.0);
	const double Altitude = Planet->AltitudeAt(At);
	const bool bWater = Level > Ground + 30.0 && (bHull || FMath::Abs(Surge) > 50.0);
	const double Sea = bWater ? Planet->SeaHeightAt(At) : Ground;
	const bool bFloats = bWater && Sea - Draft > Stands;
	// On dry ground nothing to do, unless the water has just left it in the air.
	if (!bFloats && Altitude < Stands + 2.0) { MooredUp = 0.0; Ride = PlanetWaves::FRide(); return; }
	const double Rest = bFloats ? Sea - Draft : Stands;
	MooredUp = bFloats ? FMath::FInterpTo(MooredUp, (Rest - Altitude) * 3.0 + Ride.Step(Sea, Dt), Dt, 6.0) : FMath::Max(MooredUp - 980.0 * Dt, -600.0);
	const FVector Up = Planet->UpAt(At);
	FVector To = At + Up * FMath::Max(MooredUp * Dt, Stands - Altitude);
	FVector Ahead = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Ahead.IsNearlyZero()) return;
	FQuat Stance = GetActorQuat();
	if (bFloats)
	{
		// At anchor in the currents of every day; no anchor holds in a tsunami.
		if (FMath::Abs(Surge) > 50.0) To += FVector::VectorPlaneProject(Planet->CurrentAt(At), Up).GetClampedToMaxSize(900.0) * (0.8 * Dt);
		const FVector Side = FVector::CrossProduct(Up, Ahead);
		const double Fore = (Planet->SeaHeightAt(At + Ahead * 220.0) - Planet->SeaHeightAt(At - Ahead * 220.0)) / 440.0;
		const double Beam = (Planet->SeaHeightAt(At + Side * 110.0) - Planet->SeaHeightAt(At - Side * 110.0)) / 220.0;
		const FQuat Lean = FRotationMatrix::MakeFromXZ(Ahead + Up * FMath::Clamp(Fore, -0.35, 0.35), Up - Side * FMath::Clamp(Beam, -0.35, 0.35)).ToQuat();
		Stance = FMath::QInterpTo(Stance, Lean, Dt, 3.f);
	}
	SetActorLocationAndRotation(To, Stance, false, nullptr, ETeleportType::TeleportPhysics);
	MooredAt = Planet->GetActorTransform().InverseTransformPositionNoScale(To);
}

void APlanetCraft::SetDriven(bool bNewDriven)
{
	if (!bNewDriven) LeaveCosmic();
	// Parked again, or left hanging in space: only Park moors it.
	bMoored = false;
	if (bNewDriven && bWrecked)
	{
		// Put right by whoever climbs back in.
		bWrecked = bAtRest = false;
		Body->SetSimulatePhysics(false);
		Park();
	}
	Course = INDEX_NONE;
	Ordered = Blow = 0.0;
	bDriven = bNewDriven;
	if (!bDriven) SetInside(false);
	if (!bDriven) SetLights(false);
	OpenDoor();
	if (bDriven)
	{
		Body->SetSimulatePhysics(true);
		Body->SetEnableGravity(false);
		Boom->SetWorldRotation(FRotator(-12.0, GetActorRotation().Yaw, 0.0));
	}
	else if (!bWrecked)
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

void APlanetCraft::Hinder(double Kept, double Yaw, double Roll)
{
	Speed *= Kept;
	Motion.Ahead *= Kept;
	Motion.Aside *= Kept;
	Motion.Up *= Kept;
	Slide *= Kept;
	Ordered *= Kept;
	if (Body->IsSimulatingPhysics()) Body->SetPhysicsLinearVelocity(Body->GetPhysicsLinearVelocity() * Kept);
	UpsetYaw = FMath::Clamp(UpsetYaw + Yaw, -2.5, 2.5);
	UpsetRoll = FMath::Clamp(UpsetRoll + Roll, -2.5, 2.5);
}

void APlanetCraft::Launch(FVector Place, FRotator Stance, float Along, bool bInAir)
{
	SetActorLocationAndRotation(Place, Stance, false, nullptr, ETeleportType::TeleportPhysics);
	Speed = Motion.Ahead = Along;
	Ordered = Blow = 0.0;
	bFlying = bInAir;
	Engine = 1.0;
	if (Body->IsSimulatingPhysics()) Body->SetPhysicsLinearVelocity(Stance.Vector() * Along);
}

void APlanetCraft::Wreck()
{
	bWrecked = true;
	bAtRest = false;
	WreckAge = 0.0;
	Speed = Yawing = Slide = 0.0;
	Motion = PlanetHandling::FMotion();
	Body->SetSimulatePhysics(true);
	Body->SetEnableGravity(true);
	Body->SetLinearDamping(0.1f);
	Body->SetAngularDamping(0.6f);
}

void APlanetCraft::TickWreck(float Dt)
{
	WreckAge += Dt;
	if (bAtRest || !Planet) return;
	const FVector Up = Planet->UpAt(GetActorLocation());
	const double Altitude = Planet->AltitudeAt(GetActorLocation()), Ground = Planet->GroundAt(GetActorLocation());
	FVector Velocity = Body->GetPhysicsLinearVelocity();
	const double Down = -FVector::DotProduct(Velocity, Up);
	// It sinks slowly.
	if (Altitude < Planet->WaterLevelAt(GetActorLocation())) Velocity = Velocity * FMath::Exp(-2.0 * Dt) + Up * FMath::Max(0.0, Down - 150.0) * 0.2;
	// Its collision mesh and that of the ground may not be there: never through it.
	if (Altitude < Ground - 20.0)
	{
		SetActorLocation(GetActorLocation() + Up * (Ground - Altitude), false, nullptr, ETeleportType::TeleportPhysics);
		Velocity = FVector::VectorPlaneProject(Velocity, Up) * 0.6;
	}
	Body->SetPhysicsLinearVelocity(Velocity);
	const bool bStill = Velocity.Size() < 30.0 && Body->GetPhysicsAngularVelocityInRadians().Size() < 0.2;
	if (WreckAge < 1.5 || (!bStill && WreckAge < 20.0)) return;
	bAtRest = true;
	Body->SetEnableGravity(false);
	Body->SetSimulatePhysics(false);
	SetActorLocation(GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
}

FVector APlanetCraft::Framed(const FVector& Lag, const FQuat& View, double Arm)
{
	// Straight through at first, then less and less: no edge to be felt.
	const auto Soft = [](double Value, double Limit) { return Limit * FMath::Tanh(Value / Limit); };
	const FVector In = View.UnrotateVector(Lag);
	return View.RotateVector(FVector(Soft(In.X, (In.X > 0.0 ? 0.25 : 1.0) * Arm), Soft(In.Y, 0.18 * Arm), Soft(In.Z, 0.15 * Arm)));
}

FVector APlanetCraft::Trail(const FVector& Offset, const FVector& Velocity, double Dt)
{
	constexpr double Rate = 12.0;
	return FMath::Lerp(Offset, Velocity / -Rate, 1.0 - FMath::Exp(-Rate * Dt));
}

void APlanetCraft::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	ON_SCOPE_EXIT { TurnParts(Dt); TickDash(Dt); };
	if (bWrecked)
	{
		TickWreck(Dt);
		return;
	}
	const double Fade = FMath::Exp(-2.5 * Dt);
	UpsetYaw *= Fade;
	UpsetRoll *= Fade;
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!bDriven) TickMoored(Dt);
	if (!bDriven || !PC || !Planet || !Body->IsSimulatingPhysics()) return;
	Blow += PlanetWood::Jolt(Ordered / 100.0, Body->GetPhysicsLinearVelocity().Size() / 100.0, Dt);
	ON_SCOPE_EXIT { Ordered = bCosmic ? 0.0 : Body->GetPhysicsLinearVelocity().Size(); };

	if (!bInside)
	{
		Lag = Trail(Lag, Body->GetPhysicsLinearVelocity(), Dt);
		Boom->TargetOffset = Framed(Lag, Boom->GetComponentQuat(), Arm);
	}

	FPlanetIntent In = UPlanetInput::Read(PC, GetWay());
	In.bModePressed |= bModeAsked;
	bModeAsked = false;
	if (In.bModePressed && Kind != EPlanetCraftKind::Hybrid) SetLights(!bLights);
	// What the hands do; each way of moving says below what the rest does.
	auto Ease = [Dt](double& Value, double To, float Rate) { Value = FMath::FInterpTo(Value, To, Dt, Rate); };
	// On course the ship works its own controls: up at full power out of the air, then as TickCosmic says.
	const bool bByItself = Course != INDEX_NONE && !bCosmic;
	if (!bCosmic) Ease(Controls.Throttle, In.Lever.Get(In.Move.X), 6.f);
	Ease(Controls.Lift, bByItself ? 1.0 : In.Lift, 5.f);
	if (Kind != EPlanetCraftKind::Plane && Kind != EPlanetCraftKind::Hybrid)
	{
		Ease(Controls.Roll, In.Move.Y, 6.f);
		Ease(Controls.Yaw, In.Move.Y, 5.f);
		Ease(Controls.Pitch, Kind == EPlanetCraftKind::Submarine ? In.Lift : -In.Move.X, 5.f);
	}
	bBoosting = In.bBoost || bByItself;
	if (bCosmic)
	{
		Controls.Tilt = FMath::FInterpConstantTo(Controls.Tilt, 0.0, Dt, 0.8f);
		Controls.Gear = FMath::FInterpConstantTo(Controls.Gear, 0.0, Dt, 0.8f);
		TickCosmic(In, PC, Dt);
		return;
	}
	if (Course != INDEX_NONE)
	{
		// Touching the controls takes them back. Otherwise: straight up, out of the air.
		if (!In.Move.IsNearlyZero() || In.Lift != 0.0 || Kind != EPlanetCraftKind::Hybrid) Course = INDEX_NONE;
		else
		{
			bFlying = false;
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
	const bool bOverWater = Ground < WaterTop - 30.0;
	// The ship goes through the surface (R142): what it must keep off is the bottom.
	const bool bShip = Kind == EPlanetCraftKind::Hybrid;
	const double Clearance = Altitude - Keel - (bShip ? Ground : Surface);
	const double Under = bShip && bOverWater ? Planet->SeaHeightAt(GetActorLocation()) - (Altitude - Keel) : 0.0;
	if (bShip) Wet = FMath::FInterpConstantTo(Wet, PlanetHandling::Soak(Under), Dt, 4.f);
	// What floats goes up and down with the water: its own moves are counted from the surface.
	const double Rise = bOverWater ? Ride.Step(Planet->SeaHeightAt(GetActorLocation()), Dt) : (Ride = PlanetWaves::FRide()).Rise;

	// Standing on its tail, a ship heads where its belly looks.
	const double Upright = FVector::DotProduct(GetActorForwardVector(), Up);
	FVector Heading = FVector::VectorPlaneProject(FMath::Abs(Upright) > 0.98 ? GetActorUpVector() * -FMath::Sign(Upright) : GetActorForwardVector(), Up).GetSafeNormal();
	if (Heading.IsNearlyZero()) Heading = FVector::ForwardVector;
	const FVector Velocity = Body->GetPhysicsLinearVelocity();
	double Vertical = FVector::DotProduct(Velocity, Up);

	double TargetSpeed = 0.0, Accel = 600.0, Pitch = 0.0, Roll = 0.0;
	FVector Stream = FVector::ZeroVector;
	bool bOwnWay = false;   // its own model says how fast it goes and turns

	if (Kind == EPlanetCraftKind::Hybrid && In.bModePressed)
	{
		// Whatever its way and its stance, the other mode takes over from there.
		bFlying = !bFlying;
		PlanetSticks::RestLever();   // half way it held the height, now it would push
		Rates = FVector::ZeroVector;
		const FVector Side = FVector::CrossProduct(Up, Heading);
		Speed = FVector::DotProduct(Velocity, Heading);
		Motion = PlanetHandling::FMotion();
		Motion.Aside = FVector::DotProduct(Velocity, Side);
		const FRotator Stance = (FRotationMatrix::MakeFromZX(Up, Heading).ToQuat().Inverse() * GetActorQuat()).Rotator();
		Motion.Pitch = FMath::DegreesToRadians(Stance.Pitch);
		Motion.Roll = FMath::DegreesToRadians(Stance.Roll);
	}
	if (Kind == EPlanetCraftKind::Hybrid)
	{
		bAloft = Altitude - Keel - Surface > 30.0;
		// Out of the air and of the pull of the ground: from here it travels between worlds.
		if (Planet->Systems && Altitude - Planet->SpaceBase() > PlanetMoves::ZeroGAltitude)
		{
			bCosmic = bFlying = true;
			Planet->bAdrift = true;
			Drift = Velocity;
			Speed = FVector::DotProduct(Velocity, GetActorForwardVector());
			Motion.Aside = FVector::DotProduct(Velocity, GetActorRightVector());
			Motion.Up = FVector::DotProduct(Velocity, GetActorUpVector());
			return;
		}
		if (bFlying)
		{
			TickSix(In, PC, Dt);
			return;
		}
	}

	switch (Kind)
	{
	case EPlanetCraftKind::Boat:
	{
		const bool bAfloat = bOverWater && Altitude - WaterTop < 150.0;
		bOwnWay = true;
		Motion.Ahead = Speed;
		if (bAfloat)
		{
			Motion = PlanetHandling::Sail(Motion, Throttle, Steer, bBoost, Dt);
			const double Swell = Planet->SeaHeightAt(GetActorLocation());
			Stream = Planet->CurrentAt(GetActorLocation());
			// Planing it rides higher, and the bow follows the slope of the waves.
			const double Float = -30.0 + 12.0 * PlanetHandling::Planing(Motion.Ahead);
			Vertical = FMath::FInterpTo(Vertical, (Float + Swell - (Altitude - Keel)) * 3.0 + Rise, Dt, 6.f);
			const double Fore = Planet->SeaHeightAt(GetActorLocation() + Heading * 220.0) - Planet->SeaHeightAt(GetActorLocation() - Heading * 220.0);
			Pitch = FMath::RadiansToDegrees(Motion.Pitch + FMath::Clamp(Fore / 440.0, -0.2, 0.2));
			Roll = FMath::RadiansToDegrees(Motion.Roll);
		}
		else
		{
			Motion.Ahead = FMath::FInterpConstantTo(Motion.Ahead, 0.0, Dt, 1400.f);
			Motion.Aside = Motion.Yaw = 0.0;
			Vertical = Clearance > 2.0 ? Vertical - 980.0 * Dt : FMath::Max(0.0, -Clearance * 4.0);
		}
		Ease(Controls.Steer, Steer, 5.f);
		break;
	}
	case EPlanetCraftKind::Hybrid:
	{
		// VTOL. Above the start of space it climbs faster with height: orbit and back in a minute or two (D7).
		const double Scale = PlanetMoves::ClimbScale(Altitude - Planet->SpaceBase() - PlanetMoves::SpaceAltitude);
		bOwnWay = true;
		Motion.Ahead = Speed;
		Motion.Up = Vertical;
		const FVector Turning = Course == INDEX_NONE ? ShipTurn(In, PC, Dt) : FVector::ZeroVector;
		Motion = PlanetHandling::Vtol(Motion, Throttle, Steer, Turning.X, Lift, bBoost, Clearance, FMath::Max(1600.0 * Scale, Under > 0.0 ? 0.0 : PlanetMoves::LiftSpeed(Clearance)), Dt);
		{
			const FVector Way = PlanetHandling::Soaked(FVector(Motion.Ahead, Motion.Aside, Motion.Up), Wet, Dt);
			Motion.Ahead = Way.X;
			Motion.Aside = Way.Y;
			const double Lifted = Under < PlanetHandling::HullHeight * 1.2 ? Rise : 0.0;
			Motion.Up = Under > 0.0 ? PlanetHandling::Float(Way.Z - Lifted, Lift, Under, Dt) + Lifted : Way.Z;
		}
		Vertical = Motion.Up;
		Pitch = FMath::RadiansToDegrees(Motion.Pitch);
		Roll = FMath::RadiansToDegrees(Motion.Roll);
		Ease(Controls.Yaw, Turning.X, 5.f);
		Ease(Controls.Roll, Steer, 5.f);
		Ease(Controls.Pitch, -Throttle, 5.f);
		Controls.Tilt = FMath::FInterpConstantTo(Controls.Tilt, PlanetHandling::WantedTilt(false, Speed), Dt, 0.9f);
		Controls.Gear = FMath::FInterpConstantTo(Controls.Gear, PlanetHandling::WantsGear(false, Speed, Clearance) ? 1.0 : 0.0, Dt, 0.8f);
		break;
	}
	case EPlanetCraftKind::Helicopter:
	{
		// The rotor must turn before it lifts; no air, no lift.
		const double Air = FMath::Min(1.0, Planet->GetShape().AirShare * 2.0) * FMath::SmoothStep(0.5, 0.9, Engine);
		bFlying = Clearance > 25.0;
		bOwnWay = true;
		Motion.Ahead = Speed;
		Motion.Up = Vertical;
		Motion = PlanetHandling::Hover(Motion, Throttle, Steer, Lift, bBoost, Air, Clearance, 980.0 * Planet->GetGravityShare(), Dt);
		Vertical = Motion.Up;
		Pitch = FMath::RadiansToDegrees(Motion.Pitch);
		Roll = FMath::RadiansToDegrees(Motion.Roll);
		break;
	}
	case EPlanetCraftKind::Submarine:
	{
		const double Depth = Planet->SeaHeightAt(GetActorLocation()) - Altitude;
		if (bOverWater && Ground < WaterTop - Keel)
		{
			bOwnWay = true;
			Motion.Ahead = Speed;
			// Down below the swell is no longer felt.
			const double Lifted = Rise * FMath::Clamp(1.0 - (Depth - 200.0) / 600.0, 0.0, 1.0);
			Motion.Up = Vertical - Lifted;
			Motion = PlanetHandling::Dive(Motion, Tank, Throttle, Steer, Lift, bBoost, Depth, Altitude - Keel - Ground, Dt);
			Vertical = Motion.Up = Motion.Up + Lifted;
			Stream = Planet->CurrentAt(GetActorLocation());
			Pitch = FMath::RadiansToDegrees(Motion.Pitch);
			Roll = FMath::RadiansToDegrees(Motion.Roll);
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

	Speed = bOwnWay ? Motion.Ahead : FMath::FInterpConstantTo(Speed, TargetSpeed, Dt, Accel);
	if (!bOwnWay) Motion = PlanetHandling::FMotion();

	// Never sink into terrain whose collision is not there yet.
	if (Clearance < -40.0 && !((Kind == EPlanetCraftKind::Boat || Kind == EPlanetCraftKind::Submarine) && bOverWater))
	{
		SetActorLocation(GetActorLocation() - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		Vertical = FMath::Max(0.0, Vertical);
	}
	// The ceiling is under the start of space for the boat; only the hybrid goes to orbit (D7).
	if (Kind != EPlanetCraftKind::Hybrid && Altitude > Planet->SpaceBase() + PlanetMoves::SpaceAltitude - 5000.0) Vertical = FMath::Min(Vertical, 0.0);

	const FVector Aside = FVector::CrossProduct(Up, Heading);
	// What stopped it (a tree, a rock) stops its own idea of where it goes too.
	if (bOwnWay && FMath::Abs(FVector::DotProduct(Velocity - Stream, Heading)) < FMath::Abs(Speed) * 0.5 - 200.0) Speed = Motion.Ahead = FVector::DotProduct(Velocity - Stream, Heading);
	Body->SetPhysicsLinearVelocity(Heading * Speed + Aside * Motion.Aside + Stream + Up * Vertical);

	// Attitude: heading turned by the rudder, then pitched and banked.
	const FVector NewHeading = Heading.RotateAngleAxis(FMath::RadiansToDegrees(Motion.Yaw) * Dt, Up);
	// The turn is a rate of its own, whatever the length of the frame; only the stance is brought back like a spring.
	const FQuat Level = FRotationMatrix::MakeFromZX(Up, Heading).ToQuat();
	const FQuat Target = Level * FRotator(Pitch, 0.0, Roll).Quaternion();
	FQuat Delta = Target * GetActorQuat().Inverse();
	Delta.EnforceShortestArcWith(FQuat::Identity);
	FVector Axis;
	double Angle;
	Delta.ToAxisAndAngle(Axis, Angle);
	// Coming out of a loop into VTOL it rights itself, it does not snap.
	Body->SetPhysicsAngularVelocityInRadians(Axis * FMath::Min(Angle * 6.0, 2.2) + Up * Motion.Yaw + Upset(Up));

	TickCamera(PC, NewHeading, Dt, false, Kind == EPlanetCraftKind::Hybrid);
}

EPlanetWay APlanetCraft::GetWay() const
{
	switch (Kind)
	{
	case EPlanetCraftKind::Boat: return EPlanetWay::Boat;
	case EPlanetCraftKind::Plane: return EPlanetWay::Plane;
	case EPlanetCraftKind::Hybrid: return IsSixAxis() ? EPlanetWay::Ship : EPlanetWay::Vtol;
	case EPlanetCraftKind::Helicopter:
	case EPlanetCraftKind::Submarine: return EPlanetWay::Hover;
	default: return EPlanetWay::Road;
	}
}

FVector APlanetCraft::ShipTurn(const FPlanetIntent& In, APlayerController* PC, float Dt)
{
	float MouseX = 0.f, MouseY = 0.f;
	// The right button gives the mouse back to the eyes.
	if (!PC->IsInputKeyDown(EKeys::RightMouseButton)) PC->GetInputMouseDelta(MouseX, MouseY);
	MouseStick = PlanetHandling::MouseStick(MouseStick, FVector2D(MouseX, MouseY) * PlanetKeys::LookScale(false), Dt);
	return FVector(FMath::Clamp(In.Turn.X + MouseStick.X, -1.0, 1.0), FMath::Clamp(In.Turn.Y + MouseStick.Y, -1.0, 1.0), In.Turn.Z);
}

void APlanetCraft::TickSix(const FPlanetIntent& In, APlayerController* PC, float Dt)
{
	const FVector Up = Planet->UpAt(GetActorLocation());
	const double Altitude = Planet->AltitudeAt(GetActorLocation());
	const double Ground = Planet->GroundAt(GetActorLocation()), Clearance = Altitude - Keel - Ground;
	const double Under = Ground < Planet->WaterLevelAt(GetActorLocation()) - 30.0 ? Planet->SeaHeightAt(GetActorLocation()) - (Altitude - Keel) : 0.0;
	const FQuat Stance = GetActorQuat();
	const double Scale = PlanetMoves::ClimbScale(Altitude - Planet->SpaceBase() - PlanetMoves::SpaceAltitude);

	// Its own way, as physics left it: what stopped it has stopped it.
	const FVector Way = PlanetHandling::Soaked(PlanetHandling::Thrust(Stance.UnrotateVector(Body->GetPhysicsLinearVelocity()), FVector(In.Move.X, In.Move.Y, In.Lift), In.bBoost,
		// Faster with room under it, as between worlds.
		Under > 0.0 ? 1.0 : FMath::Max(Scale, FMath::Min(PlanetMoves::LiftSpeed(Clearance) / 1600.0, 6.0)), Dt), Wet, Dt);
	Speed = Way.X;
	Motion.Ahead = Way.X;
	Motion.Aside = Way.Y;
	Motion.Up = Way.Z;
	FVector Velocity = Stance.RotateVector(Way);
	// The ground is not to be flown into, even where its collision is not there yet.
	const double Down = FVector::DotProduct(Velocity, Up), Least = Clearance < 100.0 ? FMath::Min((40.0 - Clearance) * 3.0, 600.0) : -TNumericLimits<double>::Max();
	if (Down < Least) Velocity += Up * (Least - Down);
	// Afloat with the controls let go it comes level with the water; any push is the pilot's.
	const double Asks = FMath::Max3(FMath::Abs(In.Move.X), FMath::Abs(In.Move.Y), FMath::Abs(In.Lift));
	const double Rise = FVector::DotProduct(Velocity, Up);
	Velocity += Up * (PlanetHandling::Float(Rise, Asks, Under, Dt) - Rise);
	if (Clearance < -40.0) SetActorLocation(GetActorLocation() - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
	Body->SetPhysicsLinearVelocity(Velocity);

	const FVector Turning = ShipTurn(In, PC, Dt);
	Rates = PlanetHandling::Spin(Rates, Turning, Dt);
	Body->SetPhysicsAngularVelocityInRadians(GetActorUpVector() * Rates.X - GetActorRightVector() * Rates.Y - GetActorForwardVector() * Rates.Z + Upset(GetActorUpVector()));

	Controls.Yaw = FMath::FInterpTo(Controls.Yaw, Turning.X, Dt, 5.f);
	Controls.Pitch = FMath::FInterpTo(Controls.Pitch, Turning.Y, Dt, 5.f);
	Controls.Roll = FMath::FInterpTo(Controls.Roll, Turning.Z, Dt, 5.f);
	Controls.Tilt = FMath::FInterpConstantTo(Controls.Tilt, PlanetHandling::WantedTilt(true, Speed), Dt, 0.9f);
	Controls.Gear = FMath::FInterpConstantTo(Controls.Gear, PlanetHandling::WantsGear(true, Speed, Clearance) ? 1.0 : 0.0, Dt, 0.8f);
	TickCamera(PC, GetActorForwardVector(), Dt, true, true);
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
	Road.Slide = Slide;
	Road.Nose = Nose;
	const double Level = FMath::Sin(FMath::Atan(Slope));
	if (bFlying)
	{
		// In the air nothing pushes nor turns it.
		Vertical -= Gravity * Dt;
		Yawing *= FMath::Exp(-1.5 * Dt);
	}
	else
	{
		Road = PlanetFleet::Roll(Machine, Road, In.Move.X, In.Move.Y, In.bBoost, Level, Water, FMath::Max(Gravity, 50.0), Dt, In.bJump);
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
	Slide = Road.Slide;
	Nose = Road.Nose;
	bPedals = In.Move.X > 0.1 || Speed < -10.0;
	Body->SetPhysicsLinearVelocity(Heading * Speed + Side * Slide + Up * Vertical);

	// Stopped, two wheels rest on the left foot.
	FootDown = FMath::FInterpTo(FootDown, Machine.bLeans && FMath::Abs(Speed) < 90.0 && !bFlying ? 1.0 : 0.0, Dt, 5.f);
	Bank = FMath::FInterpTo(Bank, Road.Lean - FMath::DegreesToRadians(8.0) * FootDown, Dt, 8.f);
	Climb = FMath::FInterpTo(Climb, bFlying ? Climb * 0.98 : FMath::Atan(FMath::Clamp(Slope, -1.0, 1.0)), Dt, 12.f);   // steeper than 45 degrees is a wall
	const double Wheels = FMath::DegreesToRadians(Machine.Lock) / (1.0 + FMath::Square(Speed / 900.0));
	Steering = FMath::FInterpTo(Steering, In.Move.Y * Wheels, Dt, 8.f);
	Controls.Steer = Steering / FMath::DegreesToRadians(Machine.Lock);
	const FVector NewHeading = Heading.RotateAngleAxis(FMath::RadiansToDegrees(Yawing) * Dt, Up);
	const FQuat Target = FRotationMatrix::MakeFromZX(Up, Heading).ToQuat()
		* FRotator(FMath::RadiansToDegrees(Climb + Nose), 0.0, FMath::RadiansToDegrees(Bank - FMath::Atan(Tilt))).Quaternion();
	FQuat Delta = Target * GetActorQuat().Inverse();
	Delta.EnforceShortestArcWith(FQuat::Identity);
	FVector Axis;
	double Angle;
	Delta.ToAxisAndAngle(Axis, Angle);
	Body->SetPhysicsAngularVelocityInRadians(Axis * Angle * 12.0 + Up * Yawing + Upset(Up));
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
	PlanetSticks::RestLever();   // a lever left forward would take the controls back at once
}

void APlanetCraft::LeaveCosmic()
{
	if (!bCosmic || !Planet) return;
	bCosmic = false;
	Planet->bAdrift = false;
	// The vertical of the place becomes that of the world: the view turns with everything else (CarryArms), nobody notices.
	const FQuat Before = GetActorQuat();
	Planet->Recenter(GetActorLocation());
	const FQuat Turn = GetActorQuat() * Before.Inverse();
	Drift = Turn.RotateVector(Drift).GetClampedToMaxSize(PlanetNav::SlowSpeed);
	const FVector Up = Planet->UpAt(GetActorLocation());
	Speed = FVector::DotProduct(Drift, FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal());
	Motion = PlanetHandling::FMotion();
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
		// Brought here by itself, it stops upright on its downward engines; flown here, it is flown on.
		if (Course == Space.GetReference())
		{
			Course = INDEX_NONE;
			bFlying = false;
		}
		LeaveCosmic();
		return;
	}
	const FVector Turning = ShipTurn(In, PC, Dt);
	if (!In.Move.IsNearlyZero() || In.Lift != 0.0 || Turning.GetAbsMax() > 0.3) Course = INDEX_NONE;

	const double Room = FMath::Min(Above - 5000.0, Space.RoomAround(Location));
	const FVector Forward = GetActorForwardVector(), Right = GetActorRightVector(), Top = GetActorUpVector();
	double Throttle = In.Move.X;
	double Side = In.Move.Y * 0.4, Rise = In.Lift * 0.4;
	Rates = PlanetHandling::Spin(Rates, Course == INDEX_NONE ? Turning : FVector::ZeroVector, Dt);
	FVector Spin = Top * Rates.X - Right * Rates.Y - Forward * Rates.Z;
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
	Body->SetPhysicsAngularVelocityInRadians(Spin);

	const double Most = PlanetNav::TopSpeed(Room, In.bBoost || Course != INDEX_NONE);
	// Quick to slow down: it must hold what the room allows at every moment.
	for (const auto& [Now, Asked] : { TPair<double*, double>(&Speed, Throttle), TPair<double*, double>(&Motion.Aside, Side), TPair<double*, double>(&Motion.Up, Rise) })
	{
		*Now = FMath::Lerp(*Now, Asked * Most, 1.0 - FMath::Exp(-(FMath::Abs(Asked * Most) < FMath::Abs(*Now) ? 4.0 : 1.2) * Dt));
	}
	bBoosting = In.bBoost || (Course != INDEX_NONE && Throttle > 0.9);
	Controls.Throttle = FMath::FInterpTo(Controls.Throttle, Throttle, Dt, 6.f);
	Controls.Yaw = FMath::FInterpTo(Controls.Yaw, Turning.X, Dt, 5.f);
	Controls.Pitch = FMath::FInterpTo(Controls.Pitch, Turning.Y, Dt, 5.f);
	Controls.Roll = FMath::FInterpTo(Controls.Roll, Turning.Z, Dt, 5.f);
	Drift = FMath::Lerp(Drift, Forward * Speed + Right * Motion.Aside + Top * Motion.Up, 1.0 - FMath::Exp(-4.0 * Dt));
	Drift = Drift.GetClampedToMaxSize(PlanetNav::TopSpeed(Room, true));
	Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Planet->Slide(-Drift * Dt, this);
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, float(90.0 + 14.0 * FMath::Clamp(FMath::Loge(FMath::Max(1.0, Drift.Size() / 1.0e6)) / 8.0, 0.0, 1.0)), Dt, 3.f));
	TickCamera(PC, Forward, Dt, true, true);
}

void APlanetCraft::TickCamera(APlayerController* PC, const FVector& Heading, float Dt, bool bChase, bool bHeld)
{
	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	float PadX = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX), PadY = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	if (bInside)
	{
		// The eyes are in the cabin and turn with it; only the head moves in it.
		const bool bFree = !bHeld || PC->IsInputKeyDown(EKeys::RightMouseButton);
		if (!bFree) MouseX = PadX = PadY = 0.f;
		if (!bFree && bChase) MouseY = 0.f;   // on six axes the mouse flies the nose
		const bool bMoved = !FMath::IsNearlyZero(MouseX) || !FMath::IsNearlyZero(MouseY) || FMath::Abs(PadX) > 0.15f || FMath::Abs(PadY) > 0.15f;
		FreeLook = bMoved || (bHeld && bFree) ? 0.0 : FreeLook + Dt;
		Head.Yaw = FMath::Clamp(Head.Yaw + MouseX * 2.5 + PadX * 120.0 * Dt, -150.0, 150.0);
		Head.Pitch = FMath::Clamp(Head.Pitch + MouseY * 2.5 + PadY * 80.0 * Dt, -70.0, 60.0);
		// Back to the way ahead, once the eyes are let go.
		const double Back = bHeld ? 0.25 : 1.5;
		if (FreeLook > Back && FMath::Abs(Speed) > 200.0)
		{
			Head.Yaw = FMath::FInterpTo(Head.Yaw, 0.0, Dt, 4.f);
			const PlanetDash::FCabin* Cabin = PlanetDash::Find(Kind);
			if (bChase) Head.Pitch = FMath::FInterpTo(Head.Pitch, Cabin ? Cabin->Look : -16.0, Dt, 4.f);
		}
		// On two wheels the head stays nearly level while the machine leans.
		const PlanetDash::FCabin* Cabin = PlanetDash::Find(Kind);
		const double Level = Cabin ? GetActorRotation().Roll * (Cabin->Follow - 1.0) : 0.0;
		Boom->SetRelativeRotation(FRotator(0.0, 0.0, Level).Quaternion() * Head.Quaternion());
		PC->SetControlRotation(Boom->GetComponentRotation());
		return;
	}
	if (bHeld && PC->IsInputKeyDown(EKeys::RightMouseButton)) bChase = false, FreeLook = 0.0;
	else if (bHeld)
	{
		// Yaw is the ship's; on six axes the nose is too.
		MouseX = PadX = 0.f;
		if (bChase)
		{
			MouseY = PadY = 0.f;
			FreeLook = 10.0;
		}
		else
		{
			const FRotator Now = Boom->GetComponentRotation();
			const double Off = FMath::FindDeltaAngleDegrees(Now.Yaw, Heading.Rotation().Yaw);
			Boom->SetWorldRotation(FRotator(Now.Pitch, Now.Yaw + Off * (1.0 - FMath::Exp(-6.0 * Dt)), Now.Roll));
		}
	}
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
	if (!bLooking && !bHeld && FMath::Abs(Speed) > 200.0)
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
	const double Steer = In.Move.Y, Stick = In.Lift;
	const FVector Location = GetActorLocation();
	const FVector Up = Planet->UpAt(Location);
	const double Altitude = Planet->AltitudeAt(Location);
	const double Surface = FMath::Max(Planet->WaterLevelAt(Location), Planet->GroundAt(Location));
	const double Clearance = Altitude - Keel - Surface;

	// Speed: the throttle is a lever; the burst is a kick of speed, then the afterburner while the key is held.
	const double Normal = 6000.0 * Cruise, Afterburner = 9000.0 * Cruise;
	// Flaps out, the wings hold it slower.
	Controls.Flaps = FMath::FInterpConstantTo(Controls.Flaps, PlanetHandling::WantedFlaps(Speed, 1700.0), Dt, 0.5f);
	const double Stall = 1700.0 * (1.0 - 0.18 * Controls.Flaps);
	// A bush plane near the ground, the fast traveller of a big planet (R85) once it has the room to be one.
	const double Force = FMath::Lerp(0.5, Cruise, FMath::SmoothStep(2200.0, 7000.0, Speed));
	BurstCooldown = FMath::Max(0.0, BurstCooldown - Dt);
	const bool bBoostPressed = In.bBoost && !bBoostHeld;
	bBoostHeld = In.bBoost;
	if (bBoostPressed && BurstCooldown <= 0.0 && Speed > Stall * 0.5)
	{
		Speed += 2500.0 * FMath::Max(Force, 1.0);
		BurstCooldown = 2.5;
		Burst = 1.0;
	}
	Burst = FMath::Max(0.0, Burst - Dt / 1.2);
	// The engine pushes up to the top speed of the moment, never past it; above it (after a burst or a dive,
	// or with the afterburner off) the air brakes the plane back down.
	const double Cap = In.bBoost ? Afterburner : Normal;
	// A lever holds the speed it is set to; keys and triggers ask for more or less.
	const double Throttle = In.Lever.IsSet() && In.Move.X == 0.0 ? FMath::Clamp((In.Lever.GetValue() * Cap - Speed) / 300.0, -1.0, 1.0) : In.Move.X;
	const double Push = Throttle * (In.bBoost ? 2400.0 : 900.0) * Force * Dt;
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
		Controls.Roll = FMath::FInterpTo(Controls.Roll, Steer, Dt, 6.f);
		Controls.Yaw = FMath::FInterpTo(Controls.Yaw, Steer, Dt, 6.f);
		Controls.Pitch = FMath::FInterpTo(Controls.Pitch, Stick, Dt, 6.f);
		FVector Heading = FVector::VectorPlaneProject(Forward, Up).GetSafeNormal();
		if (Heading.IsNearlyZero()) Heading = FVector::ForwardVector;
		const double Vertical = Clearance > 2.0 ? FVector::DotProduct(Body->GetPhysicsLinearVelocity(), Up) - 980.0 * Dt : FMath::Max(0.0, -Clearance * 4.0);
		if (Clearance < -40.0)
		{
			SetActorLocation(Location - Up * (Clearance - 10.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		Body->SetPhysicsLinearVelocity(Heading * Speed + Up * Vertical);
		const double Turn = FMath::DegreesToRadians(FMath::Clamp(Steer + In.Rudder, -1.0, 1.0) * 35.0) * FMath::Clamp(Speed / 600.0, 0.0, 1.0) * FMath::Min(1.0, 900.0 / FMath::Max(Speed, 1.0));
		const FVector NewHeading = Heading.RotateAngleAxis(FMath::RadiansToDegrees(Turn) * Dt, Up);
		FQuat Delta = FRotationMatrix::MakeFromZX(Up, Heading).ToQuat() * GetActorQuat().Inverse();
		Delta.EnforceShortestArcWith(FQuat::Identity);
		FVector Axis;
		double Angle;
		Delta.ToAxisAndAngle(Axis, Angle);
		Body->SetPhysicsAngularVelocityInRadians(Axis * Angle * 6.0 + Up * Turn + Upset(Up));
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

	// The surfaces stand as hard as the plane is asked to turn about each axis.
	Controls.Roll = FMath::FInterpTo(Controls.Roll, FMath::Clamp(RollRate / 200.0, -1.0, 1.0), Dt, 12.f);
	Controls.Pitch = FMath::FInterpTo(Controls.Pitch, FMath::Clamp(PitchRate / 95.0, -1.0, 1.0), Dt, 10.f);
	Controls.Yaw = FMath::FInterpTo(Controls.Yaw, FMath::Clamp(Steer * 0.5 + YawRate / 90.0, -1.0, 1.0), Dt, 8.f);

	const FVector Spin = Right * -FMath::DegreesToRadians(PitchRate) + Forward * -FMath::DegreesToRadians(RollRate) + Up * FMath::DegreesToRadians(YawRate) + Upset(Up);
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
