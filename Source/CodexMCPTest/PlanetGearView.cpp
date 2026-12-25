#include "PlanetGearView.h"
#include "PlanetDrift.h"
#include "PlanetFauna.h"
#include "PlanetFaunaModel.h"
#include "PlanetFaunaView.h"
#include "PlanetOutfitView.h"
#include "PlanetRandom.h"
#include "PlanetSystemView.h"
#include "PlanetWaves.h"
#include "ProceduralPlanet.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"

using namespace PlanetGear;

namespace
{
	/** Of the meshes of build_gear.py, cm. */
	constexpr double RodTip = 214.0, BowTip = 63.0, BowBack = 17.0, AxeHead = 76.0;
	constexpr int32 ThreadParts = 16;
	constexpr int32 MostFires = 6, MostArrows = 24;

	/** What a species is called at the end of a line. */
	FString GearFishName(const FString& Species, bool bFresh)
	{
		if (bFresh) return TEXT("une truite");
		static const TMap<FString, FString> Names = { { TEXT("Sardine School"), TEXT("une sardine") }, { TEXT("Flatfish"), TEXT("un poisson plat") },
			{ TEXT("Atlantic Cod"), TEXT("une morue") }, { TEXT("Reef Fish"), TEXT("un poisson de récif") } };
		const FString* Name = Names.Find(Species);
		return Name ? *Name : FString(TEXT("un poisson"));
	}

	FString GearButton() { return PlanetActions::UsesPad() ? TEXT("RT") : TEXT("clic gauche"); }
}

UPlanetGearComponent::UPlanetGearComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// The hands must have their place of this frame.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

UStaticMeshComponent* UPlanetGearComponent::Make(const TCHAR* Asset, UObject* Outer)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Outer ? Outer : GetOwner(), NAME_None, RF_Transient);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *(FString(Asset).StartsWith(TEXT("/")) ? FString(Asset) : FString::Printf(TEXT("/Game/ProceduralPlanet/Explorer/%s.%s"), Asset, Asset))));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	if (Outer) C->SetupAttachment(CastChecked<AActor>(Outer)->GetRootComponent());
	else
	{
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetUsingAbsoluteScale(true);
	}
	C->RegisterComponent();
	return C;
}

void UPlanetGearComponent::Take(int32 Gear)
{
	Held = EGear(FMath::Clamp(Gear, 0, int32(EGear::Count) - 1));
	SwingTime = CastTime = -1.0;
	DrawShare = 0.0;
	Loosed = 1.0;
	Line = FFishing();
	bWoodAhead = false;
	Tell(NameOf(Held));
}

TArray<int32> UPlanetGearComponent::GetCounts() const
{
	int32 Alight = 0;
	for (const FFire& F : Fires) Alight += F.Fuel > 0.0;
	return { Wood, Fish, Game, Hits, Shot, Alight };
}

TArray<float> UPlanetGearComponent::GetFishing() const
{
	return { float(Line.Phase), float(Line.Tension), float(Line.Pull), float(Line.Line) };
}

TArray<FVector> UPlanetGearComponent::GetPlaces() const
{
	const AProceduralPlanet* Planet = World.Get();
	const FTransform Home = Planet ? Planet->GetActorTransform() : FTransform::Identity;
	const TObjectPtr<UStaticMeshComponent>* Tool = Tools.Find(int32(Held));
	const double Head = Held == EGear::Axe ? AxeHead : Held == EGear::Rod ? RodTip : 0.0;
	return { Fires.Num() ? Home.TransformPositionNoScale(Fires.Last().Place) : FVector::ZeroVector, Home.TransformPositionNoScale(Float),
		Tool && *Tool ? (*Tool)->GetComponentTransform().TransformPosition(FVector(Head, 0.0, 0.0)) : FVector::ZeroVector };
}

TArray<FVector> UPlanetGearComponent::GetFires() const
{
	TArray<FVector> Out;
	for (const FFire& F : Fires) Out.Add(F.Place);
	return Out;
}

FString UPlanetGearComponent::GetStatus() const
{
	FString Out;
	if (Held == EGear::None && !(Wood + Fish + Game)) return Out;
	if (Wood) Out += FString::Printf(TEXT("   bois %d"), Wood);
	if (Fish) Out += FString::Printf(TEXT("   poisson %d"), Fish);
	if (Game) Out += FString::Printf(TEXT("   gibier %d"), Game);
	return Out;
}

TOptional<FPlanetHud::FHint> UPlanetGearComponent::GetHint() const
{
	using PlanetActions::EAct;
	const auto Say = [](const FString& What) { return FPlanetHud::FHint{ What }; };
	if (Line.Phase == EFishing::Bite) return Say(TEXT("ça mord !  ") + GearButton() + TEXT(" : ferrer"));
	if (Line.Phase == EFishing::Fight)
	{
		return Say(Line.Tension > 0.72 ? FString(TEXT("la ligne va casser : relâcher")) : GearButton() + TEXT(" tenu : ramener") + FString::Printf(TEXT("  —  %.0f m"), Line.Line));
	}
	if (ToldFor > 0.0) return Say(Told);
	if (Lies != INDEX_NONE) return FPlanetHud::FHint{ FString(), EAct::Use, TEXT("ramasser le gibier") };
	if (Line.Phase == EFishing::Waiting) return Say(TEXT("la ligne est à l’eau  —  ") + GearButton() + TEXT(" : ramener"));
	if (Held == EGear::Axe && bWoodAhead) return Say(GearButton() + FString::Printf(TEXT(" : couper  —  %d"), BlowsLeft));
	if (Held == EGear::Rod && Line.Phase == EFishing::Idle && CastTime < 0.0) return Say(GearButton() + TEXT(" : lancer"));
	if (Held == EGear::Bow && DrawShare <= 0.0) return Say(GearButton() + TEXT(" tenu : bander l’arc"));
	return TOptional<FPlanetHud::FHint>();
}

