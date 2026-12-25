#include "PlanetVehicleFx.h"
#include "PlanetMoves.h"
#include "PlanetCraft.h"
#include "PlanetWaves.h"
#include "ProceduralPlanet.h"
#include "PlanetExposure.h"

#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace PlanetVehicleFx
{
	namespace
	{
		float Ramp(double Value, double From, double To) { return float(FMath::Clamp((Value - From) / (To - From), 0.0, 1.0)); }
	}

	EGround GroundKind(const FLinearColor& Weights, float Water, float Snow, double DepthCm)
	{
		if (DepthCm > 0.0) return DepthCm > ShallowDepth ? EGround::Deep : EGround::Shallow;
		if (Snow > 0.25f || Weights.A > 0.5f) return EGround::Snow;
		if (Weights.R > 0.5f) return EGround::Hard;
		if (Water >= 0.6f) return EGround::Mud;
		return Weights.B > 0.5f ? EGround::Sand : EGround::Hard;
	}

	FEmission Emission(const FDrive& Drive)
	{
		FEmission E;
		if (!Drive.bDriven) return E;
		const bool bWater = Drive.Ground == EGround::Shallow || Drive.Ground == EGround::Deep;
		const float Cold = 1.f - Ramp(Drive.TemperatureC, -10.0, 15.0);
		// Puts one amount where the ground says: dust, mud, snow or water, never two.
		auto Lift = [&E, &Drive, bWater](float Dry, float Wet, float White, float Water, float& OnWater)
		{
			if (bWater) OnWater = Water;
			else if (Drive.Ground == EGround::Sand) E.Dust = Dry;
			else if (Drive.Ground == EGround::Mud) E.Mud = Wet;
			else if (Drive.Ground == EGround::Snow) E.Powder = White;
		};

		switch (Drive.Vehicle)
		{
		case EVehicle::Car:
		{
			E.Exhaust = 0.15f + 0.45f * Cold + 0.15f * Ramp(Drive.Speed, 0.0, 2000.0);
			if (!Drive.bTouching) break;
			const float Motion = Ramp(Drive.Speed, 50.0, 2000.0);
			const float Thrown = FMath::Min(1.f, Motion + (Drive.bSlipping ? 0.5f : 0.f));
			if (Drive.Ground == EGround::Hard) E.Dust = Drive.bSlipping ? 0.25f : 0.f;
			Lift(Thrown, Thrown, Thrown, Thrown, E.Splash);
			break;
		}
		case EVehicle::Boat:
			if (Drive.bTouching && bWater && Drive.Speed > 100.0)
			{
				E.Wake = 0.15f + 0.85f * Ramp(Drive.Speed, 100.0, 1500.0);
				E.Spray = Ramp(Drive.Speed, 800.0, 2200.0);
			}
			break;
		case EVehicle::Plane:
		{
			// The propeller blows as soon as the throttle is open, long before the machine moves fast.
			if (!Drive.bTouching) break;
			E.Exhaust = 0.2f + 0.3f * Cold;
			const float Blow = Drive.Speed > 30.0 ? 0.3f + 0.7f * Ramp(Drive.Speed, 30.0, 2000.0) : 0.f;
			Lift(Blow, Blow, Blow, Blow, E.Splash);
			break;
		}
		case EVehicle::Hybrid:
		{
			// Hovering it only heats the air; fast and pushing it draws a line.
			E.Trail = float(Drive.Thrust) * Ramp(Drive.Speed, 1200.0, 5000.0);
			// It never touches: what matters is how close its downwash is.
			if (Drive.ClearanceCm >= 600.0) break;
			const float Near = 1.f - 0.6f * Ramp(Drive.ClearanceCm, 100.0, 600.0);
			Lift(Near, 0.5f * Near, Near, Near, E.Mist);
			break;
		}
		}
		return E;
	}

	void QuietBodywork(AActor& Vehicle)
	{
		TInlineComponentArray<UStaticMeshComponent*> Panels(&Vehicle);
		for (UStaticMeshComponent* Panel : Panels)
		{
			if (Panel == Vehicle.GetRootComponent()) continue;
			// Neither the ground nor the vehicle itself; a pawn still walks into it.
			for (const ECollisionChannel Channel : { ECC_WorldStatic, ECC_WorldDynamic, ECC_Vehicle })
			{
				Panel->SetCollisionResponseToChannel(Channel, ECR_Ignore);
			}
		}
	}
}