double UPlanetGearComponent::WaterAt(const FVector& At) const
{
	const double Level = World->WaterLevelAt(At);
	return Level < 1.0 ? World->SeaHeightAt(At) : Level;
}

FVector UPlanetGearComponent::AtHeight(const FVector& At, double Height) const
{
	return World->GetActorLocation() + World->UpAt(At) * (World->GetShape().Radius + Height);
}

UPlanetGearComponent::FFire* UPlanetGearComponent::NearFire(double Within)
{
	const FVector Here = World->GetActorTransform().InverseTransformPositionNoScale(GetOwner()->GetActorLocation());
	return Fires.FindByPredicate([&](const FFire& F) { return FVector::Dist(F.Place, Here) < Within; });
}

void UPlanetGearComponent::Step(AProceduralPlanet& Planet, const APlayerController* PC, bool bShown, bool bFree, float Rain, float Dt)
{
	World = &Planet;
	bOut = bShown;
	ToldFor = FMath::Max(0.0, ToldFor - Dt);
	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !PC) return;
	const bool bHeld = bFree && (bPretended || PC->IsInputKeyDown(EKeys::LeftMouseButton) || PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) > 0.45f);
	const bool bPressed = bHeld && !bWasHeld;
	bWasHeld = bHeld;
	if (!bShown)
	{
		SwingTime = CastTime = -1.0;
		DrawShare = 0.0;
		Line = FFishing();
	}

	Looked -= Dt;
	if (Looked <= 0.0)
	{
		Looked = 0.2;
		Lies = Planet.Fauna && bFree ? Planet.Fauna->Gather(Character->GetActorLocation(), 190.0, true) : INDEX_NONE;
		if (Held == EGear::Axe && SwingTime < 0.0)
		{
			const AProceduralPlanet::FChop There = Planet.ChopAt(*Character, Character->GetActorForwardVector(), true);
			bWoodAhead = There.bHit;
			BlowsLeft = There.Left;
		}
	}

	if (Held == EGear::Axe) UseAxe(Planet, bPressed, Dt);
	if (Held == EGear::Bow) UseBow(Planet, PC, bHeld, Dt);
	if (Held == EGear::Rod) UseRod(Planet, PC, bHeld, bPressed, Dt);
	FlyArrows(Planet, Dt);
	TendFires(Planet, Rain, Dt);

	// The gesture of this frame. Each change of gesture starts from where the arms are.
	FArms Wanted = bShown ? Carry(Held) : FArms();
	int32 Now = bShown ? int32(Held) : -1;
	bool bBusy = false;
	const bool bAiming = Held == EGear::Bow && (DrawShare > 0.0 || Loosed < 0.35);
	if (SwingTime >= 0.0) Wanted = Swing(SwingTime), Now = 10, bBusy = true;
	else if (bAiming) Wanted = Draw(DrawShare), Now = 11, bBusy = true;
	else if (CastTime >= 0.0) Wanted = Cast(CastTime), Now = 12, bBusy = true;
	else if (Line.Phase != EFishing::Idle) Wanted = PlanetGear::Fish(Line.Tension, Crank, Reeling), Now = 13, bBusy = true;
	bLampInHand = bLamp && bShown && !bBusy && Held != EGear::Bow;
	if (bLampInHand)
	{
		const FArms Left = Lamp();
		Wanted.Hands[0] = Left.Hands[0];
		Wanted.Elbows[0] = Left.Elbows[0];
		Wanted.Shaft[0] = Left.Shaft[0];
		Wanted.Fingers[0] = Left.Fingers[0];
		Wanted.Hold[0] = Wanted.Grip[0] = 1.0;
		Now += 20;
	}
	if (Now != Gesture)
	{
		Before = Shown;
		Gesture = Now;
		GestureAge = 0.0;
	}
	GestureAge += Dt;
	Shown = GestureAge < 0.22 ? Blend(Before, Wanted, FMath::SmoothStep(0.0, 0.22, GestureAge)) : Wanted;
	Face(PC, bBusy);

	// The frame of the arms: the way of the body, or of the eyes for what one aims with.
	FVector Eye;
	FRotator Look;
	PC->GetPlayerViewPoint(Eye, Look);
	const FVector Up = Planet.UpAt(Character->GetActorLocation());
	const FVector Body = FVector::VectorPlaneProject(Character->GetActorForwardVector(), Up).GetSafeNormal();
	FVector Aim = Look.Vector();
	if (bAiming)
	{
		// The eye is beside the body: both must look at the same thing.
		FHitResult Hit;
		FCollisionQueryParams Skip(NAME_None, false, Character);
		const FVector Far = Eye + Aim * 9000.0;
		FVector At = GetWorld()->LineTraceSingleByChannel(Hit, Eye + Aim * 300.0, Far, ECC_Visibility, Skip) ? FVector(Hit.ImpactPoint) : Far;
		// Beasts have no body for a trace.
		if (Planet.Fauna) At = Eye + Aim * (300.0 + Planet.Fauna->Sight(Eye + Aim * 300.0, At, FVector::Dist(Eye, At) - 300.0));
		AimAt = At;
		const FVector From = Character->GetActorLocation() + Up * 55.0;
		// Held a little above what is near, as an archer does by habit; farther, it is for the player to do.
		const double Away = FMath::Min(FVector::Dist(At, From), 4500.0), Speed = FMath::Max(Launch(DrawShare), 0.5 * ArrowSpeed);
		Aim = (At - From).GetSafeNormal();
		Aim = (Aim + Up * (981.0 * Planet.GetGravityShare() * Away / (2.0 * Speed * Speed))).GetSafeNormal();
	}
	const FVector Side = FVector::CrossProduct(Up, Body);
	const FVector Flat = FVector::VectorPlaneProject(Aim, Up).GetSafeNormal();
	const double Most = bAiming ? 75.0 : bLampInHand ? 55.0 : 0.0;
	const double Yaw = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Flat, Side), FVector::DotProduct(Flat, Body))), -Most, Most);
	const double Pitch = bAiming || bLampInHand ? FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FVector::DotProduct(Aim, Up), -1.0, 1.0))), -50.0, 55.0) : 0.0;
	const FVector Level = FQuat(Up, FMath::DegreesToRadians(Yaw)).RotateVector(Body);
	BeamWay = (Level * FMath::Cos(FMath::DegreesToRadians(Pitch)) + Up * FMath::Sin(FMath::DegreesToRadians(Pitch))).GetSafeNormal();
	const FTransform Mesh = Character->GetMesh()->GetComponentTransform();
	const FVector Right = FVector::CrossProduct(Up, Level).GetSafeNormal();
	Pose.Arms = Shown;
	Pose.Twist = bAiming ? 1.0 : 0.0;
	Pose.Ahead = Mesh.InverseTransformVectorNoScale(BeamWay);
	Pose.Right = Mesh.InverseTransformVectorNoScale(Right);
	Pose.Up = Mesh.InverseTransformVectorNoScale(FVector::CrossProduct(BeamWay, Right));
}

void UPlanetGearComponent::Face(const APlayerController* PC, bool bWanted)
{
	UCharacterMovementComponent* Move = CastChecked<ACharacter>(GetOwner())->GetCharacterMovement();
	if (bWanted)
	{
		if (!bFacing)
		{
			bOrientBefore = Move->bOrientRotationToMovement;
			bDesiredBefore = Move->bUseControllerDesiredRotation;
			RateBefore = Move->RotationRate;
		}
		Move->bOrientRotationToMovement = false;
		Move->bUseControllerDesiredRotation = true;
		Move->RotationRate = FRotator(0.0, 420.0, 0.0);
		// The character's own state for it: its animations then turn the feet as well, not the capsule alone.
		Aimed(true);
	}
	else if (bFacing)
	{
		Move->bOrientRotationToMovement = bOrientBefore;
		Move->bUseControllerDesiredRotation = bDesiredBefore;
		Move->RotationRate = RateBefore;
		Aimed(false);
	}
	bFacing = bWanted;
}

void UPlanetGearComponent::Aimed(bool bAim)
{
	const FStructProperty* State = FindFProperty<FStructProperty>(GetOwner()->GetClass(), TEXT("CharacterInputState"));
	if (!State) return;
	void* Values = State->ContainerPtrToValuePtr<void>(GetOwner());
	for (TFieldIterator<FBoolProperty> It(State->Struct); It; ++It)
	{
		if (It->GetName().StartsWith(TEXT("WantsToAim"))) It->SetPropertyValue_InContainer(Values, bAim);
	}
}

double UPlanetGearComponent::ByDay() const
{
	// As the lamps of the craft: the light of this world is a thousand times weaker than the real one, its lamps are not.
	const double Sun = World->Systems ? FVector::DotProduct(World->Systems->GetSunDirection(), World->UpAt(GetOwner()->GetActorLocation())) : 0.0;
	return FMath::Lerp(1.0, 0.02, FMath::SmoothStep(-0.12, 0.15, Sun));
}

void UPlanetGearComponent::UseAxe(AProceduralPlanet& Planet, bool bPressed, double Dt)
{
	if (SwingTime < 0.0)
	{
		if (!bPressed) return;
		SwingTime = 0.0;
		bStruck = false;
	}
	SwingTime += Dt;
	if (!bStruck && SwingTime >= SwingImpact)
	{
		bStruck = true;
		ACharacter& Who = *CastChecked<ACharacter>(GetOwner());
		const AProceduralPlanet::FChop Cut = Planet.ChopAt(Who, Who.GetActorForwardVector());
		if (Cut.bHit)
		{
			++Hits;
			Wood += Cut.Logs;
			BlowsLeft = Cut.Left;
			if (Cut.Logs) Tell(FString::Printf(TEXT("%d bûches"), Cut.Logs));
			if (Planet.Fauna) Planet.Fauna->Startle(Cut.Place, Cut.bFell ? 8000.0 : 3000.0);
			// Chips fly out of the cut.
			if (!Chips) Chips = UPlanetDrift::MakeCloud(*GetOwner());
			if (Chips)
			{
				PlanetDrift::FLook Look;
				Look.Rate = 420.f;
				Look.Color = FLinearColor(0.62f, 0.44f, 0.25f, 0.95f);
				Look.Rise = FVector(0.0, 0.0, 190.0);
				Look.Fall = FVector(0.0, 0.0, -900.0);
				Look.Box = FVector(16.0, 16.0, 10.0);
				Look.Small = 2.f;
				Look.Large = 7.f;
				Look.Life = 0.7f;
				Chips->SetWorldLocation(Cut.Place);
				UPlanetDrift::Set(Chips, Look, (Who.GetActorLocation() - Cut.Place).GetSafeNormal() * 130.0);
				ChipsFor = 0.09;
			}
		}
	}
	if (ChipsFor > 0.0 && (ChipsFor -= Dt) <= 0.0) UPlanetDrift::Set(Chips, PlanetDrift::FLook(), FVector::ZeroVector);
	if (SwingTime >= SwingLength) SwingTime = -1.0;
}