namespace
{
	using namespace PlanetVehicleFx;

	static TAutoConsoleVariable<int32> CVarVehicleFx(TEXT("planet.VehicleFx"), 1, TEXT("Dust, water, snow and glow of the vehicles."));

	constexpr int32 MaxSpecks = 900;
	constexpr double VehicleFxGravity = 980.0;

	/** Specks per second at full strength, for one source. */
	enum EEmitter { Dust, Mud, Powder, Splash, Wake, Bow, Mist, Exhaust, Trail, Smoke };
}

UPlanetVehicleFx::UPlanetVehicleFx()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UPlanetVehicleFx::Watch(AActor* Vehicle, AProceduralPlanet* Planet)
{
	if (!Vehicle || !Planet || Vehicle->FindComponentByClass<UPlanetVehicleFx>()) return;
	UPlanetVehicleFx* Fx = NewObject<UPlanetVehicleFx>(Vehicle);
	Fx->Planet = Planet;
	Fx->RegisterComponent();
}

int32 UPlanetVehicleFx::GetAlive() const
{
	int32 Alive = 0;
	for (const FSpeck& Speck : Specks) Alive += Speck.Age < Speck.Life ? 1 : 0;
	return Alive;
}

FString UPlanetVehicleFx::Describe() const
{
	return FString::Printf(TEXT("dust=%.2f mud=%.2f powder=%.2f splash=%.2f wake=%.2f spray=%.2f mist=%.2f exhaust=%.2f trail=%.2f smoke=%.2f"),
		Last.Dust, Last.Mud, Last.Powder, Last.Splash, Last.Wake, Last.Spray, Last.Mist, Last.Exhaust, Last.Trail, Last.Smoke);
}

void UPlanetVehicleFx::Shed(const FVector& Place, const FVector& Velocity, double Spread, int32 Count)
{
	if (!Planet) return;
	const FTransform& World = Planet->GetActorTransform();
	for (int32 i = 0; i < Count; ++i)
	{
		FSpeck Speck;
		const bool bLeaf = Random.FRand() < 0.8f;
		Speck.Place = World.InverseTransformPositionNoScale(Place + Random.VRand() * (Spread * Random.FRand()));
		Speck.Speed = World.InverseTransformVectorNoScale(Velocity * (0.1 + 0.4 * Random.FRand()) + Random.VRand() * 220.0);
		Speck.Colour = bLeaf ? FLinearColor(0.05f, 0.09f, 0.02f) : FLinearColor(0.16f, 0.10f, 0.05f);
		Speck.Alpha = 0.95f;
		Speck.Life = 1.5f + 2.f * Random.FRand();
		Speck.Start = Speck.End = 5.f + 8.f * Random.FRand();
		Speck.Weight = bLeaf ? 0.12f : 0.8f;
		Speck.Drag = bLeaf ? 1.6f : 0.4f;
		*Add() = Speck;
	}
}