void UPlanetGearComponent::UseBow(AProceduralPlanet& Planet, const APlayerController* PC, bool bHeld, double Dt)
{
	Loosed += Dt;
	if (bHeld && Loosed > 0.5)
	{
		DrawShare = FMath::Min(1.0, DrawShare + Dt / DrawLength);
		return;
	}
	if (DrawShare <= 0.0) return;
	const double Speed = Launch(DrawShare);
	DrawShare = 0.0;
	if (Speed <= 0.0) return;
	Loosed = 0.0;
	const FTransform Home = Planet.GetActorTransform();
	const TObjectPtr<UStaticMeshComponent>* Bow = Tools.Find(int32(EGear::Bow));
	const FVector From = Bow && *Bow ? (*Bow)->GetComponentLocation() : GetOwner()->GetActorLocation() + Planet.UpAt(GetOwner()->GetActorLocation()) * 55.0;
	while (Flying.Num() >= MostArrows)
	{
		if (Flying[0].Look.IsValid()) Flying[0].Look->DestroyComponent();
		Flying.RemoveAt(0);
	}
	FShaft& Shaft = Flying.AddDefaulted_GetRef();
	Shaft.Look = Make(TEXT("SM_GearArrow"), &Planet);
	Shaft.Flight.Place = Home.InverseTransformPositionNoScale(From);
	// From the bow, not from the shoulder: half a metre beside at every distance is a miss on anything small.
	const FVector Up = Planet.UpAt(From);
	const double Away = FMath::Min(FVector::Dist(AimAt, From), 4500.0);
	FVector Way = ((AimAt - From).GetSafeNormal() + Up * (981.0 * Planet.GetGravityShare() * Away / (2.0 * Speed * Speed))).GetSafeNormal();
	if (FVector::DotProduct(Way, BeamWay) < 0.94) Way = BeamWay;   // the arms could not turn that far
	Shaft.Flight.Speed = Home.InverseTransformVectorNoScale(Way * Speed);
}

void UPlanetGearComponent::FlyArrows(AProceduralPlanet& Planet, double Dt)
{
	const FTransform Home = Planet.GetActorTransform();
	const FVector Here = Home.InverseTransformPositionNoScale(GetOwner()->GetActorLocation());
	for (int32 i = Flying.Num() - 1; i >= 0; --i)
	{
		FShaft& Shaft = Flying[i];
		Shaft.Age += Dt;
		bool bGone = !Shaft.Look.IsValid() || Shaft.Age > (Shaft.bStuck ? 120.0 : 12.0) || FVector::Dist(Shaft.Flight.Place, Here) > 30000.0;
		if (!bGone && !Shaft.bStuck)
		{
			const FVector From = Shaft.Flight.Place;
			Fly(Shaft.Flight, From.GetSafeNormal() * (-981.0 * Planet.GetGravityShare()), Planet.GetShape().HasAir() ? 1.0 : 0.0, Dt);
			const FVector A = Home.TransformPositionNoScale(From), B = Home.TransformPositionNoScale(Shaft.Flight.Place), Way = (B - A).GetSafeNormal();
			FHitResult Hit;
			FCollisionQueryParams Skip(NAME_None, false, GetOwner());
			UPlanetFaunaComponent::FQuarry Beast;
			if (Planet.Fauna) Beast = Planet.Fauna->Shoot(A, B);
			if (Beast.Species != INDEX_NONE)
			{
				++Shot;
				Tell(Beast.bDown ? TEXT("touché") : TEXT("blessé, il s’enfuit"));
				bGone = true;
			}
			else if (GetWorld()->LineTraceSingleByChannel(Hit, A, B, ECC_Visibility, Skip))
			{
				Shaft.bStuck = true;
				Shaft.Flight.Place = Home.InverseTransformPositionNoScale(FVector(Hit.ImpactPoint) - Way * 58.0);
			}
			// Beyond the bodies kept near the player the ground is only a height.
			else if (Planet.AltitudeAt(B) < Planet.GroundAt(B)) Shaft.bStuck = true, Shaft.Flight.Place = Home.InverseTransformPositionNoScale(B - Way * 58.0);
			else if (Planet.AltitudeAt(B) < WaterAt(B)) bGone = true;
			if (Shaft.bStuck) Shaft.Age = 0.0;
			if (Shaft.Look.IsValid()) Shaft.Look->SetRelativeLocationAndRotation(Shaft.Flight.Place, Shaft.Flight.Speed.ToOrientationQuat());
		}
		if (!bGone) continue;
		if (Shaft.Look.IsValid()) Shaft.Look->DestroyComponent();
		Flying.RemoveAt(i);
	}
}