void UPlanetVehicleFx::Gather(TArray<FSource>& Sources)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn) return;
	const FPlanetShape& Shape = Planet->GetShape();
	const UPlanetExposure* Exposure = Pawn->FindComponentByClass<UPlanetExposure>();
	const float Rained = Exposure ? Exposure->Body().Top.Water : 0.f;
	const float Settled = Planet->ForcedSnow >= 0.f ? Planet->ForcedSnow : Exposure ? Exposure->Body().Top.Snow : 0.f;

	// What lies at a place: the ground of the planet, the sea over it, the weather on it.
	auto Under = [&](const FVector& World)
	{
		const FVector Dir = Planet->DirectionAt(World);
		const double Height = Shape.Height(Dir);
		const float Water = Planet->ForcedWater >= 0.f ? Planet->ForcedWater
			: FMath::Max(Shape.GroundWater(Shape.Climate(Dir, Height), Shape.Biome(Dir, Height, Shape.Weights(Dir, Height, 1.0)), Height), Rained);
		const double Depth = FMath::Max(0.0, Shape.WaterLevel(Dir) - Height);
		return GroundKind(Shape.Weights(Dir, Height, 1.0), Water, Settled, Depth);
	};

	FDrive Drive;
	Drive.bDriven = Cast<APlayerController>(Pawn->GetController()) != nullptr;
	const FVector Up = Planet->UpAt(Pawn->GetActorLocation());
	Drive.Speed = FVector::VectorPlaneProject(Pawn->GetVelocity(), Up).Size();
	Drive.TemperatureC = Planet->Air.TemperatureC;

	if (const APlanetCraft* Craft = Cast<APlanetCraft>(Pawn))
	{
		const UStaticMeshComponent* Body = Cast<UStaticMeshComponent>(Pawn->GetRootComponent());
		if (!Body || !Body->GetStaticMesh()) return;
		const FBoxSphereBounds Bounds = Body->GetStaticMesh()->GetBounds();
		const FVector Low = Bounds.Origin - Bounds.BoxExtent, High = Bounds.Origin + Bounds.BoxExtent;
		const FTransform& Here = Body->GetComponentTransform();
		Drive.Vehicle = Craft->Kind == EPlanetCraftKind::Boat ? EVehicle::Boat
			: Craft->Kind == EPlanetCraftKind::Submarine ? EVehicle::Boat
			: Craft->Kind == EPlanetCraftKind::Plane ? EVehicle::Plane
			: Craft->Kind == EPlanetCraftKind::Hybrid || Craft->Kind == EPlanetCraftKind::Helicopter ? EVehicle::Hybrid : EVehicle::Car;
		const double Ground = Planet->GroundAt(Pawn->GetActorLocation());
		const double Surface = Ground < Planet->WaterLevelAt(Pawn->GetActorLocation()) ? Planet->SeaHeightAt(Pawn->GetActorLocation()) : Ground;
		Drive.ClearanceCm = Planet->AltitudeAt(Pawn->GetActorLocation()) - Craft->GetKeel() - Surface;
		if (Craft->Kind == EPlanetCraftKind::Submarine) Drive.ClearanceCm = Surface - Planet->AltitudeAt(Pawn->GetActorLocation());   // its depth
		// Down there its engines stir bubbles, not the surface.
		const bool bSunk = Craft->GetWet() > 0.9f;
		if (bSunk) Drive.ClearanceCm = 1.0e6;
		Drive.bTouching = Drive.ClearanceCm < (Drive.Vehicle == EVehicle::Car ? 15.0 : Drive.Vehicle == EVehicle::Boat ? 90.0 : Drive.Vehicle == EVehicle::Plane ? 150.0 : 600.0);
		Drive.Ground = Under(Pawn->GetActorLocation());
		TArray<APlanetCraft::FJet> Jets;
		// No air, nothing to condense.
		if (Drive.bDriven && !bSunk && !Craft->IsCosmic() && Planet->AltitudeAt(Pawn->GetActorLocation()) - Planet->SpaceBase() < PlanetMoves::SpaceAltitude && Shape.AirShare > 0.05) Craft->GetJets(Jets);
		for (const APlanetCraft::FJet& Jet : Jets) Drive.Thrust = FMath::Max(Drive.Thrust, Jet.Power);
		FEmission E = Emission(Drive);
		if (Craft->Kind == EPlanetCraftKind::Bicycle || Craft->Kind == EPlanetCraftKind::Submarine) E.Exhaust = 0.f;

		// Where each thing comes out, on the surface or at the tail.
		auto Down = [&](const FVector& Local)
		{
			const FVector World = Here.TransformPosition(Local);
			const FVector Dir = Planet->DirectionAt(World);
			const double H = Planet->GroundAt(World);
			return Planet->GetActorTransform().TransformPosition(Dir * (Shape.Radius + (H < Planet->WaterLevelAt(World) ? Planet->SeaHeightAt(World) : H) + 8.0));
		};
		const double Middle = Bounds.Origin.Z;
		FSource Tail;
		Tail.Emission.Exhaust = E.Exhaust;
		Tail.Place = Here.TransformPosition(FVector(Drive.Vehicle == EVehicle::Plane ? High.X * 0.6 : Low.X, Low.Y * 0.1, Middle));
		Sources.Add(Tail);
		// From the outlets themselves, wherever the engines point: the two engines and the tail.
		for (int32 i = 0; E.Trail > 0.f && i < Jets.Num() && i < 3; ++i)
		{
			FSource Nozzle;
			Nozzle.Emission.Trail = E.Trail * float(Jets[i].Power);
			Nozzle.Way = Jets[i].Way;
			Nozzle.Place = Jets[i].Place + Jets[i].Way * (150.0 + 300.0 * Jets[i].Power);
			Sources.Add(Nozzle);
		}
		FSource Below;
		Below.Emission = E;
		Below.Emission.Exhaust = Below.Emission.Trail = Below.Emission.Spray = 0.f;
		if (Drive.Vehicle == EVehicle::Boat)
		{
			Below.Place = Down(FVector(Low.X, 0.0, 0.0));
			Sources.Add(Below);
			for (double Side : { -0.75, 0.75 })
			{
				FSource Bows;
				Bows.Emission.Spray = E.Spray;
				Bows.Emission.Wake = E.Wake * 0.5f;
				Bows.bBow = true;
				Bows.Place = Down(FVector(High.X * 0.45, Side * Bounds.BoxExtent.Y, 0.0)) + Body->GetRightVector() * Side * 30.0;
				Sources.Add(Bows);
			}
		}
		else if (Drive.Vehicle == EVehicle::Car)
		{
			Below.Place = Down(FVector(Low.X * 0.8, 0.0, 0.0));
			Sources.Add(Below);
		}
		else
		{
			// Behind the propeller and the wings, or in a ring under the hovering machine.
			const int32 Count = Drive.Vehicle == EVehicle::Plane ? 2 : 4;
			for (int32 i = 0; i < Count; ++i)
			{
				FSource Each = Below;
				const double A = 2.0 * UE_DOUBLE_PI * (i + Random.FRand()) / Count;
				const FVector At = Drive.Vehicle == EVehicle::Plane
					? FVector(Bounds.Origin.X - 60.0, (i ? 1.0 : -1.0) * 120.0, 0.0)
					: FVector(Bounds.Origin.X + FMath::Cos(A) * Bounds.BoxExtent.X, FMath::Sin(A) * Bounds.BoxExtent.Y * 1.3, 0.0);
				Each.Place = Down(At);
				Sources.Add(Each);
			}
		}
		Last = E;
		return;
	}

	const UChaosWheeledVehicleMovementComponent* Wheeled = Pawn->FindComponentByClass<UChaosWheeledVehicleMovementComponent>();
	const USkeletalMeshComponent* Body = Pawn->FindComponentByClass<USkeletalMeshComponent>();
	if (!Wheeled || !Body) return;
	Drive.Vehicle = EVehicle::Car;
	Last = FEmission();
	FEmission Exhaust = Emission(Drive);
	for (int32 i = 0; i < Wheeled->Wheels.Num() && i < Wheeled->WheelSetups.Num(); ++i)
	{
		const UChaosVehicleWheel* Wheel = Wheeled->Wheels[i];
		if (!Wheel) continue;
		const FVector Hub = Body->GetBoneLocation(Wheeled->WheelSetups[i].BoneName);
		const FWheelStatus& Status = Wheeled->GetWheelState(i);
		FSource Source;
		Source.Place = Hub - Pawn->GetActorUpVector() * Wheel->WheelRadius * 0.8;
		Drive.bTouching = !Wheel->IsInAir();
		Drive.bSlipping = Status.bIsSlipping || Status.bIsSkidding;
		Drive.Ground = Under(Source.Place);
		Source.Emission = Emission(Drive);
		Source.Emission.Exhaust = 0.f;
		// Front wheels throw little, except water.
		if (!Wheel->bAffectedByHandbrake)
		{
			Source.Emission.Dust *= 0.3f;
			Source.Emission.Mud *= 0.3f;
			Source.Emission.Powder *= 0.3f;
		}
		Last.Dust = FMath::Max(Last.Dust, Source.Emission.Dust);
		Last.Mud = FMath::Max(Last.Mud, Source.Emission.Mud);
		Last.Powder = FMath::Max(Last.Powder, Source.Emission.Powder);
		Last.Splash = FMath::Max(Last.Splash, Source.Emission.Splash);
		Sources.Add(Source);
	}
	Last.Exhaust = Exhaust.Exhaust;
	FSource Pipe;
	Pipe.Emission.Exhaust = Exhaust.Exhaust;
	Pipe.Place = Pawn->GetActorLocation() - Pawn->GetActorForwardVector() * 240.0 + Pawn->GetActorUpVector() * 35.0;
	Sources.Add(Pipe);
}