void UPlanetGearComponent::UseRod(AProceduralPlanet& Planet, const APlayerController* PC, bool bHeld, bool bPressed, double Dt)
{
	const FTransform Home = Planet.GetActorTransform();
	const AActor& Who = *GetOwner();
	const FVector Here = Who.GetActorLocation(), Up = Planet.UpAt(Here);
	const TArray<FVector> Places = GetPlaces();
	const FVector Tip = Places[2];
	if (Line.Phase == EFishing::Idle)
	{
		Reeling = FMath::Max(0.0, Reeling - Dt * 5.0);
		if (CastTime < 0.0 && bPressed) CastTime = 0.0;
	}
	if (CastTime >= 0.0)
	{
		const double Was = CastTime;
		CastTime += Dt;
		if (Was < CastRelease && CastTime >= CastRelease)
		{
			// Where the eyes meet the water, as far as a rod throws.
			FVector Eye;
			FRotator Look;
			PC->GetPlayerViewPoint(Eye, Look);
			const FVector Way = Look.Vector(), Level = FVector::VectorPlaneProject(Way, Up).GetSafeNormal();
			const double Down = -FVector::DotProduct(Way, Up), High = Planet.AltitudeAt(Eye) - WaterAt(Here + Level * 800.0);
			const double Away = Down > 0.02 && High > 0.0 ? FVector::DotProduct(Eye + Way * (High / Down) - Here, Level) : 1800.0;
			double Far = FMath::Clamp(Away, 450.0, 3200.0);
			// Looking down at one's feet still throws it over the shallows, as far as a rod can.
			for (double Try = Far; Try <= 3200.0; Try += 100.0)
			{
				const FVector Spot = Here + Level * Try;
				if (WaterAt(Spot) - Planet.GroundAt(Spot) < 45.0) continue;
				Far = Try;
				break;
			}
			FVector To = Here + Level * Far;
			To = AtHeight(To, FMath::Max(double(Planet.GroundAt(To)), WaterAt(To)));
			Line.Throw();
			FloatFrom = Home.InverseTransformPositionNoScale(Tip);
			FloatTo = Home.InverseTransformPositionNoScale(To);
			FloatFlight = 0.45 + FVector::Dist(Tip, To) / 1700.0;
			++Throws;
		}
		if (CastTime >= CastLength) CastTime = -1.0;
	}
	if (Line.Phase == EFishing::Idle) return;

	const double Was = Line.Tension;
	Line.Step(bHeld && Line.Phase == EFishing::Fight, bPressed && CastTime < 0.0, true, Dt);
	const bool bTurning = Line.Phase == EFishing::Fight || Line.Phase == EFishing::Landed;
	Reeling = FMath::Clamp(Reeling + (bTurning ? Dt : -Dt) * 5.0, 0.0, 1.0);
	if (bHeld && Line.Phase == EFishing::Fight) Crank += Dt * (1.6 - Line.Pull);

	switch (Line.Phase)
	{
	case EFishing::Flying:
	{
		const double Share = FMath::Min(1.0, Line.Time / FloatFlight);
		Float = FMath::Lerp(FloatFrom, FloatTo, Share) + FloatFrom.GetSafeNormal() * (4.0 * Share * (1.0 - Share) * 180.0);
		if (Share < 1.0) break;
		const FVector At = Home.TransformPositionNoScale(FloatTo);
		const double Depth = WaterAt(At) - Planet.GroundAt(At);
		if (Depth < 25.0 || !Planet.GetShape().HasAir())
		{
			Line = FFishing();
			Tell(TEXT("il n’y a pas assez d’eau ici"));
			break;
		}
		bFresh = Planet.WaterLevelAt(At) > 1.0;
		const int32 Draw = PlanetRandom::Numbered(Planet.GetShape().Seed, Throws * 7 + int32(GetWorld()->GetTimeSeconds()));
		Line.Afloat(FVector::Dist2D(Here, At) / 100.0, Draw);
		// One of those that live there, small enough for a rod.
		const double Warm = Planet.GetShape().Climate(Planet.DirectionAt(At), 0.0).TemperatureC;
		TArray<int32> Living;
		int32 Cod = INDEX_NONE;
		for (int32 s = 0; s < PlanetFauna::NumSpecies(); ++s)
		{
			const PlanetFauna::FSpecies& S = PlanetFauna::GetSpecies(s);
			const FString Name(S.Name);
			if (Name == TEXT("Atlantic Cod")) Cod = s;
			if (Name != TEXT("Sardine School") && Name != TEXT("Flatfish") && Name != TEXT("Atlantic Cod") && Name != TEXT("Reef Fish")) continue;
			if (Warm >= S.MinTemperatureC && Warm <= S.MaxTemperatureC) Living.Add(s);
		}
		FRandomStream Rng(Draw);
		Catch = bFresh || !Living.Num() ? Cod : Living[Rng.RandRange(0, Living.Num() - 1)];
		break;
	}
	case EFishing::Waiting:
	case EFishing::Bite:
	case EFishing::Fight:
	{
		FVector At = Home.TransformPositionNoScale(Float);
		if (Line.Phase == EFishing::Fight)
		{
			// The fish pulls to one side, then to the other, at the end of what is left of the line.
			const FVector Way = FVector::VectorPlaneProject(Home.TransformPositionNoScale(FloatTo) - Here, Up).GetSafeNormal();
			const double Swerve = 0.28 * FMath::Sin(Line.Time * 1.3) + 0.12 * FMath::Sin(Line.Time * 3.1);
			At = Here + FQuat(Up, Swerve).RotateVector(Way) * (Line.Line * 100.0);
		}
		const double Dip = Line.Phase == EFishing::Bite ? 9.0 + 5.0 * FMath::Sin(Line.Time * 19.0) : Line.Phase == EFishing::Fight ? 12.0 + 18.0 * Line.Pull : 0.0;
		At = AtHeight(At, FMath::Max(double(Planet.GroundAt(At)), WaterAt(At)) - Dip);
		Float = Home.InverseTransformPositionNoScale(At);
		// Gone too far from it.
		if (FVector::Dist(At, Here) > 6500.0) Line = FFishing();
		break;
	}
	case EFishing::Landed:
		if (Line.Time < Dt * 1.5)
		{
			++Fish;
			Tell(GearFishName(Catch != INDEX_NONE ? FString(PlanetFauna::GetSpecies(Catch).Name) : FString(), bFresh) + TEXT(" !"));
		}
		Float = Home.InverseTransformPositionNoScale(FMath::Lerp(Home.TransformPositionNoScale(Float), Tip - Up * 95.0, FMath::Min(1.0, Dt * 7.0)));
		break;
	case EFishing::Lost:
		if (Line.Time < Dt * 1.5) Tell(Was > 0.9 ? TEXT("la ligne a cassé") : TEXT("il s’est décroché"));
		break;
	default:
		break;
	}
}

bool UPlanetGearComponent::Gather()
{
	if (Lies == INDEX_NONE || !World.IsValid() || !World->Fauna) return false;
	if (World->Fauna->Gather(GetOwner()->GetActorLocation(), 190.0) == INDEX_NONE) return false;
	Lies = INDEX_NONE;
	++Game;
	return true;
}