UPlanetVehicleFx::FSpeck* UPlanetVehicleFx::Add()
{
	if (Specks.Num() < MaxSpecks) return &Specks.AddDefaulted_GetRef();
	Next = (Next + 1) % MaxSpecks;
	Specks[Next] = FSpeck();
	return &Specks[Next];
}

void UPlanetVehicleFx::Throw(const FSource& Source, const FVector& Velocity, float Dt)
{
	const FTransform& World = Planet->GetActorTransform();
	const FVector Up = Planet->UpAt(Source.Place);
	const FVector Forward = FVector::VectorPlaneProject(GetOwner()->GetActorForwardVector(), Up).GetSafeNormal();
	const FVector Right = FVector::CrossProduct(Up, Forward);
	const double Speed = Velocity.Size();

	auto Emit = [&](int32 Emitter, float Strength, float Rate, TFunctionRef<void(FSpeck&, FVector&, FVector&)> Shape)
	{
		if (Strength <= 0.f) return;
		Owed[Emitter] += Strength * Rate * Dt;
		while (Owed[Emitter] >= 1.f)
		{
			Owed[Emitter] -= 1.f;
			FVector Place = Source.Place, Kick = FVector::ZeroVector;
			FSpeck Speck;
			Shape(Speck, Place, Kick);
			// Born somewhere along the way since the last tick, not all in one clot.
			Place -= Velocity * (Dt * Random.FRand());
			Speck.Place = World.InverseTransformPositionNoScale(Place);
			Speck.Speed = World.InverseTransformVectorNoScale(Kick);
			*Add() = Speck;
		}
	};
	auto Jitter = [this](double Amount) { return Random.VRand() * (Amount * Random.FRand()); };
	const FEmission& E = Source.Emission;

	auto Cloud = [&](FSpeck& Speck, FVector& Place, FVector& Kick, const FLinearColor& Colour, float Alpha, float Life, float Start, float End)
	{
		Place += Jitter(25.0) + Up * 10.0;
		Kick = Velocity * 0.25 - Forward * (80.0 + Speed * 0.1) + Up * (60.0 + 140.0 * Random.FRand()) + Jitter(120.0);
		Speck.Colour = Colour;
		Speck.Alpha = Alpha;
		Speck.Life = Life * (0.7f + 0.6f * Random.FRand());
		Speck.Start = Start;
		Speck.End = End * (0.7f + 0.6f * Random.FRand());
		Speck.Drag = 1.8f;
		Speck.Weight = 0.04f;
	};
	auto Drops = [&](FSpeck& Speck, FVector& Place, FVector& Kick, const FLinearColor& Colour, float Alpha, float Size, double Rise)
	{
		Place += Jitter(18.0);
		Kick = Velocity * 0.55 + Right * ((Random.FRand() - 0.5) * 420.0) + Up * (Rise * (0.4 + 0.8 * Random.FRand())) + Jitter(90.0);
		Speck.Colour = Colour;
		Speck.Alpha = Alpha;
		Speck.Life = 0.5f + 0.5f * Random.FRand();
		Speck.Start = Size * (0.5f + Random.FRand());
		Speck.End = Speck.Start * 0.7f;
		Speck.Weight = 1.f;
		Speck.Drag = 0.5f;
		Speck.Stretch = 0.02f;
	};

	Emit(Dust, E.Dust, 45.f, [&](FSpeck& S, FVector& P, FVector& K) { Cloud(S, P, K, FLinearColor(0.56f, 0.43f, 0.27f), 0.45f, 1.8f, 40.f, 260.f); });
	Emit(Smoke, E.Smoke, 22.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		const float Grey = 0.03f + 0.05f * Random.FRand();
		Cloud(S, P, K, FLinearColor(Grey, Grey, Grey), 0.5f, 5.f, 60.f, 420.f);
		K = Velocity * 0.2 + Up * (180.0 + 160.0 * Random.FRand()) + Jitter(60.0);
		S.Drag = 0.25f;
		S.Weight = -0.02f;
	});
	Emit(Powder, E.Powder, 55.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		Cloud(S, P, K, FLinearColor(0.72f, 0.77f, 0.86f), 0.65f, 1.3f, 30.f, 190.f);
		S.Weight = 0.25f;
	});
	Emit(Mud, E.Mud, 130.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		Drops(S, P, K, FLinearColor(0.07f, 0.045f, 0.022f), 0.95f, 15.f, 330.0);
		K -= Forward * Speed * 0.3;
	});
	Emit(Splash, E.Splash, 90.f, [&](FSpeck& S, FVector& P, FVector& K) { Drops(S, P, K, FLinearColor(0.55f, 0.65f, 0.68f), 0.55f, 9.f, 380.0); });
	Emit(Bow, E.Spray, 110.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		const double Out = FVector::DotProduct(Source.Place - GetOwner()->GetActorLocation(), Right) > 0.0 ? 1.0 : -1.0;
		if (Random.FRand() < 0.2f)
		{
			Cloud(S, P, K, FLinearColor(0.8f, 0.85f, 0.88f), 0.18f, 0.8f, 30.f, 140.f);
			K = Velocity * 0.5 + Right * Out * 180.0 + Up * 130.0;
			return;
		}
		Drops(S, P, K, FLinearColor(0.75f, 0.82f, 0.85f), 0.6f, 7.f, 260.0);
		K += Right * Out * (150.0 + 250.0 * Random.FRand());
	});
	Emit(Wake, E.Wake, Source.bBow ? 34.f : 60.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		// Foam stays where the hull left it and spreads; the two edges of the V move apart.
		P += Right * ((Random.FRand() - 0.5) * 120.0);
		if (Source.bBow)
		{
			const double Out = FVector::DotProduct(Source.Place - GetOwner()->GetActorLocation(), Right) > 0.0 ? 1.0 : -1.0;
			K = Right * Out * (90.0 + Speed * 0.12);
		}
		else
		{
			K = Jitter(40.0);
		}
		S.Colour = FLinearColor(0.82f, 0.86f, 0.88f);
		S.Alpha = 0.95f * FMath::Sqrt(E.Wake);
		S.Life = 2.5f + 2.f * Random.FRand();
		S.Start = Source.bBow ? 45.f : 90.f;
		S.End = Source.bBow ? 170.f : 380.f;
		S.Drag = 0.6f;
		S.bFlat = true;
		S.Axis = World.InverseTransformVectorNoScale(Forward);
	});
	Emit(Mist, E.Mist, 30.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		Cloud(S, P, K, FLinearColor(0.8f, 0.86f, 0.9f), 0.34f, 0.9f, 30.f, 170.f);
		const FVector Out = FVector::VectorPlaneProject(Source.Place - GetOwner()->GetActorLocation(), Up).GetSafeNormal();
		K = Velocity * 0.4 + Out * (250.0 + 200.0 * Random.FRand()) + Up * (40.0 + 120.0 * Random.FRand());
	});
	Emit(Exhaust, E.Exhaust, 14.f, [&](FSpeck& S, FVector& P, FVector& K)
	{
		Cloud(S, P, K, FLinearColor(0.3f, 0.3f, 0.32f), 0.10f + 0.12f * E.Exhaust, 0.9f, 8.f, 70.f);
		P = Source.Place + Jitter(5.0);
		K = Velocity * 0.6 - Forward * 120.0 + Up * 30.0 + Jitter(30.0);
		S.Weight = -0.05f;
	});
	// One puff every 2 m, or it would read as beads.
	Emit(Trail, FMath::Min(1.f, E.Trail * 2.f), float(FMath::Clamp(Speed / 200.0, 30.0, 130.0)), [&](FSpeck& S, FVector& P, FVector& K)
	{
		// Past the end of the flame it stays where it was left, thins out and spreads.
		P += Jitter(8.0);
		K = Source.Way * 300.0 + Jitter(30.0);
		S.Colour = FLinearColor(0.78f, 0.83f, 0.9f);
		S.Alpha = 0.15f + 0.35f * E.Trail;
		S.Life = 1.6f + 0.8f * Random.FRand();
		S.Start = 45.f;
		S.End = 260.f;
		S.Drag = 2.5f;
		S.Weight = 0.f;
	});
}