bool UPlanetGearComponent::Kindle()
{
	AProceduralPlanet* Planet = World.Get();
	if (!Planet) return false;
	if (FFire* Near = NearFire(260.0))
	{
		if (Wood < 1) { Tell(TEXT("il faut du bois : une hache et un arbre")); return false; }
		--Wood;
		if (Near->Fuel <= 0.0) Near->Age = 0.0;
		Near->Fuel = FMath::Min(Near->Fuel + LogBurns, LogBurns * 12.0);
		return true;
	}
	if (Wood < FireLogs) { Tell(FString::Printf(TEXT("il faut %d bûches pour un feu"), FireLogs)); return false; }
	const FVector Here = GetOwner()->GetActorLocation(), Up = Planet->UpAt(Here);
	const FVector Ahead = FVector::VectorPlaneProject(GetOwner()->GetActorForwardVector(), Up).GetSafeNormal(), Side = FVector::CrossProduct(Up, Ahead);
	const FVector At = Here + Ahead * 135.0;
	const double Ground = Planet->FloorAt(At);
	double Rough = 0.0;
	for (const FVector& Way : { Ahead, -Ahead, Side, -Side }) Rough = FMath::Max(Rough, FMath::Abs(Planet->FloorAt(At + Way * 50.0) - Ground));
	if (!Planet->GetShape().HasAir()) { Tell(TEXT("rien ne brûle sans air")); return false; }
	if (Ground < WaterAt(At) + 3.0) { Tell(TEXT("trop humide ici")); return false; }
	if (Rough > 28.0) { Tell(TEXT("trop en pente ici")); return false; }
	Wood -= FireLogs;
	if (Fires.Num() >= MostFires)
	{
		FFire& Old = Fires[0];
		for (USceneComponent* C : TArray<USceneComponent*>{ Old.Hearth.Get(), Old.Flame.Get(), Old.Light.Get(), Old.Smoke.Get() }) if (C) C->DestroyComponent();
		Fires.RemoveAt(0);
	}
	SetAlight(*Planet, AtHeight(At, Ground), FireLogs * LogBurns);
	return true;
}

void UPlanetGearComponent::Ignite(const FVector& Place, double Seconds)
{
	AProceduralPlanet* Planet = World.Get();
	// Those of the player are not put out for it.
	if (!Planet || !Planet->GetShape().HasAir() || Fires.Num() >= MostFires || Planet->FloorAt(Place) < WaterAt(Place) + 3.0) return;
	FFire& Fire = SetAlight(*Planet, Place, Seconds);
	if (Fire.Hearth.IsValid()) Fire.Hearth->SetVisibility(false);
}

UPlanetGearComponent::FFire& UPlanetGearComponent::SetAlight(AProceduralPlanet& Around, const FVector& Foot, double Fuel)
{
	AProceduralPlanet* Planet = &Around;
	const FTransform Home = Planet->GetActorTransform();
	FFire& Fire = Fires.AddDefaulted_GetRef();
	Fire.Place = Home.InverseTransformPositionNoScale(Foot);
	Fire.Fuel = Fuel;
	const FQuat Upright = FQuat::FindBetweenNormals(FVector::UpVector, Fire.Place.GetSafeNormal());
	UStaticMeshComponent* Hearth = Make(TEXT("SM_GearCampfire"), Planet);
	Hearth->SetRelativeLocationAndRotation(Fire.Place, Upright);
	Fire.Hearth = Hearth;
	UStaticMeshComponent* Flame = Make(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), Planet);
	Flame->SetCastShadow(false);
	Flame->SetRelativeTransform(FTransform(Upright, Fire.Place + Fire.Place.GetSafeNormal() * 62.0, FVector(0.95, 0.95, 1.15)));
	if (UMaterialInterface* Heat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Campfire.M_Campfire")))
	{
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Heat, Flame);
		Flame->SetMaterial(0, Own);
		Fire.Heat = Own;
	}
	Fire.Flame = Flame;
	UPointLightComponent* Light = NewObject<UPointLightComponent>(Planet, NAME_None, RF_Transient);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Planet->GetRootComponent());
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetUseTemperature(true);
	Light->SetTemperature(2100.f);
	Light->SetAttenuationRadius(1600.f);
	Light->SetSourceRadius(14.f);
	Light->SetIntensity(0.f);
	Light->SetRelativeLocation(Fire.Place + Fire.Place.GetSafeNormal() * 55.0);
	Light->RegisterComponent();
	Fire.Light = Light;
	Fire.Smoke = UPlanetDrift::MakeCloud(*Planet);
	return Fire;
}

void UPlanetGearComponent::TendFires(AProceduralPlanet& Planet, float Rain, double Dt)
{
	const FTransform Home = Planet.GetActorTransform();
	const FVector Here = Home.InverseTransformPositionNoScale(GetOwner()->GetActorLocation());
	const double Now = GetWorld()->GetTimeSeconds(), Day = ByDay();
	Planet.Hearths.Reset();
	for (int32 i = Fires.Num() - 1; i >= 0; --i)
	{
		FFire& Fire = Fires[i];
		Fire.Age += Dt;
		Fire.Fuel = Burn(Fire.Fuel, Rain, Dt);
		const double High = Flames(Fire.Fuel, Fire.Age), Away = FVector::Dist(Fire.Place, Here);
		if (!Fire.Hearth.IsValid() || Away > 50000.0)
		{
			for (USceneComponent* C : TArray<USceneComponent*>{ Fire.Hearth.Get(), Fire.Flame.Get(), Fire.Light.Get(), Fire.Smoke.Get() }) if (C) C->DestroyComponent();
			Fires.RemoveAt(i);
			continue;
		}
		if (High > 0.01) Planet.Hearths.Add(FVector4(Fire.Place, High));
		if (Fire.Flame.IsValid()) Fire.Flame->SetVisibility(High > 0.01);
		if (Fire.Heat.IsValid()) Fire.Heat->SetScalarParameterValue(TEXT("Power"), float(High));
		if (Fire.Light.IsValid())
		{
			Fire.Light->SetVisibility(High > 0.01);
			Fire.Light->SetIntensity(float(65.0 * Day * High * Flicker(Now + i * 3.7)));
		}
		if (Fire.Smoke.IsValid())
		{
			PlanetDrift::FLook Look;
			// Wet wood smokes more than it burns.
			Look.Rate = Away < 12000.0 ? float((10.0 + 14.0 * Rain) * (Fire.Fuel > 0.0 ? FMath::Max(High, 0.3) : 0.0)) : 0.f;
			Look.Color = FLinearColor(0.42f, 0.42f, 0.43f, 0.16f);
			Look.Rise = FVector(0.0, 0.0, 120.0);
			Look.Fall = FVector(0.0, 0.0, 6.0);
			Look.Box = FVector(16.0, 16.0, 8.0);
			Look.Small = 26.f;
			Look.Large = 130.f;
			Look.Life = 4.5f;
			Fire.Smoke->SetWorldLocation(Home.TransformPositionNoScale(Fire.Place + Fire.Place.GetSafeNormal() * 95.0));
			UPlanetDrift::Set(Fire.Smoke.Get(), Look, PlanetWaves::Wind(Now) * 0.5);
		}
	}
}