void UPlanetVehicleFx::Draw(float Dt)
{
	if (!Quads)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Puff.M_Puff"));
		if (!Plane || !Material) return;
		Quads = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		Quads->ComponentTags.Add(TEXT("PlanetFx"));
		Quads->SetStaticMesh(Plane);
		Quads->SetUsingAbsoluteLocation(true);
		Quads->SetUsingAbsoluteRotation(true);
		Quads->SetUsingAbsoluteScale(true);
		Quads->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Quads->SetCastShadow(false);
		Quads->SetVisibleInRayTracing(false);
		Quads->bAffectDynamicIndirectLighting = false;
		Quads->bAffectDistanceFieldLighting = false;
		Quads->NumCustomDataFloats = 5;
		Quads->SetMaterial(0, Material);
		Quads->RegisterComponent();
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, GetOwner()->GetActorLocation(), FVector::ZeroVector), MaxSpecks);
		Quads->AddInstances(Hidden, false, true);
	}

	FVector Eye = GetOwner()->GetActorLocation();
	FRotator Unused;
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->GetPlayerViewPoint(Eye, Unused);

	const FTransform& World = Planet->GetActorTransform();
	TArray<FTransform> Transforms;
	Transforms.Init(FTransform(FQuat::Identity, Eye, FVector::ZeroVector), MaxSpecks);
	TArray<float> Data;
	Data.Init(0.f, MaxSpecks * 5);
	bool bAny = false;
	for (int32 i = 0; i < Specks.Num(); ++i)
	{
		FSpeck& S = Specks[i];
		if (S.Age >= S.Life) continue;
		S.Age += Dt;
		if (S.Age >= S.Life) continue;
		bAny = true;
		const FVector Dir = S.Place.GetSafeNormal();
		S.Speed -= Dir * (VehicleFxGravity * S.Weight * Dt);
		S.Speed *= FMath::Exp(-S.Drag * Dt);
		S.Place += S.Speed * Dt;
		const float T = S.Age / S.Life;
		const double Size = FMath::Lerp(S.Start, S.End, FMath::Sqrt(T)) / 100.0;
		FVector Place = World.TransformPositionNoScale(S.Place);
		const FVector Up = World.TransformVectorNoScale(Dir);
		FQuat Turn;
		FVector Scale(Size, Size, 1.0);
		if (S.bFlat)
		{
			// Lies on the swell, which moves under it.
			Place = World.TransformPositionNoScale(Dir * (Planet->GetShape().Radius + Planet->SeaHeightAt(Place) + 22.0));
			Turn = FRotationMatrix::MakeFromZX(Up, World.TransformVectorNoScale(S.Axis)).ToQuat();
			Scale.X *= 2.0;   // drawn out along the track
		}
		else
		{
			const FVector ToEye = (Eye - Place).GetSafeNormal();
			const FVector Flight = World.TransformVectorNoScale(S.Speed);
			const FVector Along = S.Stretch > 0.f ? FVector::VectorPlaneProject(Flight, ToEye) : Up;
			Turn = FRotationMatrix::MakeFromZX(ToEye, Along.IsNearlyZero() ? Up : Along).ToQuat();
			if (S.Stretch > 0.f) Scale.X += S.Stretch * Along.Size() / 100.0;
		}
		// Nothing fills the eye.
		if (FVector::DistSquared(Place, Eye) < FMath::Square(120.0)) continue;
		Transforms[i] = FTransform(Turn, Place, Scale);
		float* Slot = &Data[i * 5];
		Slot[0] = S.Colour.R;
		Slot[1] = S.Colour.G;
		Slot[2] = S.Colour.B;
		Slot[3] = S.Alpha * FMath::Min(1.f, T * 8.f) * (1.f - T);
		Slot[4] = S.Glow;
	}
	Quads->SetVisibility(bAny);
	if (!bAny)
	{
		Specks.Reset();
		Next = 0;
		return;
	}
	for (int32 i = 0; i < MaxSpecks; ++i)
	{
		Quads->SetCustomData(i, MakeArrayView(&Data[i * 5], 5), false);
	}
	// Not "mark the render state dirty": that makes the whole proxy anew, and now and then the engine then reads the
	// instances while its own task is still writing them (assertion in InstanceDataSceneProxy.h, 2026-12-20).
	Quads->BatchUpdateInstancesTransforms(0, Transforms, true, false, true);
}

void UPlanetVehicleFx::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Dt, TickType, Tick);
	if (!Planet) return;
	const APawn* Pawn = Cast<APawn>(GetOwner());
	// A parked vehicle costs nothing once its last specks are gone.
	const bool bDriven = Pawn && Cast<APlayerController>(Pawn->GetController());
	if (!bDriven) Last = PlanetVehicleFx::FEmission();
	if (bDriven) Burning = 0.f;
	if (!bDriven && Specks.IsEmpty() && Burning <= 0.f) return;
	const float Step = FMath::Min(Dt, 0.05f);
	if (bDriven && CVarVehicleFx.GetValueOnGameThread() != 0)
	{
		TArray<FSource> Sources;
		Gather(Sources);
		// Rates are per source: what a sub-speck is owed carries over from one source and tick to the next.
		const FVector Velocity = Pawn->GetVelocity();
		for (const FSource& Source : Sources) Throw(Source, Velocity, Step);
	}
	else if (Burning > 0.f && Pawn && CVarVehicleFx.GetValueOnGameThread() != 0)
	{
		Burning -= Dt;
		FSource Fire;
		Fire.Place = Pawn->GetActorLocation() + Planet->UpAt(Pawn->GetActorLocation()) * 60.0;
		Fire.Emission.Smoke = Last.Smoke = FMath::Clamp(Burning / 60.f, 0.f, 1.f);
		Throw(Fire, Pawn->GetVelocity(), Step);
	}
	Draw(Step);
}