bool UPlanetGearComponent::Palm(int32 Side, FTransform& Out) const
{
	const UPlanetOutfitComponent* Dress = GetOwner()->FindComponentByClass<UPlanetOutfitComponent>();
	const USkeletalMeshComponent* Body = Dress ? Dress->GetBody() : nullptr;
	if (!Body) Body = CastChecked<ACharacter>(GetOwner())->GetMesh();
	const TCHAR* End = Side == 0 ? TEXT("_l") : TEXT("_r");
	const auto Bone = [&](const TCHAR* Name) { return Body->GetSocketLocation(FName(FString(Name) + End)); };
	const FVector Wrist = Bone(TEXT("hand")), Middle = Bone(TEXT("middle_01")), Index = Bone(TEXT("index_01")), Little = Bone(TEXT("pinky_01"));
	const FVector Fingers = (Middle - Wrist).GetSafeNormal(), Thumb = FVector::VectorPlaneProject(Index - Little, Fingers).GetSafeNormal();
	if (Fingers.IsNearlyZero() || Thumb.IsNearlyZero()) return false;
	const FVector Inside = FVector::CrossProduct(Thumb, Fingers) * (Side == 1 ? -1.0 : 1.0);
	Out = FTransform(FRotationMatrix::MakeFromXZ(Thumb, Fingers).ToQuat(), Middle - Fingers * 1.0 + Inside * 3.0);
	return true;
}

void UPlanetGearComponent::PlaceLine(const FVector& From, const FVector& To, double Sag)
{
	if (!Thread)
	{
		Thread = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Thread->SetMobility(EComponentMobility::Movable);
		Thread->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		Thread->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MI_GearThread.MI_GearThread")));
		Thread->SetUsingAbsoluteLocation(true);
		Thread->SetUsingAbsoluteRotation(true);
		Thread->SetUsingAbsoluteScale(true);
		Thread->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Thread->SetCastShadow(false);
		Thread->RegisterComponent();
		TArray<FTransform> Parts;
		Parts.Init(FTransform::Identity, ThreadParts);
		Thread->AddInstances(Parts, false, false);
	}
	Thread->SetWorldLocation(From);
	const FVector Up = World->UpAt(From), Eye = GetWorld()->GetFirstPlayerController()->PlayerCameraManager->GetCameraLocation();
	TArray<FTransform> Parts;
	auto At = [&](double S) { return FMath::Lerp(From, To, S) - Up * (Sag * 4.0 * S * (1.0 - S)); };
	for (int32 i = 0; i < ThreadParts; ++i)
	{
		const FVector A = At(double(i) / ThreadParts), B = At(double(i + 1) / ThreadParts);
		// Never thinner than what a pixel can hold.
		const double Wide = FMath::Max(0.08, FVector::Dist(A, Eye) * 0.00045);
		Parts.Emplace(FQuat::FindBetweenVectors(FVector::UpVector, B - A), (A + B) * 0.5 - From, FVector(Wide / 100.0, Wide / 100.0, FVector::Dist(A, B) / 100.0));
	}
	Thread->BatchUpdateInstancesTransforms(0, Parts, false, false, true);
}

void UPlanetGearComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!World.IsValid()) return;
	static const TCHAR* Assets[] = { nullptr, TEXT("SM_GearAxe"), TEXT("SM_GearBow"), TEXT("SM_GearRod") };
	const bool bTool = bOut && Held != EGear::None;
	if (bTool && !Tools.Contains(int32(Held))) Tools.Add(int32(Held), Make(Assets[int32(Held)]));
	for (const auto& [Kind, Tool] : Tools) if (Tool && Tool->IsVisible() != (bTool && Kind == int32(Held))) Tool->SetVisibility(bTool && Kind == int32(Held));

	FTransform Hands[2];
	const bool bHands[2] = { Palm(0, Hands[0]), Palm(1, Hands[1]) };
	FTransform Place;
	bool bString = false;
	FVector StringEnds[2], Nock;
	if (bTool && bHands[Held == EGear::Bow ? 0 : 1])
	{
		Place = Hands[Held == EGear::Bow ? 0 : 1];
		if (Held == EGear::Axe) Place.AddToTranslation(-Place.GetUnitAxis(EAxis::X) * Grasp(SwingTime));
		if (Held == EGear::Rod)
		{
			// Tip up when one only walks with it.
			const double Rest = 1.0 - Shown.Hold[1];
			Place.SetRotation(Place.GetRotation() * FQuat(FVector::RightVector, FMath::DegreesToRadians(38.0 * Rest)));
		}
		Tools[int32(Held)]->SetWorldLocationAndRotation(Place.GetLocation(), Place.GetRotation());
		if (Held == EGear::Bow)
		{
			bString = true;
			for (int32 i = 0; i < 2; ++i) StringEnds[i] = Place.TransformPosition(FVector(i ? BowTip : -BowTip, 0.0, -BowBack));
			const FVector Still = Place.TransformPosition(FVector(0.0, 0.0, -BowBack));
			Nock = DrawShare > 0.0 && bHands[1] ? FMath::Lerp(Still, Hands[1].GetLocation() + Hands[1].GetUnitAxis(EAxis::Z) * 3.0, FMath::Min(1.0, DrawShare * 8.0)) : Still;
		}
	}

	// The string of the bow and the line of the rod are one thread.
	const bool bLine = bTool && Held == EGear::Rod && Line.Phase != EFishing::Idle;
	if (bLine)
	{
		const FVector Tip = Place.TransformPosition(FVector(RodTip, 0.0, 0.0)), End = World->GetActorTransform().TransformPositionNoScale(Float);
		PlaceLine(Tip, End, Line.Phase == EFishing::Landed ? 0.0 : FVector::Dist(Tip, End) * 0.09 * (1.0 - FMath::Min(1.0, Line.Tension * 2.0)));
	}
	else if (bString)
	{
		// Two straight halves.
		PlaceLine(StringEnds[0], StringEnds[1], 0.0);
		TArray<FTransform> Parts;
		for (int32 i = 0; i < ThreadParts; ++i)
		{
			const bool bFirst = i < ThreadParts / 2;
			const FVector& From = bFirst ? StringEnds[0] : Nock;
			const FVector& To = bFirst ? Nock : StringEnds[1];
			const double A = double(i % (ThreadParts / 2)) / (ThreadParts / 2), B = A + 2.0 / ThreadParts;
			const FVector P = FMath::Lerp(From, To, A), Q = FMath::Lerp(From, To, B);
			Parts.Emplace(FQuat::FindBetweenVectors(FVector::UpVector, Q - P), (P + Q) * 0.5 - StringEnds[0], FVector(0.0028, 0.0028, FVector::Dist(P, Q) / 100.0));
		}
		Thread->BatchUpdateInstancesTransforms(0, Parts, false, false, true);
	}
	if (Thread) Thread->SetVisibility(bLine || bString);

	const bool bNocked = bString && DrawShare > 0.02;
	if (bNocked)
	{
		if (!Nocked) Nocked = Make(TEXT("SM_GearArrow"));
		Nocked->SetWorldLocationAndRotation(Nock, (Place.GetLocation() + Place.GetUnitAxis(EAxis::X) * 3.0 - Nock).ToOrientationQuat());
	}
	if (Nocked) Nocked->SetVisibility(bNocked);

	const bool bAfloat = bLine && Line.Phase != EFishing::Landed && Line.Phase != EFishing::Lost;
	if (bAfloat && !Bobber) Bobber = Make(TEXT("SM_GearFloat"));
	if (Bobber)
	{
		Bobber->SetVisibility(bAfloat);
		if (bAfloat) Bobber->SetWorldLocation(World->GetActorTransform().TransformPositionNoScale(Float));
	}
	const bool bCaught = bLine && Line.Phase == EFishing::Landed && Catch != INDEX_NONE;
	if (bCaught)
	{
		const FString Name = TEXT("Fauna/") + PlanetFaunaModel::AssetName(Catch);
		if (!Caught) Caught = Make(TEXT("SM_GearFloat"));
		const FString Path = TEXT("/Game/ProceduralPlanet/Explorer/") + Name + TEXT(".") + PlanetFaunaModel::AssetName(Catch);
		Caught->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Path));
		const double Size = bFresh ? 38.0 : PlanetFauna::GetSpecies(Catch).SizeCm;
		const FVector At = World->GetActorTransform().TransformPositionNoScale(Float), Up = World->UpAt(At);
		// Hangs by the mouth, and wriggles.
		const FQuat Hung = FQuat(FVector::UpVector, 0.35 * FMath::Sin(Line.Time * 9.0) * FMath::Exp(-Line.Time)) * FRotationMatrix::MakeFromX(Up).ToQuat();
		Caught->SetWorldTransform(FTransform(Hung, At - Up * (Size * 0.5), FVector(Size / 100.0)));
	}
	if (Caught) Caught->SetVisibility(bCaught);

	// The torch: in the free hand, else clipped on the chest.
	const bool bLit = bLamp && bOut;
	if (bLit && !Torch)
	{
		Torch = Make(TEXT("SM_GearTorch"));
		Beam = NewObject<USpotLightComponent>(GetOwner(), NAME_None, RF_Transient);
		Beam->SetMobility(EComponentMobility::Movable);
		Beam->SetUsingAbsoluteLocation(true);
		Beam->SetUsingAbsoluteRotation(true);
		Beam->SetIntensityUnits(ELightUnits::Candelas);
		Beam->SetIntensity(2600.f);
		Beam->SetOuterConeAngle(38.f);
		Beam->SetInnerConeAngle(7.f);
		Beam->SetAttenuationRadius(7000.f);
		Beam->SetSourceRadius(2.f);
		Beam->SetUseTemperature(true);
		Beam->SetTemperature(5200.f);
		Beam->RegisterComponent();
	}
	if (!Torch) return;
	Torch->SetVisibility(bLit);
	Beam->SetVisibility(bLit);
	if (!bLit) return;
	Beam->SetIntensity(float(2600.0 * ByDay()));
	const USkeletalMeshComponent* Mesh = CastChecked<ACharacter>(GetOwner())->GetMesh();
	const FVector Up = World->UpAt(Mesh->GetComponentLocation()), Ahead = GetOwner()->GetActorForwardVector();
	const FVector Where = bLampInHand && bHands[0] ? Hands[0].GetLocation() : Mesh->GetSocketLocation(TEXT("spine_05")) + Ahead * 17.0 - FVector::CrossProduct(Up, Ahead) * 11.0 + Up * 2.0;
	const FQuat Way = BeamWay.ToOrientationQuat();
	Torch->SetWorldLocationAndRotation(Where, Way);
	Beam->SetWorldLocationAndRotation(Where + BeamWay * 14.0, Way);
}

void UPlanetGearComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	Flying.Reset();
	Fires.Reset();
	Super::EndPlay(Reason);
}
