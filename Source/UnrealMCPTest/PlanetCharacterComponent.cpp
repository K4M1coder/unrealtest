#include "PlanetCharacterComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "PlanetSystemView.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "PlanetHair.h"
#include "PlanetPoseTrace.h"
#include "PlanetOutfitView.h"
#include "PlanetView.h"
#include "PlanetAmbience.h"
#include "PlanetMotes.h"
#include "PlanetSettings.h"
#include "PlanetFalling.h"
#include "PlanetSitesView.h"
#include "PlanetCurl.h"
#include "PlanetGiants.h"
#include "PlanetDash.h"
#include "PlanetDashView.h"
#include "PlanetDrift.h"
#include "PlanetSky.h"
#include "PlanetExposure.h"
#include "PlanetReentry.h"
#include "PlanetReadout.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "PlanetWaves.h"
#include "PlanetSurge.h"
#include "PlanetStorm.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "ProceduralPlanet.h"
#include "PlanetCockpitView.h"
#include "PlanetCraft.h"
#include "PlanetKeys.h"
#include "PlanetActions.h"
#include "PlanetSticks.h"
#include "PlanetQuality.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "PlanetMoves.h"
#include "Components/PostProcessComponent.h"
#include "Animation/AnimInstance.h"
#include "PlanetSwimPose.h"
#include "PlanetGearView.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "ChaosVehicleWheel.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

UPlanetCharacterComponent::UPlanetCharacterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

ACharacter* UPlanetCharacterComponent::GetCharacter() const { return Cast<ACharacter>(GetOwner()); }

APlayerController* UPlanetCharacterComponent::GetPlayer() const { return GetWorld()->GetFirstPlayerController(); }

static TAutoConsoleVariable<int32> CVarInfo(TEXT("planet.Info"), 0, TEXT("1 shows the information panel (key I)."));
static TAutoConsoleVariable<int32> CVarWeather(TEXT("planet.Weather"), -1, TEXT("-1 weather of the planet, 0 clear, 1 rain, 2 snow, 3 fog, 4 storm, 5 snowstorm."));

static TAutoConsoleVariable<int32> CVarCaustics(TEXT("planet.Caustics"), 1, TEXT("1: the waves gather the sun into a moving net on the sea bed and into shafts of light."));
static TAutoConsoleVariable<int32> CVarMotes(TEXT("planet.Motes"), 1, TEXT("Airborne specks: pollen, leaves, snow."));

static TAutoConsoleVariable<int32> CVarHairSimulation(TEXT("planet.HairSimulation"), 1,
	TEXT("1: the long hair is simulated (about 2 ms a frame). 0: it keeps its rest shape."));

void UPlanetCharacterComponent::BeginPlay()
{
	Super::BeginPlay();
	// Footprint decals are meant for the ground, not for the walker.
	if (ACharacter* Owner = GetCharacter()) Owner->GetMesh()->SetReceivesDecals(false);
	Pass.Load();
	FootInput = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Sandbox.IMC_Sandbox"));
	ACharacter* Character = GetCharacter();
	if (!Character || !Planet) return;

	// Arms, head and legs of the swim, over the character's own blueprint.
	if (UClass* SwimPose = LoadClass<UAnimInstance>(nullptr,
		TEXT("/Game/ProceduralPlanet/Explorer/ABP_PlanetSwimPose.ABP_PlanetSwimPose_C")))
	{
		Character->GetMesh()->SetOverridePostProcessAnimBP(SwimPose);
	}

	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	Move->AddTickPrerequisiteComponent(this);
	// The character blueprint rewrites the movement settings from this component every frame: run after it,
	// so what the swim and the slide set is what the movement reads. Found by name, no asset referenced.
	for (UActorComponent* Part : Character->GetComponents())
	{
		if (Part && Part->GetClass()->GetName() == TEXT("AC_PreCMCTick_C")) AddTickPrerequisiteComponent(Part);
	}
	DefaultFriction = Move->GroundFriction;
	DefaultBraking = Move->BrakingDecelerationWalking;

	OrbitCamera = NewObject<UCameraComponent>(Character, TEXT("PlanetOrbitCamera"));
	OrbitCamera->SetupAttachment(Character->GetRootComponent());
	OrbitCamera->SetUsingAbsoluteLocation(true);
	OrbitCamera->SetUsingAbsoluteRotation(true);
	OrbitCamera->bAutoActivate = false;
	OrbitCamera->RegisterComponent();

	// Enough air control to steer a jump without losing its momentum.
	Move->AirControl = 0.35f;
	DefaultGravity = Move->GravityScale;

	Underwater = NewObject<UPostProcessComponent>(Character, TEXT("PlanetUnderwater"));
	Underwater->SetupAttachment(Character->GetRootComponent());
	Underwater->bUnbound = true;
	Underwater->BlendWeight = 0.f;
	Underwater->Priority = 10.f;
	FPostProcessSettings& Look = Underwater->Settings;
	// The water takes the light along the way to the eye and with depth: no flat tint, no blur.
	if (UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetUnderwater.M_PlanetUnderwater")))
	{
		WaterView = UMaterialInstanceDynamic::Create(Water, this);
		Look.AddBlendable(WaterView, 1.f);
	}
	Look.bOverride_AutoExposureBias = true;   // water absorbs light: open the iris
	Look.AutoExposureBias = 0.8f;
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = 0.6f;
	Underwater->RegisterComponent();

	Outfit = NewObject<UPlanetOutfitComponent>(Character, TEXT("PlanetOutfit"));
	Outfit->RegisterComponent();
	Gear = NewObject<UPlanetGearComponent>(Character, TEXT("PlanetGear"));
	Gear->RegisterComponent();

	Hud.Create(GetWorld());
	Hud.HideWhile([this]() { return Menu.IsOpen(); });
}

void UPlanetCharacterComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	Menu.Close();
	Map.Close();
	Hud.Destroy(GetWorld());
	Super::EndPlay(Reason);
}

static FAutoConsoleCommandWithWorldAndArgs PlanetMenuPlay(TEXT("planet.MenuPlay"),
	TEXT("Presses the launch menu's play button with the given seed."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UPlanetCharacterComponent* Character = Pawn ? Pawn->FindComponentByClass<UPlanetCharacterComponent>() : nullptr;
		if (Character) Character->SubmitMenu(Args.Num() ? Args[0] : FString());
	}));

static FAutoConsoleCommandWithWorldAndArgs PlanetMenuPage(TEXT("planet.MenuPage"),
	TEXT("Shows a page of the menu: main, pause, world, picture (or options), display, sound, controls, keys."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UPlanetCharacterComponent* Character = Pawn ? Pawn->FindComponentByClass<UPlanetCharacterComponent>() : nullptr;
		if (Character) Character->ShowMenu(FPlanetMenu::PageNamed(Args.Num() ? Args[0] : TEXT("pause")));
	}));

static FAutoConsoleCommand PlanetSetting(TEXT("planet.Setting"), TEXT("Chooses a setting of the menu by its key and its value, and says what it is now: planet.Setting Volume 50"),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		const PlanetSettings::FSetting* Found = Args.Num() ? PlanetSettings::Find(*Args[0]) : nullptr;
		if (!Found) return;
		// The value may hold spaces: the name of a card.
		if (Args.Num() > 1) PlanetSettings::Choose(*Found, FString::Join(TArrayView<const FString>(Args).RightChop(1), TEXT(" ")));
		UE_LOG(LogTemp, Display, TEXT("Planet setting %s = %s"), Found->Key, *Found->Get());
	}));

static FAutoConsoleCommand PlanetPressKey(TEXT("planet.PressKey"), TEXT("Presses a key on the page of the menu, as a player would: Down, Enter, Gamepad_DPad_Down..."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		const FKey Key(*(Args.Num() ? Args[0] : FString()));
		if (!Key.IsValid() || !FSlateApplication::IsInitialized()) return;
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}));

static FAutoConsoleCommandWithWorldAndArgs PlanetVisit(TEXT("planet.Visit"),
	TEXT("Goes to a place: water:fall-view, water:fall, water:source, water:torrent, water:tarn, or a biome name."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		UPlanetCharacterComponent* Character = Pawn ? Pawn->FindComponentByClass<UPlanetCharacterComponent>() : nullptr;
		if (Character && Args.Num()) Character->Visit(Args[0]);
	}));

void UPlanetCharacterComponent::Visit(const FString& Place)
{
	if (!Planet) return;
	const FVector Direction = Planet->FindBiome(Place);
	if (Direction.IsZero())
	{
		UE_LOG(LogTemp, Warning, TEXT("planet.Visit: nothing called %s here"), *Place);
		return;
	}
	if (Action == EPlanetAction::Driving) ExitVehicle();
	TeleportToDirection(Direction);

	// Turn to the waterfall.
	const FPlanetFall* Fall = Place.StartsWith(TEXT("water:fall")) ? Planet->GetShape().LandingFall() : nullptr;
	ACharacter* Character = GetCharacter();
	APlayerController* PC = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
	if (!Fall || !PC) return;
	const FVector Middle = Planet->GetActorTransform().TransformPositionNoScale(
		Fall->Dir * (Planet->Radius + 0.5 * (Fall->Top + Fall->Bottom)));
	PC->SetControlRotation((Middle - Character->GetActorLocation()).Rotation());
}

void UPlanetCharacterComponent::NewPlanet(int32 Seed, int32 RadiusKm)
{
	SetOrbitView(false);
	if (Action == EPlanetAction::Driving) ExitVehicle();
	Planet->Seed = Seed;
	Planet->Radius = RadiusKm > 0 ? float(RadiusKm * 100000.0) : Planet->GetHomeRadius();
	// In play, Regenerate sets the player down on the new ground and parks the vehicles next to them.
	Planet->Regenerate();
}

void UPlanetCharacterComponent::ShowMenu(EPlanetPage Page)
{
	OpenMenu(GetPlayer(), Page == EPlanetPage::Main ? EPlanetPage::Main : EPlanetPage::Pause);
	Menu.Show(Page);
}

void UPlanetCharacterComponent::OpenMenu(APlayerController* PC, EPlanetPage Home)
{
	if (!Planet) return;
	Menu.Open(PC, Home, Planet->GetHomeSeed(), FMath::RoundToInt32(Planet->GetHomeRadius() / 100000.f), [Weak = TWeakObjectPtr<UPlanetCharacterComponent>(this)](int32 Seed, int32 Km)
	{
		UPlanetCharacterComponent* Self = Weak.Get();
		if (Self && Self->Planet && (Seed != Self->Planet->GetHomeSeed() || Km != FMath::RoundToInt32(Self->Planet->GetHomeRadius() / 100000.f))) Self->NewPlanet(Seed, Km);
	});
}

void UPlanetCharacterComponent::MarkPlace(FVector Direction, const FString& Name)
{
	Goal = PlanetMap::FPoint{ PlanetMap::EPoint::Camp, Direction.GetSafeNormal(), Name };
	GoalWorld = Planet ? Planet->GetShape().Seed : 0;
}

void UPlanetCharacterComponent::ShowMap(bool bShow, float WidthKm)
{
	using PlanetMap::EPoint;
	APlayerController* PC = GetPlayer();
	if (!bShow || !PC || !Planet)
	{
		Map.Close();
		return;
	}
	if (WidthKm > 0.f) Map.Show(WidthKm);
	const FPlanetShape& Shape = Planet->GetShape();
	const APawn* Me = PC->GetPawn() ? PC->GetPawn() : GetCharacter();
	const FTransform Home = Planet->GetActorTransform();
	TArray<PlanetMap::FPoint> Points;
	if (!Shape.IsDry()) Points.Add({ EPoint::Start, Shape.FindSpawnDirection(), PlanetMap::NameOf(EPoint::Start) });
	for (APawn* Machine : Planet->GetVehiclePawns())
	{
		if (!Machine || Machine == Me) continue;
		const APlanetCraft* Craft = Cast<APlanetCraft>(Machine);
		static const TMap<EPlanetCraftKind, const TCHAR*> Names = { { EPlanetCraftKind::Boat, TEXT("Bateau") }, { EPlanetCraftKind::Plane, TEXT("Avion") }, { EPlanetCraftKind::Hybrid, TEXT("Vaisseau") },
			{ EPlanetCraftKind::Bicycle, TEXT("Vélo") }, { EPlanetCraftKind::Motorbike, TEXT("Moto") }, { EPlanetCraftKind::Car, TEXT("Voiture") }, { EPlanetCraftKind::Helicopter, TEXT("Hélicoptère") }, { EPlanetCraftKind::Submarine, TEXT("Sous-marin") } };
		const TCHAR* const* Known = Craft ? Names.Find(Craft->Kind) : nullptr;
		Points.Add({ EPoint::Vehicle, Planet->DirectionAt(Machine->GetActorLocation()), Known ? *Known : TEXT("Voiture") });
	}
	if (Gear) for (const FVector& Fire : Gear->GetFires()) Points.Add({ EPoint::Fire, Fire.GetSafeNormal(), PlanetMap::NameOf(EPoint::Fire) });
	if (Shape.Hydrology) for (const FPlanetFall& Fall : Shape.Hydrology->Falls) Points.Add({ EPoint::Fall, Fall.Dir, PlanetMap::NameOf(EPoint::Fall) });
	for (int32 i = 0; i < Shape.VolcanoCount && Shape.Volcanoes.IsValidIndex(i); ++i) Points.Add({ EPoint::Volcano, Shape.Volcanoes[i].GetSafeNormal(), PlanetMap::NameOf(EPoint::Volcano) });
	const FVector Here = Planet->DirectionAt(Me->GetActorLocation());
	Map.Open(PC, *Planet, Here, Home.InverseTransformVectorNoScale(PC->GetControlRotation().Vector()), Points, Goal,
		[Weak = TWeakObjectPtr<UPlanetCharacterComponent>(this)](const TOptional<PlanetMap::FPoint>& Mark)
	{
		if (!Weak.IsValid() || !Weak->Planet) return;
		Weak->Goal = Mark;
		Weak->GoalWorld = Weak->Planet->GetShape().Seed;
	});
}

void UPlanetCharacterComponent::Respawn()
{
	if (!Planet) return;
	if (Action == EPlanetAction::Driving) ExitVehicle();
	TeleportToDirection(Planet->GetShape().FindSpawnDirection());
}

void UPlanetCharacterComponent::TeleportToDirection(FVector Direction)
{
	ACharacter* Character = GetCharacter();
	if (!Character || !Planet || !Direction.Normalize()) return;
	if (Action == EPlanetAction::Ragdoll) ToggleRagdoll();
	if (Action == EPlanetAction::Slide) EndSlide();
	LeaveParachute(false);
	StopAction();
	Action = EPlanetAction::None;

	// Bring the destination under the world vertical first, so gravity is right on arrival.
	Planet->Recenter(Planet->SurfacePoint(Direction));
	Planet->BuildNow(Direction);

	const double HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Location = Planet->SurfacePoint(Direction, float(HalfHeight + 40.0));
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	Move->StopMovementImmediately();
	Character->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	Move->SetMovementMode(MOVE_Falling);
	FallSpeed = 0.0;
}

void UPlanetCharacterComponent::CallEvent(FName Name) const
{
	// The character's own Blueprint events: called by name so no asset is referenced from code.
	if (UFunction* Function = GetOwner()->FindFunction(Name))
	{
		TArray<uint8> Params;
		Params.SetNumZeroed(Function->ParmsSize);
		GetOwner()->ProcessEvent(Function, Params.GetData());
	}
}

void UPlanetCharacterComponent::PlayAction(UAnimSequenceBase* Animation, float Rate, float BlendIn)
{
	ACharacter* Character = GetCharacter();
	UAnimInstance* Anim = Character ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (!Anim || !Animation) return;
	ActionMontage = Anim->PlaySlotAnimationAsDynamicMontage(Animation, TEXT("DefaultSlot"), BlendIn, 0.25f, Rate, 1000);
}

void UPlanetCharacterComponent::StopAction(float BlendOut)
{
	ACharacter* Character = GetCharacter();
	UAnimInstance* Anim = Character ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (Anim && ActionMontage) Anim->Montage_Stop(BlendOut, ActionMontage);
	ActionMontage = nullptr;
}

void UPlanetCharacterComponent::RestoreBody()
{
	if (!BodyCollision) return;
	GetCharacter()->GetMesh()->SetCollisionEnabled(*BodyCollision);
	BodyCollision.Reset();
}

namespace
{
	/** A camera of its own where the view is now, for a body that rolls (C12). */
	ACameraActor* HoldView(APlayerController* PC)
	{
		APlayerCameraManager* Manager = PC ? PC->PlayerCameraManager.Get() : nullptr;
		if (!Manager) return nullptr;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACameraActor* Still = PC->GetWorld()->SpawnActor<ACameraActor>(Manager->GetCameraLocation(), Manager->GetCameraRotation(), Params);
		if (!Still) return nullptr;
		Still->GetCameraComponent()->SetFieldOfView(Manager->GetFOVAngle());
		Still->GetCameraComponent()->SetConstraintAspectRatio(false);
		PC->SetViewTarget(Still);
		return Still;
	}
}

void UPlanetCharacterComponent::ToggleRagdoll()
{
	if (Action == EPlanetAction::Driving) return;
	LeaveParachute(true);
	RestoreBody();
	if (Action == EPlanetAction::Ragdoll)
	{
		CallEvent(TEXT("Ragdoll_End"));
		StandUp();
		Action = EPlanetAction::None;
	}
	else
	{
		if (Action == EPlanetAction::Slide) EndSlide();
		StopAction(0.05f);
		CallEvent(TEXT("Ragdoll_Start"));
		// The body rolls on its own; the capsule and the camera go after it (UpdateRagdoll).
		GetCharacter()->GetMesh()->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Action = EPlanetAction::Ragdoll;
		// Its own view, that keeps the body in the picture: the one on the capsule looks over it.
		FallView = bOrbit ? nullptr : HoldView(Cast<APlayerController>(GetCharacter()->GetController()));
		if (FallView)
		{
			FallEye = FallView->GetActorLocation() - GetCharacter()->GetActorLocation();
		}
	}
	ActionTime = 0.0;
}

void UPlanetCharacterComponent::ThrowOut(const FVector& Velocity)
{
	if (Action != EPlanetAction::Driving) return;
	ExitVehicle();
	Glide = decltype(Glide)();
	ToggleRagdoll();
	if (Action != EPlanetAction::Ragdoll) return;
	// Never downwards, nor so fast that a frame carries it past the skin of the ground.
	const FVector Up = Planet->UpAt(GetCharacter()->GetActorLocation());
	const FVector Along = FVector::VectorPlaneProject(Velocity, Up);
	GetCharacter()->GetMesh()->SetAllPhysicsLinearVelocity((Along + Up * FMath::Max(0.0, FVector::DotProduct(Velocity, Up))).GetClampedToMaxSize(2000.0));
}

void UPlanetCharacterComponent::UpdateRagdoll()
{
	ACharacter* Character = GetCharacter();
	if (Character->GetMesh()->GetAttachParent()) return;
	const FVector Hips = Character->GetMesh()->GetBoneLocation(TEXT("pelvis"));
	if (const double Under = Hips.ContainsNaN() ? 0.0 : Planet->FloorAt(Hips) - Planet->AltitudeAt(Hips); Under > 60.0)
	{
		// The ground has no thickness: a body gone through it is laid back on it.
		const FVector Up = Planet->UpAt(Hips);
		Character->GetMesh()->SetAllPhysicsPosition(Hips + Up * (Under + 40.0));
		Character->GetMesh()->SetAllPhysicsLinearVelocity(FVector::ZeroVector);
		return;
	}
	if (!Hips.ContainsNaN()) Character->SetActorLocation(Hips, false, nullptr, ETeleportType::TeleportPhysics);
	// The view leans down to the body, then is the player's again.
	APlayerController* PC = Cast<APlayerController>(Character->GetController());
	if (!PC || !FallView) return;
	const double Dt = GetWorld()->GetDeltaSeconds();
	FRotator View = PC->GetControlRotation().GetNormalized();
	if (ActionTime < 1.2) View.Pitch = FMath::Min(View.Pitch, FMath::FInterpTo(View.Pitch, -25.0, Dt, 4.0));
	PC->SetControlRotation(View);
	// Told from the hips, so neither a fast roll nor the planet turning underneath leaves the view behind.
	const FVector At = Character->GetActorLocation();
	FallEye = FMath::VInterpTo(FallEye, View.Vector() * -320.0 + FVector(0.0, 0.0, 25.0), Dt, 6.0);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PlanetFallView), false, Character);
	const FVector From = At + FVector(0.0, 0.0, 25.0);
	const bool bHit = GetWorld()->SweepSingleByChannel(Hit, From, At + FallEye, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(14.f), Params);
	FallView->SetActorLocationAndRotation(bHit && !Hit.bStartPenetrating ? Hit.Location : At + FallEye, (From - At - FallEye).Rotation());
}

void UPlanetCharacterComponent::StandUp()
{
	ACharacter* Character = GetCharacter();
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
	// Over the ground where the body came to rest, not where it fell.
	const FVector Hips = Character->GetActorLocation();
	const double Half = Capsule->GetScaledCapsuleHalfHeight();
	const double Feet = Planet->AltitudeAt(Hips) - Half, Floor = Planet->FloorAt(Hips);
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PlanetStand), false, Character);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Hips + FVector::UpVector * 60.0, Hips - FVector::UpVector * 200.0, ECC_Pawn, Params))
	{
		Character->SetActorLocation(Hit.ImpactPoint + FVector::UpVector * (Half + 3.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	else if (Feet < Floor)
	{
		Character->SetActorLocation(Hips + FVector::UpVector * (Floor - Feet + 3.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	// The engine lets a simulated body loose and never takes it back.
	Mesh->AttachToComponent(Capsule, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Mesh->SetRelativeLocationAndRotation(Character->GetBaseTranslationOffset(), Character->GetBaseRotationOffset(), false, nullptr, ETeleportType::ResetPhysics);
	Character->GetCharacterMovement()->StopMovementImmediately();
	// The graph kept following the body while it lay there (its root offset, the feet): start it afresh, upright, and the hair with it.
	ActionMontage = nullptr;
	Mesh->InitAnim(true);
	if (Hair.IsValid()) Hair->ResetSimulation();
	if (!FallView) return;
	if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
	{
		if (UPlanetSmoothView* View = UPlanetSmoothView::Of(PC)) View->Ease(0.6);
		PC->SetViewTarget(Character);
	}
	FallView->Destroy();
	FallView = nullptr;
}

bool UPlanetCharacterComponent::StartSlide()
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move || Action != EPlanetAction::None || !Move->IsMovingOnGround() || Move->Velocity.Size2D() < 420.0) return false;

	Action = EPlanetAction::Slide;
	ActionTime = 0.0;
	// The trail is painted on the ground, not on the trousers that lie in it.
	Character->ForEachComponent<UPrimitiveComponent>(true, [](UPrimitiveComponent* Part) { Part->SetReceivesDecals(false); });
	Move->GroundFriction = 0.15f;
	Move->BrakingDecelerationWalking = 220.f;
	Move->Velocity += Move->Velocity.GetSafeNormal2D() * 180.0;
	Character->Crouch();
	PlayAction(Planet->SlideAnimation, 1.f, 0.15f);
	return true;
}

void UPlanetCharacterComponent::EndSlide()
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	Move->GroundFriction = DefaultFriction;
	Move->BrakingDecelerationWalking = DefaultBraking;
	StopAction();
	Action = EPlanetAction::None;
}

void UPlanetCharacterComponent::UpdateSlide(const FPlanetIntent& In, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	ActionTime += Dt;
	// The character graph may rewrite these every frame.
	Move->GroundFriction = 0.15f;
	Move->BrakingDecelerationWalking = 220.f;
	Character->ConsumeMovementInputVector();

	const FRotationMatrix Heading(FRotator(0.0, Character->GetControlRotation().Yaw, 0.0));
	const FVector Wish = Heading.GetUnitAxis(EAxis::X) * In.Move.X + Heading.GetUnitAxis(EAxis::Y) * In.Move.Y;
	const FVector Floor = Move->CurrentFloor.bBlockingHit ? FVector(Move->CurrentFloor.HitResult.ImpactNormal) : FVector::UpVector;
	if (Move->IsMovingOnGround()) Move->Velocity = PlanetMoves::SlideStep(Move->Velocity, Floor, Wish, Dt);

	if (In.bJumpPressed && ActionTime > 0.1)
	{
		// Slide-hop: the horizontal momentum survives the jump.
		const FVector Momentum = Move->Velocity;
		EndSlide();
		Character->UnCrouch();
		Move->Velocity = FVector(Momentum.X, Momentum.Y, Move->JumpZVelocity);
		Move->SetMovementMode(MOVE_Falling);
		return;
	}
	if (ActionTime > 0.35 && (Move->Velocity.Size2D() < PlanetMoves::SlideExitSpeed || !Move->IsMovingOnGround() || ActionTime > 6.0))
	{
		EndSlide();
		Character->UnCrouch();
	}
}

void UPlanetCharacterComponent::UpdateSwim(const FPlanetIntent& In, const APlayerController* PC, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector Location = Character->GetActorLocation();
	const double HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	// Heights are relative to the moving sea surface, so the swimmer rides the swell.
	const double Sea = Planet->SeaHeightAt(Location);
	const double Feet = Planet->AltitudeAt(Location) - HalfHeight - Sea;
	const double Rise = Ride.Step(Sea, Dt);
	// Both counted from the local water, sea or mountain lake.
	const double Ground = Planet->GroundAt(Location) - Planet->WaterLevelAt(Location);
	constexpr double Draft = PlanetMoves::SwimDraft;

	if (Action != EPlanetAction::Swim)
	{
		Breath = PlanetMoves::Breathe(Breath, false, Dt);
		bUnderwater = false;
		LastCarried = FVector::ZeroVector;
		// Whoever falls in comes back up.
		bWentDown = false;
		if (Action == EPlanetAction::Ragdoll || Ground > -Draft - 20.0 || Feet > -Draft) return;
		if (Action == EPlanetAction::Slide) EndSlide();
		StopAction();
		Action = EPlanetAction::Swim;
		Character->UnCrouch();
		Move->SetMovementMode(MOVE_Flying);
		PlayAction(Planet->SwimIdleAnimation, 1.f, 0.4f);
		ActionTime = 0.0;
		return;
	}

	const bool bHeadUnder = PlanetMoves::HeadUnder(Feet);
	if ((Ground > -Draft + 10.0 && !bHeadUnder) || Feet > 30.0)
	{
		StopAction(0.4f);
		Action = EPlanetAction::None;
		bUnderwater = false;
		Move->SetMovementMode(MOVE_Falling);
		return;
	}

	const FVector Up = Planet->UpAt(Location);
	const FRotator View = PC->GetControlRotation();
	const FVector Look = View.Vector();
	const FVector Forward = FVector::VectorPlaneProject(Look, Up).GetSafeNormal();
	const FVector Right = FVector::CrossProduct(Up, Forward);
	const double Speed = In.bBoost ? 420.0 : 260.0;
	// The sea carries the swimmer along.
	Character->AddActorWorldOffset(Planet->CurrentAt(Location) * Dt, true);
	// Just below the surface the body floats back up; only a real dive stays under.
	// Only who asked for it is diving: a body a wave went over comes back up by itself.
	if (In.Lift < 0.0 || (In.Move.X > 0.0 && FVector::DotProduct(Look, Up) < -0.5)) bWentDown = true;
	else if (!bHeadUnder) bWentDown = false;
	const bool bDiving = bWentDown && (Feet < -Draft - 150.0 || In.Lift < 0.0 || In.Move.X > 0.0);
	Breath = PlanetMoves::Breathe(Breath, bHeadUnder, Dt);
	bUnderwater = bHeadUnder;

	FVector Wish;
	if (bDiving)
	{
		// Three dimensional: forward follows the view. Out of air, the body rises on its own.
		const double Lift = Breath <= 0.0 ? 1.0 : In.Lift;
		Wish = (Look * In.Move.X + Right * In.Move.Y + Up * Lift).GetClampedToMaxSize(1.0) * Speed;
		if (Breath <= 0.0) Wish += Up * 200.0;
		else if (Wish.IsNearlyZero()) Wish = Up * 25.0;
		// Do not dive into the sea bed.
		if (Feet < Ground + 20.0) Wish += Up * FMath::Max(0.0, -FVector::DotProduct(Wish, Up) + 60.0);
	}
	else
	{
		const double Float = PlanetMoves::FloatDraft(FVector::VectorPlaneProject(Move->Velocity, Up).Size() > 60.0);
		const double Bob = FMath::Sin(GetWorld()->GetTimeSeconds() * 2.2) * 4.0;
		Wish = (Forward * In.Move.X + Right * In.Move.Y).GetClampedToMaxSize(1.0) * Speed
			+ Up * FMath::Clamp((-Float + Bob - Feet) * 4.0, -250.0, 300.0);
	}
	// The water carries the body up and down; a few metres below, much less.
	const FVector Carried = Up * (Rise * FMath::Clamp(1.0 + (Feet + Draft) / 1200.0, 0.0, 1.0));

	Character->ConsumeMovementInputVector();
	Move->SetMovementMode(MOVE_Flying);
	Move->MaxFlySpeed = 600.f + float(FMath::Abs(Rise));
	Move->BrakingDecelerationFlying = 0.f;
	Move->Velocity = FMath::VInterpTo(Move->Velocity - LastCarried, Wish, Dt, 3.f) + Carried;
	LastCarried = Carried;

	// What the body should do, from its speed through the water, its turn and the swell under it.
	const FVector Heading = Character->GetActorForwardVector();
	const FVector Across = Character->GetActorRightVector();
	PlanetSwim::FInput Water;
	Water.Velocity = Move->Velocity - Carried;
	Water.Up = Up;
	Water.bHeadUnder = bHeadUnder;
	Water.LookYaw = FMath::FindDeltaAngleDegrees(0.0, FMath::RadiansToDegrees(FMath::Atan2(
		FVector::DotProduct(Forward, Across), FVector::DotProduct(Forward, Heading))));
	// Above or below the line of the body, which the dive and the swell have already tipped.
	Water.LookPitch = FMath::RadiansToDegrees(FMath::Asin(FVector::DotProduct(Look, Up))) - Stroke.Pitch - Stroke.SurfacePitch;
	Water.SlopeForward = (Planet->SeaHeightAt(Location + Heading * 100.0) - Planet->SeaHeightAt(Location - Heading * 100.0)) / 200.0;
	Water.SlopeRight = (Planet->SeaHeightAt(Location + Across * 100.0) - Planet->SeaHeightAt(Location - Across * 100.0)) / 200.0;
	if (Dt > 0.f)
	{
		const double Turned = FMath::Atan2(FVector::DotProduct(FVector::CrossProduct(StrokeHeading, Heading), Up),
			FVector::DotProduct(StrokeHeading, Heading));
		Water.TurnRate = FMath::RadiansToDegrees(Turned) / Dt;
	}
	StrokeHeading = Heading;
	Stroke = PlanetSwim::Step(Stroke, Water, Dt);
	const bool bStroking = Stroke.bStroking;
	// The body follows its own speed, not the view: only the head looks around.
	PlanetSwim::ReleaseFromView(*Move);
	Character->SetActorRotation(PlanetSwim::Facing(Character->GetActorRotation(), Move->Velocity, Up, Dt));
	// Switch between treading water and stroking.
	const double Wanted = bStroking ? 1.0 : 0.0;
	if (Wanted != ActionTime)
	{
		ActionTime = Wanted;
		StopAction(0.4f);
		PlayAction(bStroking ? Planet->SwimAnimation : Planet->SwimIdleAnimation, 1.f, 0.4f);
	}
	UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance();
	if (bStroking && Anim && ActionMontage && Planet->SwimAnimation)
	{
		Anim->Montage_SetPlayRate(ActionMontage,
			float(PlanetSwim::PlayRate(Water.Velocity.Size(), Planet->SwimAnimation->GetPlayLength())));
	}
}

void UPlanetCharacterComponent::PoseSwimmer(float Dt)
{
	ACharacter* Character = GetCharacter();
	if (UPlanetSwimPose* Layer = Cast<UPlanetSwimPose>(Character->GetMesh()->GetPostProcessInstance()))
	{
		// One frame behind the step below, which a lag like this does not show.
		Layer->State = Action == EPlanetAction::Ragdoll ? PlanetSwim::FState() : Stroke;
		Layer->Rider = RiderPose;
		Layer->Upright = Upright;
		if (Gear) Layer->Gear = Gear->Pose;
	}
	if (Action != EPlanetAction::Swim)
	{
		if (!bTilted || Action == EPlanetAction::Ragdoll) return;
		PlanetSwim::FInput Dry;
		Dry.bInWater = false;
		Stroke = PlanetSwim::Step(Stroke, Dry, Dt);
		bTilted = FMath::Abs(Stroke.Pitch) + FMath::Abs(Stroke.Roll) + FMath::Abs(Stroke.SurfacePitch)
			+ FMath::Abs(Stroke.SurfaceRoll) + FMath::Abs(Stroke.LookYaw) + FMath::Abs(Stroke.LookPitch)
			+ FMath::Abs(Stroke.LegSwing) + Stroke.Gait * PlanetSwim::MaxStrokeRoll + Stroke.Wet * 30.0 > 0.5;
		if (!bTilted) Stroke = PlanetSwim::FState();
	}
	else
	{
		bTilted = true;
	}
	const FTransform Base(Character->GetBaseRotationOffset(), Character->GetBaseTranslationOffset(),
		Character->GetMesh()->GetRelativeScale3D());
	// The hips of the flat stroke are a little above the middle of the capsule.
	const FTransform Posed = PlanetSwim::Tilted(Stroke, Base, FVector(0.0, 0.0, 10.0));
	Character->GetMesh()->SetRelativeLocationAndRotation(Posed.GetLocation(), Posed.GetRotation());
}

void UPlanetCharacterComponent::PoseRider(float Dt)
{
	ACharacter* Character = GetCharacter();
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	const bool bRiding = Action == EPlanetAction::Driving && Vehicle;
	if (Action == EPlanetAction::Ragdoll) Glide.Time = Glide.Length;
	if (Action == EPlanetAction::Ragdoll || !StepAt.IsValid() || bStepOut == bRiding) StepTime = StepLength;
	if (!Glide.IsActive()) RestoreBody();
	if (Glide.IsActive())
	{
		Glide.Time += Dt;
		const FTransform Base(Character->GetBaseRotationOffset(), Character->GetBaseTranslationOffset(), Mesh->GetRelativeScale3D());
		const FTransform Now = Glide.IsActive() ? Glide.At(Base) : Base;
		Mesh->SetRelativeLocationAndRotation(Now.GetLocation(), Now.GetRotation());
	}
	if (Action == EPlanetAction::Climb || HoldWeight > 0.0)
	{
		const bool bClimbs = Action == EPlanetAction::Climb;
		HoldWeight = Action == EPlanetAction::Ragdoll || bRiding ? 0.0 : FMath::FInterpConstantTo(HoldWeight, bClimbs ? 1.0 : 0.0, Dt, bClimbs ? 5.0 : 7.0);
		if (bClimbs) Holds.Climb(*Character, WallNormal, Character->GetVelocity(), Dt, RiderPose);
		else Holds.Leave();
		RiderPose.Weight = FMath::SmoothStep(0.0, 1.0, HoldWeight);
		RiderWeight = RiderGrip = 0.0;
		return;
	}
	FVector Doorway;
	if (StepTime < StepLength && Planet->FindSeat(StepAt.Get(), Doorway))
	{
		StepTime = FMath::Min(StepLength, StepTime + Dt);
		const double Share = bStepOut ? 1.0 - StepTime / StepLength : StepTime / StepLength;
		const UAnimInstance* Playing = Mesh->GetAnimInstance();
		if (!bStepOut && Share > 0.4 && Playing && Planet->SitAnimation && !(ActionMontage && Playing->Montage_IsPlaying(ActionMontage))) PlayAction(Planet->SitAnimation, 1.f, 0.4f);
		const PlanetRider::FStance Body = PlanetRider::Step(StepStand, PlanetRider::Seated(HoldOn(StepAt.Get(), Doorway), Doorway), StepWay, Share);
		RiderGrip = 0.0;
		RiderWeight = bStepOut ? 1.0 : FMath::Min(1.0, StepTime / 0.15);
		RiderPose = PlanetRider::Pose(Body, StepAt->GetActorTransform().GetRelativeTransform(Mesh->GetComponentTransform()), FMath::SmoothStep(0.0, 1.0, RiderWeight));
		if (bStepOut)
		{
			// Both feet on the ground first.
			Character->ConsumeMovementInputVector();
			Character->GetCharacterMovement()->StopMovementImmediately();
		}
		return;
	}
	// The hands leave the controls before the body does, and find them once it is seated.
	const double Wanted = bRiding && (!Glide.IsActive() || Glide.Share() > 0.45) ? 1.0 : 0.0;
	RiderWeight = FMath::FInterpConstantTo(RiderWeight, Wanted, Dt, 4.0);
	if (RiderWeight <= 0.0)
	{
		RiderPose.Weight = 0.0;
		RiderGrip = 0.0;
		return;
	}
	FVector Seat;
	if (!bRiding || !Planet->FindSeat(Vehicle, Seat))
	{
		RiderPose.Weight = FMath::SmoothStep(0.0, 1.0, RiderWeight);
		return;
	}
	// A landing or a step up that was still playing takes the slot back: sit down again.
	const UAnimInstance* Anim = Mesh->GetAnimInstance();
	if (Anim && Planet->SitAnimation && !(ActionMontage && Anim->Montage_IsPlaying(ActionMontage))) PlayAction(Planet->SitAnimation, 1.f, 0.3f);
	const FTransform ToMesh = Vehicle->GetActorTransform().GetRelativeTransform(Mesh->GetComponentTransform());
	// The fingers close once the hands are there.
	RiderGrip = FMath::FInterpConstantTo(RiderGrip, 1.0, Dt, 3.0);
	PlanetRider::FHold Hold = HoldOn(Vehicle, Seat);
	for (double& Grip : Hold.Grip) Grip *= RiderGrip;
	RiderPose = PlanetRider::Pose(Hold, Seat, ToMesh, FMath::SmoothStep(0.0, 1.0, RiderWeight));
}

PlanetRider::FHold UPlanetCharacterComponent::HoldOn(const APawn* Machine, const FVector& Seat) const
{
	const APlanetCraft* Craft = Cast<APlanetCraft>(Machine);
	PlanetRider::FHold Hold = Craft ? PlanetRider::Hold(Craft->Kind, Seat, Craft->GetPartAngle(2), Craft->GetFootDown()) : PlanetRider::InCar(Seat);
	// The hands go where the handlebar, the wheel or the stick takes them.
	for (int32 i = 0; Craft && i < 2; ++i)
	{
		const FVector At = Hold.Hands[i];
		Hold.Hands[i] = Craft->Held(i, At);
		Hold.Shaft[i] = Craft->Held(i, At + Hold.Shaft[i]) - Hold.Hands[i];
		Hold.Fingers[i] = Craft->Held(i, At + Hold.Fingers[i]) - Hold.Hands[i];
		FVector Button;
		double Share = 0.0;
		if (Craft->GetCockpit() && Craft->GetCockpit()->Reaching(i, Button, Share))
		{
			// Over the edge of the desk, the back leaning after the arm.
			Hold.Hands[i] = FMath::Lerp(Hold.Hands[i], Button, Share) + FVector(0.0, 0.0, 10.0 * FMath::Sin(UE_DOUBLE_PI * Share));
			Hold.Lean += 24.0 * Share;
			Hold.Grip[i] *= 1.0 - Share;
		}
	}
	return Hold;
}

bool UPlanetCharacterComponent::Doorstep(const APawn* Target, PlanetRider::FWayIn& Way, FVector& Place) const
{
	FVector Seat;
	if (!Target || !Planet->FindSeat(Target, Seat)) return false;
	const APlanetCraft* Craft = Cast<APlanetCraft>(Target);
	Way = Craft ? PlanetRider::WayIn(Craft->Kind) : PlanetRider::FWayIn();
	// Epic's cars: clear of their wheels.
	if (!Craft) Way.Aside = FMath::Clamp(Target->CalculateComponentsBoundingBoxInLocalSpace(false).Max.Y + 42.0, 130.0, 200.0);
	// Seats in the middle are reached from the left, like a horse.
	const double Side = Seat.Y > 1.0 ? 1.0 : -1.0;
	Place = Target->GetActorTransform().TransformPosition(FVector(Seat.X - (Way.bAstride ? 0.0 : 12.0), Side * Way.Aside, Seat.Z));
	const double Ground = Planet->FloorAt(Place);
	const FVector Up = Planet->UpAt(Place);
	const double Half = GetCharacter()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const double Drop = Planet->AltitudeAt(Place) - Ground;
	Place += Up * (Half + 2.0 - Drop);
	// Afloat, aloft or on a steep bank there is no step to take.
	return Ground > -40.0 && Drop > -120.0 && Drop < 320.0;
}

void UPlanetCharacterComponent::Board(APawn* Target)
{
	ACharacter* Character = GetCharacter();
	PlanetRider::FWayIn Way;
	FVector Place;
	if (!Target) return;
	const UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const bool bWalks = Action == EPlanetAction::None && Move->IsMovingOnGround() && Target->GetVelocity().Size() < 100.0 && Doorstep(Target, Way, Place);
	if (!bWalks)
	{
		EnterVehicle(Target);
		return;
	}
	Character->UnCrouch();
	Boarding = Target;
	BoardTime = BoardStuck = 0.0;
}

void UPlanetCharacterComponent::UpdateBoarding(const FPlanetIntent& In, float Dt)
{
	APawn* Target = Boarding.Get();
	ACharacter* Character = GetCharacter();
	PlanetRider::FWayIn Way;
	FVector Place;
	BoardTime += Dt;
	// The player takes over: the walk is called off.
	if (!Target || Action != EPlanetAction::None || (BoardTime > 0.25 && (In.Move.Size() > 0.5 || In.bJumpPressed)) || !Doorstep(Target, Way, Place))
	{
		Boarding.Reset();
		return;
	}
	const FTransform Machine = Target->GetActorTransform();
	const FVector Here = Character->GetActorLocation();
	const FVector Me = Machine.InverseTransformPosition(Here), Door = Machine.InverseTransformPosition(Place);
	const double Left = FVector2D::Distance(FVector2D(Me), FVector2D(Door));
	if (Left < 250.0)
	{
		if (APlanetCraft* Craft = Cast<APlanetCraft>(Target)) Craft->OpenDoor();
	}
	const FVector Up = Planet->UpAt(Here);
	const double Speed = FVector::VectorPlaneProject(Character->GetVelocity(), Up).Size();
	BoardStuck = Speed < 25.0 ? BoardStuck + Dt : 0.0;
	if (Left < 22.0 || BoardTime > 7.0 || (BoardTime > 0.5 && BoardStuck > 0.6))
	{
		Boarding.Reset();
		EnterVehicle(Target);
		return;
	}
	// Along the machine, outside of its body; wings and rotors are over the head.
	const FBox Bounds = Target->CalculateComponentsBoundingBoxInLocalSpace(false);
	const double Wide = FMath::Abs(Door.Y) - 2.0;
	const FVector2D Next = PlanetRider::Route(FVector2D(Me), FVector2D(Door), FBox2D(FVector2D(Bounds.Min.X - 45.0, -Wide), FVector2D(Bounds.Max.X + 45.0, Wide)));
	const FVector To = FVector::VectorPlaneProject(Machine.TransformVectorNoScale(FVector(Next.X - Me.X, Next.Y - Me.Y, 0.0)), Up).GetSafeNormal();
	Character->ConsumeMovementInputVector();
	Character->AddMovementInput(To, float(FMath::Clamp(Left / 90.0, 0.35, 1.0)), true);
}

double UPlanetCharacterComponent::AirAt(const FVector& World) const
{
	const FPlanetShape& Shape = Planet->GetShape();
	return Shape.HasAir() ? FMath::Min(1.5, Shape.AirShare) * PlanetMoves::GravityShare(Planet->AltitudeAt(World) - Planet->SpaceBase()) : 0.0;
}

double UPlanetCharacterComponent::OverGround(const FVector& World) const
{
	return Planet->AltitudeAt(World) - GetCharacter()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - FMath::Max(double(Planet->FloorAt(World)), double(Planet->WaterLevelAt(World)));
}

bool UPlanetCharacterComponent::ToggleParachute()
{
	ACharacter* Character = GetCharacter();
	if (!Character || !Planet) return false;
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	if (Action == EPlanetAction::Parachute)
	{
		Chute.bOut = !Chute.bOut;
		return true;
	}
	const FVector Location = Character->GetActorLocation();
	const bool bFalls = (Action == EPlanetAction::None && Move->IsFalling()) || Action == EPlanetAction::Space;
	if (!bFalls || !PlanetParachute::Fills(AirAt(Location)) || OverGround(Location) < PlanetParachute::Lowest) return false;
	StopAction(0.4f);
	Action = EPlanetAction::Parachute;
	Boarding.Reset();
	Chute = PlanetParachute::FState();
	Chute.bOut = true;
	Chute.Velocity = Move->Velocity;
	// It opens the way one falls, or the way one looks.
	const FVector Along = FVector::VectorPlaneProject(Move->Velocity, Planet->UpAt(Location));
	Chute.Yaw = Along.Size() > 400.0 ? Along.Rotation().Yaw : Character->GetActorRotation().Yaw;
	ChuteUp = Planet->UpAt(Location);
	Move->GravityScale = 0.f;   // the wing and the fall are told by PlanetParachute
	Move->SetMovementMode(MOVE_Falling);
	return true;
}

void UPlanetCharacterComponent::LeaveParachute(bool bDown)
{
	ACharacter* Character = GetCharacter();
	if (Wing) { if (bDown) Wing->Drop(Chute); else Wing->Hide(); }
	Chute.Open = 0.0;
	Chute.bOut = false;
	if (Action != EPlanetAction::Parachute || !Character) return;
	Action = EPlanetAction::None;
	Character->GetCharacterMovement()->GravityScale = DefaultGravity;
	Character->GetMesh()->SetRelativeLocationAndRotation(Character->GetBaseTranslationOffset(), Character->GetBaseRotationOffset());
}

void UPlanetCharacterComponent::UpdateParachute(const FPlanetIntent& In, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector Location = Character->GetActorLocation(), Up = Planet->UpAt(Location);
	if (Action == EPlanetAction::Parachute)
	{
		const double Falls = -FVector::DotProduct(Chute.Velocity, Up);
		if (Move->IsMovingOnGround() || Move->IsSwimming() || Planet->IsUnderSea(Location - Up * 30.0))
		{
			// On its feet, a few steps of its own run left; a wing not yet open does not save anyone.
			const FVector Run = FVector::VectorPlaneProject(Chute.Velocity, Up).GetClampedToMaxSize(550.0);
			const bool bHard = Falls > 1700.0 && !Move->IsSwimming();
			LeaveParachute(true);
			Move->Velocity = Run;
			FallSpeed = 0.0;
			if (bHard) ToggleRagdoll();
		}
		else if (!Chute.bOut && Chute.Open <= 0.0)
		{
			const FVector Kept = Chute.Velocity;
			LeaveParachute(false);
			Move->SetMovementMode(MOVE_Falling);
			Move->Velocity = Kept;
		}
		else
		{
			// Something in the way: a wall, a tree. What was lost on it is lost.
			if (Move->Velocity.SizeSquared() < 0.7 * Chute.Velocity.SizeSquared()) Chute.Velocity = Move->Velocity;
			PlanetParachute::FInput Air;
			Air.Move = In.Move;
			Air.Up = Up;
			Air.Wind = WindHere();
			Air.Air = AirAt(Location);
			Air.Gravity = 981.0 * Planet->GetGravityShare();
			const FVector Was = Chute.Velocity;
			const double WasYaw = Chute.Yaw;
			Chute = PlanetParachute::Step(Chute, Air, FMath::Min(double(Dt), 0.05));
			Character->ConsumeMovementInputVector();
			Move->BrakingDecelerationFalling = 0.f;
			Move->Velocity = Chute.Velocity;
			Character->SetActorRotation(FRotator(0.0, FMath::FixedTurn(Character->GetActorRotation().Yaw, Chute.Yaw, 260.0 * Dt), 0.0));
			// The wing stands along the pull; the body swings under it, a little late.
			const FVector Pull = (Chute.Velocity - Was) / FMath::Max(double(Dt), 1.0e-3) + Up * Air.Gravity;
			const FVector Side = FVector::CrossProduct(Up, FRotator(0.0, Chute.Yaw, 0.0).Vector());
			const FVector Wanted = (Pull.GetSafeNormal(UE_SMALL_NUMBER, Up) + Up * 0.8 + Side * FMath::Tan(FMath::DegreesToRadians(Chute.Bank)) * 1.6).GetSafeNormal();
			ChuteUp = FMath::VInterpTo(ChuteUp, Wanted, Dt, 2.6).GetSafeNormal(UE_SMALL_NUMBER, Up);
			const FQuat Swing = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Up, ChuteUp), Chute.Open);
			const FQuat Body = Character->GetActorQuat();
			// Turned about its middle, so that the shoulders stay where the lines come together.
			const FQuat Hung = Body.Inverse() * Swing * Body;
			Character->GetMesh()->SetRelativeLocationAndRotation(Hung.RotateVector(Character->GetBaseTranslationOffset()), Hung * Character->GetBaseRotationOffset());
			if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
			{
				// The view turns with the wing and stands back to show it whole, less so when the ground is near.
				PC->SetControlRotation(PC->GetControlRotation() + FRotator(0.0, FMath::FindDeltaAngleDegrees(WasYaw, Chute.Yaw), 0.0));
				if (UPlanetSmoothView* View = UPlanetSmoothView::Of(PC)) View->StandOff(float(850.0 * Chute.Open * FMath::SmoothStep(-200.0, 1500.0, OverGround(Location))));
			}
			if (Gear) Gear->Pose.Arms = PlanetGear::Blend(Gear->Pose.Arms, PlanetParachute::Hold(Chute), FMath::SmoothStep(0.05, 0.4, Chute.Open));
		}
	}
	if (!Wing)
	{
		if (Action != EPlanetAction::Parachute) return;
		Wing = NewObject<UPlanetParachute>(GetOwner());
		Wing->RegisterComponent();
	}
	// Told after the capsule has moved this frame, or it would trail behind by a metre in a fall.
	PlanetParachute::FState Shown = Chute;
	if (Action != EPlanetAction::Parachute) Shown.Open = 0.0;
	Wing->Show(*Planet, Shown, Location + Chute.Velocity * Dt * (Action == EPlanetAction::Parachute ? 1.0 : 0.0) + ChuteUp * 52.0, ChuteUp, Dt);
}

void UPlanetCharacterComponent::UpdateSpace(const FPlanetIntent& In, const APlayerController* PC, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector Location = Character->GetActorLocation();
	const double Altitude = Planet->AltitudeAt(Location);

	if (Action != EPlanetAction::Space)
	{
		if (Action != EPlanetAction::None || Altitude - Planet->SpaceBase() < PlanetMoves::SpaceAltitude) return;
		Action = EPlanetAction::Space;
		Character->UnCrouch();
		StopAction();
		PlayAction(Planet->SwimIdleAnimation, 0.4f, 0.6f);
		Move->SetMovementMode(MOVE_Flying);
		return;
	}

	const FVector Up = Planet->UpAt(Location);
	const double Gravity = PlanetMoves::GravityShare(Altitude - Planet->SpaceBase());
	const FRotator View = PC->GetControlRotation();
	const FVector Look = View.Vector();
	const FVector Right = FRotationMatrix(View).GetUnitAxis(EAxis::Y);

	FVector Velocity = Move->Velocity - Up * (980.0 * Planet->GetGravityShare() * Gravity * Dt);
	// Inertial thrusters; in full gravity they can only brake the fall.
	const double Thrust = In.bBoost ? 1800.0 : 600.0;
	Velocity += (Look * In.Move.X + Right * In.Move.Y + Up * In.Lift).GetClampedToMaxSize(1.0) * Thrust * (1.0 - Gravity) * Dt;
	SuitThrust = float(FMath::Min(FVector(In.Move.X, In.Move.Y, In.Lift).Size(), 1.0) * (Thrust / 1800.0) * (1.0 - Gravity));
	const double Falling = -FVector::DotProduct(Velocity, Up);
	if (In.bJump && Gravity > 0.0 && Falling > 600.0) SuitThrust = 1.f;
	if (In.bJump && Gravity > 0.0 && Falling > 600.0) Velocity += Up * FMath::Min(Falling - 600.0, 2600.0 * Dt);
	// Thin air limits the fall.
	Velocity = Velocity.GetClampedToMaxSize(6000.0);

	Character->ConsumeMovementInputVector();
	Move->SetMovementMode(MOVE_Flying);
	Move->MaxFlySpeed = 6000.f;
	Move->BrakingDecelerationFlying = 0.f;
	Move->Velocity = Velocity;
	Character->SetActorRotation(FRotator(0.0, View.Yaw, 0.0));

	const double Feet = Altitude - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (Feet - FMath::Max(0.0, Planet->GroundAt(Location)) < 60.0)
	{
		// Landed: hard arrivals knock the suit down.
		const double Impact = -FVector::DotProduct(Velocity, Up);
		StopAction(0.3f);
		Action = EPlanetAction::None;
		Move->SetMovementMode(MOVE_Falling);
		if (Impact > 1700.0) ToggleRagdoll();
	}
}

bool UPlanetCharacterComponent::TryWallBounce(const FPlanetIntent& In)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const double Now = GetWorld()->GetTimeSeconds();
	if (!In.bJumpPressed || Action != EPlanetAction::None || !Move->IsFalling() || Now - LastBounce < 0.4) return false;

	const FVector Heading = Move->Velocity.GetSafeNormal2D();
	if (Heading.IsNearlyZero()) return false;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PlanetBounce), false, Character);
	const FVector Start = Character->GetActorLocation();
	if (!GetWorld()->SweepSingleByChannel(Hit, Start, Start + Heading * 90.0, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(22.f), Params)
		|| FMath::Abs(Hit.ImpactNormal.Z) > 0.62 || FVector::DotProduct(Move->Velocity, Hit.ImpactNormal) > -200.0)
	{
		return false;
	}
	LastBounce = Now;
	Move->Velocity = PlanetMoves::WallBounce(Move->Velocity, Hit.ImpactNormal);
	BounceWay = Move->Velocity.GetSafeNormal2D();
	return true;
}

void UPlanetCharacterComponent::TurnFromWall(float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FRotator Now = Character->GetActorRotation();
	if (Action != EPlanetAction::None || !Move->IsFalling())
	{
		Upright = Action == EPlanetAction::None ? FMath::FInterpConstantTo(Upright, 0.0, double(Dt), 3.0) : 0.0;
		if (!TurnedBy) return;
		// Back to the view at the pace of a body, not in one frame.
		const FRotator View(0.0, Character->GetControlRotation().Yaw, 0.0);
		if (Action == EPlanetAction::None && TurnedBy->Key && FMath::Abs(FRotator::NormalizeAxis(View.Yaw - Now.Yaw)) > 5.0)
		{
			Move->bUseControllerDesiredRotation = Move->bOrientRotationToMovement = false;
			Character->SetActorRotation(FMath::RInterpConstantTo(Now, View, Dt, 540.f));
			return;
		}
		Move->bUseControllerDesiredRotation = TurnedBy->Key;
		Move->bOrientRotationToMovement = TurnedBy->Value;
		TurnedBy.Reset();
		return;
	}
	if (!TurnedBy && GetWorld()->GetTimeSeconds() - LastBounce > 0.1)
	{
		Upright = 0.0;
		return;
	}
	// The character turns to the view at every step: not until it has landed from the kick.
	Upright = 1.0;
	if (!TurnedBy) TurnedBy = { bool(Move->bUseControllerDesiredRotation), bool(Move->bOrientRotationToMovement) };
	Move->bUseControllerDesiredRotation = Move->bOrientRotationToMovement = false;
	Character->SetActorRotation(FMath::RInterpConstantTo(Now, BounceWay.Rotation(), Dt, 720.f));
}

bool UPlanetCharacterComponent::TryPass(const FPlanetIntent& In)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	if (Action != EPlanetAction::None && Action != EPlanetAction::Slide) return false;
	// The press that asks for the jump may already have thrown the body up when this runs.
	const bool bFromGround = In.bJumpPressed && (Move->IsMovingOnGround() || Move->Velocity.Z > 300.0);
	const bool bCaught = !bFromGround && In.bJump && Move->IsFalling() && In.Move.X > 0.3;
	if (!bFromGround && !bCaught) return false;
	const FRotationMatrix View(FRotator(0.0, Character->GetControlRotation().Yaw, 0.0));
	const FVector Wish = View.GetUnitAxis(EAxis::X) * In.Move.X + View.GetUnitAxis(EAxis::Y) * In.Move.Y;
	const FVector Ahead = Wish.Size2D() > 0.3 ? Wish : Move->Velocity.Size2D() > 100.0 ? FVector(Move->Velocity) : Character->GetActorForwardVector();
	FPlanetPass::FObstacle Over;
	if (!FPlanetPass::Find(*Character, Ahead, bCaught ? 85.0 : FPlanetPass::Reach(Move->Velocity.Size2D()), Over)) return false;
	if (bFromGround && Action == EPlanetAction::Slide) EndSlide();
	if (!(bCaught ? Pass.BeginHanging(*Character, Over) : Pass.Begin(*Character, Over))) return false;
	Action = EPlanetAction::Pass;
	return true;
}

bool UPlanetCharacterComponent::FindWall(FHitResult& Hit, double HeightOffset) const
{
	const ACharacter* Character = GetCharacter();
	const FVector Up = Planet->UpAt(Character->GetActorLocation());
	const FVector Start = Character->GetActorLocation() + Up * HeightOffset;
	const FVector Facing = Action == EPlanetAction::Climb ? -WallNormal : Character->GetActorForwardVector();
	const FVector End = Start + FVector::VectorPlaneProject(Facing, Up).GetSafeNormal() * 130.0;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PlanetClimb), false, Character);
	if (!GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(18.f), Params))
	{
		return false;
	}
	// Steeper than about 52 degrees.
	return FVector::DotProduct(Hit.ImpactNormal, Up) < 0.62;
}

void UPlanetCharacterComponent::UpdateClimb(const FPlanetIntent& In, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();

	if (Action != EPlanetAction::Climb)
	{
		// Holding jump climbs; a fresh press bounces (TryWallBounce), so require a short hold.
		JumpHeld = In.bJump ? JumpHeld + Dt : 0.0;
		FHitResult Hit;
		if (Action != EPlanetAction::None || JumpHeld < 0.18 || !Move->IsFalling() || !FindWall(Hit, 0.0) || !FindWall(Hit, 110.0)) return;
		Action = EPlanetAction::Climb;
		ActionTime = 0.0;
		WallNormal = Hit.ImpactNormal;
		Move->StopMovementImmediately();
		Move->SetMovementMode(MOVE_Flying);
		StopAction(0.1f);
		PlayAction(Planet->ClimbAnimation, 0.01f, 0.2f);
		return;
	}

	ActionTime += Dt;
	const FVector Up = Planet->UpAt(Character->GetActorLocation());
	FHitResult Chest, Head;
	const bool bChest = FindWall(Chest, 0.0);
	const bool bHead = FindWall(Head, 90.0);

	auto Leave = [this, Move](const FVector& Velocity)
	{
		StopAction(0.2f);
		Action = EPlanetAction::None;
		Move->SetMovementMode(MOVE_Falling);
		Move->Velocity = Velocity;
	};

	if (In.bCrouch)
	{
		Leave(WallNormal * 150.0);
		return;
	}
	const double X = In.Move.X, Y = In.Move.Y;
	if (!bChest || (!bHead && X > 0.0))
	{
		// Over the edge: the arms pull the body up, or a hop where there is no room for that.
		FPlanetPass::FObstacle Over;
		if (FPlanetPass::Find(*Character, -WallNormal, 130.0, Over))
		{
			StopAction(0.2f);
			if (Pass.BeginHanging(*Character, Over))
			{
				Action = EPlanetAction::Pass;
				return;
			}
		}
		Leave(Up * 620.0 - FVector::VectorPlaneProject(WallNormal, Up).GetSafeNormal() * 260.0);
		return;
	}
	if (ActionTime > 0.3 && In.bJumpPressed && X <= 0.0)
	{
		Leave(WallNormal * 450.0 + Up * 350.0);
		return;
	}

	WallNormal = FMath::VInterpNormalRotationTo(WallNormal, Chest.ImpactNormal, Dt, 240.f);
	const FVector Right = FVector::CrossProduct(-WallNormal, Up).GetSafeNormal() * -1.0;
	const FVector Along = FVector::VectorPlaneProject(Up, WallNormal).GetSafeNormal();
	const double Gap = Chest.Distance - 40.0;

	Character->ConsumeMovementInputVector();
	Move->SetMovementMode(MOVE_Flying);
	Move->BrakingDecelerationFlying = 0.f;
	Move->Velocity = (Along * X + Right * Y).GetClampedToMaxSize(1.0) * FPlanetHolds::ClimbSpeed - WallNormal * FMath::Clamp(Gap * 6.0, -150.0, 250.0);
	Character->SetActorRotation(FVector::VectorPlaneProject(-WallNormal, Up).Rotation());

	if (UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance())
	{
		if (ActionMontage) Anim->Montage_SetPlayRate(ActionMontage, (X != 0.0 || Y != 0.0) ? 0.4f : 0.01f);
	}
	if (X < 0.0 && Move->CurrentFloor.bBlockingHit) Leave(FVector::ZeroVector);
}

APawn* UPlanetCharacterComponent::NearestVehicle() const
{
	const FVector Location = GetOwner()->GetActorLocation();
	APawn* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<APawn>& Candidate : Planet->GetVehicles())
	{
		APawn* Pawn = Candidate.Get();
		if (!Pawn) continue;
		if (const APlanetCraft* Craft = Cast<APlanetCraft>(Pawn); Craft && Craft->IsTumbling()) continue;
		FVector Origin, Extent;
		Pawn->GetActorBounds(true, Origin, Extent);
		const double Distance = FVector::Dist(Location, Origin) - Extent.Size2D();
		if (Distance < 250.0 && Distance < BestDistance)
		{
			Best = Pawn;
			BestDistance = Distance;
		}
	}
	return Best;
}

bool UPlanetCharacterComponent::EnterVehicle(APawn* Target)
{
	ACharacter* Character = GetCharacter();
	APlayerController* PC = GetPlayer();
	if (!Target || !PC || !Character || Action == EPlanetAction::Driving || Action == EPlanetAction::Ragdoll) return false;
	if (Action == EPlanetAction::Slide) EndSlide();
	LeaveParachute(false);
	Boarding.Reset();
	const FTransform Machine = Target->GetActorTransform();
	FVector Doorway;
	// From the ground beside it, step by step; from anywhere else the body is carried over.
	const bool bSteps = Action == EPlanetAction::None && Character->GetCharacterMovement()->IsMovingOnGround()
		&& Target->GetVelocity().Size() < 100.0 && Doorstep(Target, StepWay, Doorway) && FVector::Dist(Doorway, Character->GetActorLocation()) < 260.0;
	if (bSteps)
	{
		const USkeletalMeshComponent* Body = Character->GetMesh();
		auto Told = [&](const TCHAR* Bone) { return Machine.InverseTransformPosition(Body->GetBoneLocation(FName(Bone))); };
		StepStand.Pelvis = Told(TEXT("pelvis"));
		StepStand.Feet[0] = Told(TEXT("foot_l"));
		StepStand.Feet[1] = Told(TEXT("foot_r"));
		StepStand.Hands[0] = Told(TEXT("hand_l"));
		StepStand.Hands[1] = Told(TEXT("hand_r"));
		StepStand.Lean = 0.0;
	}
	StepAt = bSteps ? Target : nullptr;
	StepTime = 0.0;
	StepLength = bSteps ? StepWay.Length : 0.0;
	bStepOut = false;
	StopAction(0.1f);
	SetOrbitView(false);

	Action = EPlanetAction::Driving;
	Vehicle = Target;
	Character->UnCrouch();
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->DisableMovement();
	Character->SetActorEnableCollision(false);
	// Cars have a seat: the driver stays visible in it. The placeholder craft have no cockpit yet.
	FVector Seat;
	const FTransform Stood = Character->GetMesh()->GetComponentTransform();
	const bool bSeated = Planet->FindSeat(Target, Seat);
	Character->SetActorHiddenInGame(!bSeated);
	if (bSeated)
	{
		// The sit pose puts the pelvis 42 cm under the capsule centre.
		Character->SetActorLocationAndRotation(Target->GetActorTransform().TransformPosition(Seat + FVector(0.0, 0.0, 42.0)),
			Target->GetActorQuat(), false, nullptr, ETeleportType::TeleportPhysics);
		// The body crosses from where it stood to the seat; only its capsule is there already. PoseRider sits it down once it is over the seat.
		Glide.Start(Stood.GetRelativeTransform(Character->GetActorTransform()),
			FTransform(Character->GetBaseRotationOffset(), Character->GetBaseTranslationOffset(), Character->GetMesh()->GetRelativeScale3D()));
		if (bSteps) Glide.Length = StepLength;
	}
	Character->AttachToActor(Target, FAttachmentTransformRules::KeepWorldTransform);
	Planet->SetVehicleActive(Target, true);
	// The view passes over to it by itself (UPlanetSmoothView).
	PC->Possess(Target);
	if (APlanetCraft* Craft = Cast<APlanetCraft>(Target)) Craft->SetDriven(true);
	PlanetSticks::RestLever();

	// Chaos vehicles read Enhanced Input: give them their mapping contexts.
	if (const ULocalPlayer* Player = PC->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			for (const TObjectPtr<UInputMappingContext>& Context : Planet->VehicleInput)
			{
				if (Context) Input->AddMappingContext(Context, 1);
			}
		}
	}
	return true;
}

void UPlanetCharacterComponent::ExitVehicle()
{
	ACharacter* Character = GetCharacter();
	APlayerController* PC = GetPlayer();
	if (Action != EPlanetAction::Driving || !PC || !Character) return;
	APawn* Left = Vehicle;
	if (APlanetCraft* Ship = Cast<APlanetCraft>(Left)) Ship->LeaveCosmic();   // the vertical first: the rest is told from it
	RearGrip = 1.0;
	UpdateDrift(false, 0.f);   // park it with its tyres gripping

	if (const ULocalPlayer* Player = PC->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			for (const TObjectPtr<UInputMappingContext>& Context : Planet->VehicleInput)
			{
				if (!Context) continue;
				Input->RemoveMappingContext(Context);
				if (const TObjectPtr<UInputMappingContext>* Local = LocalInput.Find(Context)) Input->RemoveMappingContext(*Local);
			}
		}
	}

	FVector Location = Character->GetActorLocation();
	if (Left)
	{
		FVector Origin, Extent;
		Left->GetActorBounds(true, Origin, Extent);
		const FVector Up = Planet->UpAt(Origin);
		const FVector Side = FVector::VectorPlaneProject(Left->GetActorRightVector(), Up).GetSafeNormal();
		Location = Origin - Side * (FMath::Min(Extent.X, Extent.Y) + 120.0);
		const double Ground = FMath::Max(0.0, Planet->GroundAt(Location));
		const double Altitude = FMath::Max(Ground + 110.0, Planet->AltitudeAt(Origin) + 60.0);
		Location = Planet->GetActorLocation() + Planet->UpAt(Location) * (Planet->Radius + Altitude);
	}

	// Stopped on the ground: out by the door, one foot after the other.
	FVector Doorway;
	const bool bSteps = Left && StepTime >= StepLength && !Left->GetVelocity().ContainsNaN() && Left->GetVelocity().Size() < 150.0 && Doorstep(Left, StepWay, Doorway);
	if (bSteps) Location = Doorway;
	const FTransform Sat = Character->GetMesh()->GetComponentTransform();
	StopAction(0.4f);
	Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Character->SetActorLocationAndRotation(Location, FRotator(0.0, bSteps ? Left->GetActorRotation().Yaw : PC->GetControlRotation().Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (FVector::DistSquared(Sat.GetLocation(), Location) < FMath::Square(1200.0))
	{
		Glide.Start(Sat.GetRelativeTransform(Character->GetActorTransform()),
			FTransform(Character->GetBaseRotationOffset(), Character->GetBaseTranslationOffset(), Character->GetMesh()->GetRelativeScale3D()));
	}
	StepAt = bSteps ? Left : nullptr;
	StepTime = 0.0;
	StepLength = bSteps ? StepWay.Length : 0.0;
	bStepOut = true;
	Character->SetActorHiddenInGame(false);
	// The body is still crossing the cabin: its solid limbs would throw the car away at 900 km/h.
	if (!BodyCollision) BodyCollision = Character->GetMesh()->GetCollisionEnabled();
	Character->GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Character->SetActorEnableCollision(true);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	FallSpeed = 0.0;
	PC->Possess(Character);

	if (APlanetCraft* Craft = Cast<APlanetCraft>(Left)) Craft->SetDriven(false);
	if (bSteps)
	{
		// Told once the machine has settled where it stays.
		Glide.Length = StepLength;
		const double Half = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		StepStand = PlanetRider::Upright(Left->GetActorTransform().InverseTransformPosition(Location + Planet->UpAt(Location) * 4.0), Half + 6.0);
	}
	Planet->SetVehicleActive(Left, false);
	Vehicle = nullptr;
	Action = EPlanetAction::None;
}

void UPlanetCharacterComponent::SetOrbitView(bool bNewOrbit)
{
	if (bNewOrbit == bOrbit || !OrbitCamera) return;
	APlayerController* PC = GetPlayer();
	if (!PC || Action == EPlanetAction::Driving) return;
	bOrbit = bNewOrbit;
	if (bOrbit)
	{
		OrbitDir = Planet->UpAt(GetOwner()->GetActorLocation());
		OrbitDir = (OrbitDir + FVector(0.0, -0.8, 0.0)).GetSafeNormal();
		OrbitDistance = Planet->Radius * 2.5;
		TInlineComponentArray<UCameraComponent*> Cameras(GetOwner());
		for (UCameraComponent* Camera : Cameras) Camera->Deactivate();
		OrbitCamera->Activate();
		GetCharacter()->GetCharacterMovement()->DisableMovement();
	}
	else
	{
		OrbitCamera->Deactivate();
		GetCharacter()->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		CallEvent(TEXT("SetupCamera"));
	}
	if (UPlanetSmoothView* View = UPlanetSmoothView::Of(PC)) View->Ease(2.2);   // thousands of kilometres
	PC->SetViewTarget(GetOwner());
}

void UPlanetCharacterComponent::UpdateOrbit(APlayerController* PC, float Dt)
{
	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	OrbitDir = OrbitDir.RotateAngleAxis(-MouseX * 2.5 + 1.5 * Dt, FVector::UpVector);
	const FVector Side = FVector::CrossProduct(FVector::UpVector, OrbitDir).GetSafeNormal();
	const FVector Tilted = OrbitDir.RotateAngleAxis(MouseY * 2.5, Side).GetSafeNormal();
	if (FMath::Abs(Tilted.Z) < 0.97) OrbitDir = Tilted;
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp)) OrbitDistance = FMath::Max(Planet->Radius * 1.4, OrbitDistance - Planet->Radius * 0.2);
	if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown)) OrbitDistance = FMath::Min(Planet->Radius * 4.0, OrbitDistance + Planet->Radius * 0.2);

	GetCharacter()->ConsumeMovementInputVector();
	TInlineComponentArray<UCameraComponent*> Cameras(GetOwner());
	for (UCameraComponent* Camera : Cameras)
	{
		if (Camera != OrbitCamera && Camera->IsActive()) Camera->Deactivate();
	}
	OrbitCamera->SetWorldLocationAndRotation(Planet->GetActorLocation() + OrbitDir * OrbitDistance,
		FRotationMatrix::MakeFromXZ(-OrbitDir, FVector::UpVector).ToQuat());
}

void UPlanetCharacterComponent::AdaptInputToKeyboard(APlayerController* PC)
{
	const ULocalPlayer* Player = PC->GetLocalPlayer();
	UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Input) return;

	int32 Priority = 0;
	if (PlanetKeys::LayoutId() != KeyboardLayout)
	{
		// The player switched layout: back to the originals, then remap again.
		for (const auto& Pair : LocalInput)
		{
			if (Input->HasMappingContext(Pair.Value, Priority))
			{
				Input->RemoveMappingContext(Pair.Value);
				Input->AddMappingContext(Pair.Key, Priority);
			}
		}
		LocalInput.Empty();
		KeyboardLayout = PlanetKeys::LayoutId();
	}
	TArray<UInputMappingContext*> Sources = { FootInput.Get() };
	for (const TObjectPtr<UInputMappingContext>& Context : Planet->VehicleInput) Sources.Add(Context.Get());
	for (UInputMappingContext* Source : Sources)
	{
		if (!Source || !Input->HasMappingContext(Source, Priority)) continue;
		// Even on the default layout the sandbox Use key must not also start the
		// sample Smart Object interaction when the player enters a vehicle, nor the pad's Menu button work a car.
		TObjectPtr<UInputMappingContext>& Local = LocalInput.FindOrAdd(Source);
		if (!Local)
		{
			Local = DuplicateObject<UInputMappingContext>(Source, this);
			// Unreal 5.9 moved the mappings into DefaultKeyMappings and the duplicate comes out empty: rebuild it
			// from the source, key by key, keeping modifiers, triggers and the rest of each mapping.
			if (Local->GetMappings().Num() != Source->GetMappings().Num())
			{
				Local->UnmapAll();
				for (const FEnhancedActionKeyMapping& Original : Source->GetMappings())
				{
					FEnhancedActionKeyMapping& Copy = Local->MapKey(Original.Action, Original.Key);
					Copy = Original;
				}
			}
			for (int32 i = 0; i < Local->GetMappings().Num(); ++i)
			{
				FEnhancedActionKeyMapping& Mapping = Local->GetMapping(i);
				Mapping.Key = PlanetKeys::Localize(Source->GetMappings()[i].Key);
				// Look sensitivity of the menu: a scale on the mouse and on the right stick.
				const bool bMouse = Mapping.Key == EKeys::Mouse2D || Mapping.Key == EKeys::MouseX || Mapping.Key == EKeys::MouseY;
				const bool bPad = Mapping.Key == EKeys::Gamepad_Right2D || Mapping.Key == EKeys::Gamepad_RightX || Mapping.Key == EKeys::Gamepad_RightY;
				const float Scale = PlanetKeys::LookScale(bPad);
				const bool bTurned = PlanetKeys::LookInverted(bPad);
				if ((bMouse || bPad) && (Scale != 1.f || bTurned))
				{
					UInputModifierScalar* Scalar = NewObject<UInputModifierScalar>(Local);
					// Up and down are the second number of a pair, and the only one of a single axis.
					const bool bUp = Mapping.Key == EKeys::MouseY || Mapping.Key == EKeys::Gamepad_RightY;
					Scalar->Scalar = FVector(bUp && bTurned ? -Scale : Scale, bTurned ? -Scale : Scale, Scale);
					Mapping.Modifiers.Add(Scalar);
				}
			}
			if (Source != FootInput.Get())
			{
				// The sample car puts its camera and its reset on the two middle buttons, which open the menu here.
				const TArray<FEnhancedActionKeyMapping> Mappings = Source->GetMappings();
				for (const FEnhancedActionKeyMapping& Mapping : Mappings)
				{
					if (!Mapping.Action || (Mapping.Key != EKeys::Gamepad_Special_Left && Mapping.Key != EKeys::Gamepad_Special_Right)) continue;
					Local->UnmapKey(Mapping.Action, PlanetKeys::Localize(Mapping.Key));
					const bool bView = Mapping.Action->GetFName() == TEXT("IA_ToggleCamera");
					FEnhancedActionKeyMapping& Moved = Local->MapKey(Mapping.Action, bView ? PlanetActions::Key(PlanetActions::EAct::View, true) : PlanetKeys::Localize(EKeys::Gamepad_Special_Left));
					Moved.Triggers = Mapping.Triggers;
					Moved.Modifiers = Mapping.Modifiers;
				}
			}
			if (Source == FootInput.Get())
			{
				const TArray<FEnhancedActionKeyMapping> Mappings = Local->GetMappings();
				for (const FEnhancedActionKeyMapping& Mapping : Mappings)
				{
					if (Mapping.Action && Mapping.Action->GetFName() == TEXT("IA_Interact")
						&& Mapping.Key == PlanetActions::Key(PlanetActions::EAct::Use, Mapping.Key.IsGamepadKey()))
					{
						Local->UnmapKey(Mapping.Action, Mapping.Key);
					}
				}
			}
		}
		Input->RemoveMappingContext(Source);
		Input->AddMappingContext(Local, Priority);
	}
}

void UPlanetCharacterComponent::SteerCar(APlayerController* PC)
{
	const ULocalPlayer* Player = PC->GetLocalPlayer();
	UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Input) return;
	// The keyboard and the pad go through the car's own mapping; only the joystick is added here.
	FPlanetIntent Asked;
	PlanetPiloting::AddHands(Asked, PlanetPiloting::HandsOf(PC), EPlanetWay::Road);
	const bool bHandbrake = PC->IsInputKeyDown(PlanetActions::StickKey(PlanetActions::EAct::Jump));
	const bool bLights = PC->WasInputKeyJustPressed(PlanetActions::StickKey(PlanetActions::EAct::Mode));
	const TPair<const TCHAR*, double> Wanted[] = { { TEXT("IA_Throttle"), FMath::Max(0.0, Asked.Move.X) }, { TEXT("IA_Brake"), FMath::Max(0.0, -Asked.Move.X) },
		{ TEXT("IA_Steering"), Asked.Move.Y }, { TEXT("IA_Handbrake"), bHandbrake ? 1.0 : 0.0 }, { TEXT("IA_Headlights"), bLights ? 1.0 : 0.0 } };
	for (const auto& [Name, Value] : Wanted)
	{
		if (Value == 0.0) continue;
		const UInputAction* Found = nullptr;
		for (const TObjectPtr<UInputMappingContext>& Context : Planet->VehicleInput)
		{
			if (!Context) continue;
			for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings()) if (Mapping.Action && Mapping.Action->GetFName() == Name) Found = Mapping.Action;
		}
		if (Found) Input->InjectInputForAction(Found, FInputActionValue(Found->ValueType, FVector(Value, 0.0, 0.0)), {}, {});
	}
}

void UPlanetCharacterComponent::UpdateDrift(bool bHandbrake, float Dt)
{
	UChaosWheeledVehicleMovementComponent* Wheeled = Vehicle ? Vehicle->FindComponentByClass<UChaosWheeledVehicleMovementComponent>() : nullptr;
	if (!Wheeled) return;
	RearGrip = PlanetMoves::DriftGrip(RearGrip, bHandbrake, Dt);
	for (int32 i = 0; i < Wheeled->Wheels.Num(); ++i)
	{
		const UChaosVehicleWheel* Wheel = Wheeled->Wheels[i];
		if (Wheel && Wheel->bAffectedByHandbrake) Wheeled->SetWheelFrictionMultiplier(i, Wheel->FrictionForceMultiplier * RearGrip);
	}
}

void UPlanetCharacterComponent::TickCarDash(float Dt)
{
	FVector Seat;
	const bool bCar = Action == EPlanetAction::Driving && Vehicle && !Vehicle->IsA<APlanetCraft>() && Planet->FindSeat(Vehicle, Seat);
	const UChaosWheeledVehicleMovementComponent* Wheeled = bCar ? Vehicle->FindComponentByClass<UChaosWheeledVehicleMovementComponent>() : nullptr;
	// A closed car is seen from its bonnet: there is no inside in its mesh.
	bool bSeen = false;
	if (Wheeled && Seat.Z > 60.0)
	{
		TInlineComponentArray<UCameraComponent*> Eyes(Vehicle);
		for (const UCameraComponent* Eye : Eyes) bSeen |= Eye->IsActive() && Eye->GetName().Contains(TEXT("Front"));
	}
	if (CarDash && (!bSeen || CarDash->GetOwner() != Vehicle))
	{
		CarDash->Show(false);
		if (CarDash->GetOwner() != Vehicle) CarDash = nullptr;
	}
	if (!bSeen) return;
	if (!CarDash) CarDash = Vehicle->FindComponentByClass<UPlanetDashView>();
	if (!CarDash)
	{
		CarDash = NewObject<UPlanetDashView>(Vehicle);
		CarDash->SetupAttachment(Vehicle->GetRootComponent());
		CarDash->RegisterComponent();
		CarDash->Build(PlanetDash::Open(Seat), Vehicle->GetRootComponent(), {}, {});
	}
	CarDash->Show(true);
	PlanetDash::FReading Now;
	Now.Speed = FMath::Abs(Wheeled->GetForwardSpeed()) * 0.036;
	Now.Revs = Wheeled->GetEngineRotationSpeed() / 1000.0;
	CarDash->Step(Now, Dt);
}

void UPlanetCharacterComponent::LeaveMarks()
{
	if (Action == EPlanetAction::Driving)
	{
		const UChaosWheeledVehicleMovementComponent* Wheeled = Vehicle ? Vehicle->FindComponentByClass<UChaosWheeledVehicleMovementComponent>() : nullptr;
		const USkeletalMeshComponent* Body = Vehicle ? Vehicle->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
		if (!Wheeled || !Body) return;
		for (int32 i = 0; i < Wheeled->Wheels.Num() && i < Wheeled->WheelSetups.Num(); ++i)
		{
			const UChaosVehicleWheel* Wheel = Wheeled->Wheels[i];
			// The rear tyres press the two ruts.
			if (!Wheel || !Wheel->bAffectedByHandbrake || Wheel->IsInAir()) continue;
			const FVector Hub = Body->GetBoneLocation(Wheeled->WheelSetups[i].BoneName);
			Planet->LeaveMark(10 + i, Hub - Vehicle->GetActorUpVector() * Wheel->WheelRadius, Vehicle->GetActorForwardVector(), 30.f, 28.f);
		}
		return;
	}

	ACharacter* Character = GetCharacter();
	if (!Character->GetCharacterMovement()->IsMovingOnGround()) return;
	const FVector Feet = Character->GetActorLocation() - Character->GetActorUpVector() * Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	if (Action == EPlanetAction::Slide)
	{
		Planet->LeaveMark(1, Feet, Character->GetActorForwardVector(), 34.f, 22.f);
		return;
	}
	// One print where and when each animated foot comes down, like the GASP footstep sounds.
	static const FName Bones[2] = { TEXT("foot_l"), TEXT("foot_r") };
	for (int32 i = 0; i < 2; ++i)
	{
		const FVector Foot = Character->GetMesh()->GetSocketLocation(Bones[i]);
		// Ankle height above the soles: planted near 10 cm, swinging well above.
		const double Height = FVector::DotProduct(Foot - Feet, Character->GetActorUpVector());
		if (!bFootDown[i] && Height < 14.0)
		{
			bFootDown[i] = true;
			Planet->LeaveMark(i == 0 ? 0 : 2, Foot - Character->GetActorUpVector() * Height,
				Character->GetActorForwardVector(), 16.f, 25.f);
		}
		else if (bFootDown[i] && Height > 19.0)
		{
			bFootDown[i] = false;
		}
	}
}

void UPlanetCharacterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* Character = GetCharacter();
	APlayerController* PC = GetPlayer();
	if (!Character || !PC || !Planet) return;
	PlanetPoseTrace::Record(*Character, DeltaTime, Planet->GetRecenterCount());

	if (!bPlaced)
	{
		bPlaced = true;
		Respawn();
		return;
	}

	// A position or a velocity that is not a number would reach the animation, which asserts on it (foot placement, T178).
	if (Character->GetActorLocation().ContainsNaN() || Character->GetVelocity().ContainsNaN())
	{
		UE_LOG(LogTemp, Warning, TEXT("The character had a position or a velocity that is not a number: placed again."));
		Character->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		Respawn();
		return;
	}

	if (!bMenuConsidered)
	{
		bMenuConsidered = true;
		PlanetSticks::Start();
		PlanetKeys::Force(0);
		// The player's keys and look sensitivities; scripted runs keep the defaults they were written for.
		if (!FApp::IsUnattended()) FPlanetMenu::LoadSettings();
		int32 Quality = int32(PlanetQuality::Current());
		if (FParse::Value(FCommandLine::Get(), TEXT("PlanetQuality="), Quality) || FApp::IsUnattended()) PlanetQuality::Apply(PlanetQuality::Clamped(Quality));
		if (FPlanetMenu::ShouldShow(FCommandLine::Get(), GetWorld()->URL.GetOption(TEXT("Seed="), nullptr), FApp::IsUnattended()))
		{
			OpenMenu(PC, EPlanetPage::Main);
		}
	}
	AdaptInputToKeyboard(PC);
	UPlanetSmoothView::Of(PC);   // there from the start: it carries over the first change of view as well
	LeaveMarks();
	TickCarDash(DeltaTime);
	UpdateHair();
	UpdateWind(DeltaTime);
	UpdateRipples();
	UpdateWake();
	UpdateParting();
	ClearView(PC);
	if (Outfit)
	{
		// Water holds cloth far more than air, and carries it.
		const PlanetHair::EMedium Around = Medium();
		const PlanetHair::FForces Pull = PlanetHair::Forces(Around, FVector::ZeroVector, FVector::ZeroVector);
		Outfit->Air.Gravity = Pull.Gravity * Planet->GetGravityShare();
		if (Around == PlanetHair::EMedium::Vacuum && Action != EPlanetAction::Space) Outfit->Air.Gravity = FVector(0.0, 0.0, -980.0 * Planet->GetGravityShare());
		Outfit->bSuited = Around == PlanetHair::EMedium::Vacuum;
		// Long hair does not fit in a helmet.
		// Nor does anything on the head belong in the view of one who looks through its eyes.
		const APlanetCraft* Boarded = Action == EPlanetAction::Driving ? Cast<APlanetCraft>(Vehicle) : nullptr;
		Outfit->bEyes = Boarded && Boarded->IsInside();
		Outfit->bBareHead = Action == EPlanetAction::Driving && Vehicle && !Boarded;   // the sports car and the buggy are low
		const bool bLoose = !Outfit->IsSuit() && !Outfit->bEyes;
		if (Hair.IsValid() && Hair->IsVisible() != bLoose) Hair->SetVisibility(bLoose);
		Outfit->Air.Density = Around == PlanetHair::EMedium::Vacuum ? 0.0 : Around == PlanetHair::EMedium::Water ? 30.0 : 1.0;
		Outfit->Air.Flow = Around == PlanetHair::EMedium::Air ? WindHere() : FVector::ZeroVector;
	}
	PlanetActions::Watch(PC);
	const APlanetCraft* Steered = Action == EPlanetAction::Driving ? Cast<APlanetCraft>(Vehicle) : nullptr;
	const FPlanetIntent In = UPlanetInput::Read(PC, Steered ? Steered->GetWay() : Action == EPlanetAction::Driving ? EPlanetWay::Road : EPlanetWay::Foot);
	const bool bShip = Steered && Steered->Kind == EPlanetCraftKind::Hybrid;
	if (Action == EPlanetAction::Driving && !Steered) SteerCar(PC);
	const bool bInteract = In.bInteractPressed;
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Home)) Respawn();
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::NewPlanet))
	{
		NewPlanet(FMath::RandRange(1, 999999));
	}
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Menu) || (!Map.IsOpen() && PC->WasInputKeyJustPressed(EKeys::Escape))) OpenMenu(PC, EPlanetPage::Pause);
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Orbit, bShip)) SetOrbitView(!bOrbit);
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Course, bShip)) TakeCourse(PC);
	// Aboard the shoulder is full power: the pad opens it on foot only.
	if (!Menu.IsOpen() && (PC->WasInputKeyJustPressed(PlanetActions::Key(PlanetActions::EAct::Map, false))
		|| (Action != EPlanetAction::Driving && PlanetActions::Pressed(PC, PlanetActions::EAct::Map, bShip)))) ShowMap(!Map.IsOpen());
	const bool bAskedOut = UseCockpit(PC, In);
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Lights, bShip))
	{
		// From inside, by the button: it shows.
		if (APlanetCraft* Craft = Cast<APlanetCraft>(Vehicle); Craft && !(Craft->IsInside() && Craft->GetCockpit())) Craft->SetLights(!Craft->HasLights());
	}
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::View))
	{
		if (APlanetCraft* Craft = Cast<APlanetCraft>(Vehicle))
		{
			// A plain cut: going there would take the eye through the hull.
			if (UPlanetSmoothView* View = UPlanetSmoothView::Of(PC)) View->Ease(0.0);
			Craft->SetInside(!Craft->IsInside());
		}
	}
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Help)) Hud.ToggleHelp();
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Rate)) FPlanetMenu::ShowRate(!FPlanetMenu::ShowsRate());
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Sync)) FPlanetMenu::ToggleVSync();
	if (Outfit && PlanetActions::Pressed(PC, PlanetActions::EAct::Outfit, bShip)) Outfit->Next();
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Info)) CVarInfo->Set(CVarInfo.GetValueOnGameThread() ? 0 : 1, ECVF_SetByConsole);

	if (Pass.IsOn() && Action != EPlanetAction::Pass) Pass.End(*Character);   // sent elsewhere, limp or aboard
	Planet->bHoldStill = Action == EPlanetAction::Pass;

	if (Action == EPlanetAction::Driving)
	{
		if (!Vehicle || bInteract || bAskedOut) ExitVehicle();
		else UpdateDrift(In.bJump, DeltaTime);
	}
	else if (bOrbit)
	{
		UpdateOrbit(PC, DeltaTime);
	}
	else
	{
		// In the air the same button is the handle of the parachute, unless a machine is there to catch.
		const bool bAloft = Action == EPlanetAction::Parachute || Action == EPlanetAction::Space || (Action == EPlanetAction::None && Character->GetCharacterMovement()->IsFalling());
		if (bInteract && bAloft && (Action == EPlanetAction::Parachute || !NearestVehicle()) && ToggleParachute()) {}
		else if (bInteract && !(Gear && Gear->Gather())) Board(NearestVehicle());
		else if (Boarding.IsValid()) UpdateBoarding(In, DeltaTime);
		if (PlanetActions::Pressed(PC, PlanetActions::EAct::Ragdoll)) ToggleRagdoll();

		UCharacterMovementComponent* Move = Character->GetCharacterMovement();
		if (Action == EPlanetAction::Pass)
		{
			FallSpeed = 0.0;
			if (!Pass.Update(*Character, In.Move.Size() > 0.3, DeltaTime)) Action = EPlanetAction::None;
		}
		else if (Action != EPlanetAction::Driving && Action != EPlanetAction::Ragdoll && Action != EPlanetAction::Parachute)
		{
			// A hard landing knocks the character down.
			const double Falling = Move->IsFalling() ? -Move->Velocity.Z : 0.0;
			if (Falling == 0.0 && FallSpeed > 1700.0 && Action == EPlanetAction::None) ToggleRagdoll();
			FallSpeed = Falling;

			UpdateSpace(In, PC, DeltaTime);
			if (Action != EPlanetAction::Space)
			{
				if (Action == EPlanetAction::None && In.bCrouchPressed) StartSlide();
				if (Action == EPlanetAction::Slide) UpdateSlide(In, DeltaTime);
				UpdateSwim(In, PC, DeltaTime);
				TurnFromWall(DeltaTime);
				if (!TryPass(In) && !TryWallBounce(In) && (Action == EPlanetAction::None || Action == EPlanetAction::Climb)) UpdateClimb(In, DeltaTime);
			}
		}
		else if (Action == EPlanetAction::Ragdoll)
		{
			ActionTime += DeltaTime;
			UpdateRagdoll();
		}

		// Safety net: never drop below the terrain, or below the floor of a cave.
		const double HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const double Feet = Planet->AltitudeAt(Character->GetActorLocation()) - HalfHeight;
		const double Ground = Planet->FloorAt(Character->GetActorLocation());
		if (Action != EPlanetAction::Ragdoll && Feet < Ground - 150.0)
		{
			const FVector Up = Planet->UpAt(Character->GetActorLocation());
			Character->SetActorLocation(Character->GetActorLocation() + Up * (Ground - Feet + 40.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	if (Action == EPlanetAction::Driving || Action == EPlanetAction::Space || Action == EPlanetAction::Ragdoll)
	{
		// UpdateSwim does not run here: aboard and in the suit there is air, a limp body under the sea has none.
		bUnderwater = Action == EPlanetAction::Ragdoll && Planet->IsUnderSea(Character->GetActorLocation());
		Breath = PlanetMoves::Breathe(Breath, bUnderwater, DeltaTime);
	}
	UseGear(PC, In, DeltaTime);
	UpdateParachute(In, DeltaTime);
	PoseRider(DeltaTime);
	PoseSwimmer(DeltaTime);
	FVector Eye;
	FRotator Unused;
	PC->GetPlayerViewPoint(Eye, Unused);
	const bool bEyeUnder = Planet->IsUnderSea(Eye);
	if (Underwater) Underwater->BlendWeight = bEyeUnder ? 1.f : 0.f;
	// Strands leave no depth behind: the water pass would wash them away as something far off. Cards do.
	const bool bCards = bEyeUnder || PlanetQuality::HairCards();
	if (Hair.IsValid() && Hair->bUseCards != bCards) Hair->SetUseCards(bCards);
	UpdateAmbience(Eye, bEyeUnder, PC);

	UpdateHud(PC);
}

void UPlanetCharacterComponent::UseGear(const APlayerController* PC, const FPlanetIntent& In, float Dt)
{
	if (!Gear) return;
	const bool bOnFoot = (Action == EPlanetAction::None || Action == EPlanetAction::Slide) && !bOrbit;
	const bool bFree = bOnFoot && Action == EPlanetAction::None && !Boarding.IsValid() && !Menu.IsOpen() && !Map.IsOpen();
	if (bFree)
	{
		if (PlanetActions::Pressed(PC, PlanetActions::EAct::Gear)) Gear->Next();
		if (PlanetActions::LampPressed(PC)) Gear->SetLamp(!Gear->HasLamp());
		if (In.bModePressed) Gear->Kindle();
	}
	const PlanetWetness::FExposure& Air = Planet->Air;
	Gear->Step(*Planet, PC, bOnFoot, bFree, Air.Rain * (1.f - Air.Shelter), Dt);
}

void UPlanetCharacterComponent::UpdateHair()
{
	ACharacter* Character = GetCharacter();
	if (!Hair.IsValid())
	{
		// The visible character (a MetaHuman) is a child actor spawned after play starts.
		TArray<AActor*> Visuals;
		Character->GetAttachedActors(Visuals, true, true);
		Visuals.Add(Character);
		for (AActor* Visual : Visuals)
		{
			TInlineComponentArray<UGroomComponent*> Grooms(Visual);
			for (UGroomComponent* Groom : Grooms)
			{
				if (Groom->GetName() != TEXT("Hair")) continue;
				UGroomAsset* Asset = LoadObject<UGroomAsset>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/Hair/Hair_Long.Hair_Long"));
				UGroomBindingAsset* Binding = LoadObject<UGroomBindingAsset>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/Hair/Hair_Long_Binding.Hair_Long_Binding"));
				if (!Asset || !Binding) return;
				// Overriding the air flow overrides the whole material: start from the asset's own.
				if (Asset->GetHairGroupsPhysics().Num() > 0)
				{
					const FHairGroupsPhysics& Physics = Asset->GetHairGroupsPhysics()[0];
					FHairSimulationConstraints& To = Groom->SimulationSettings.MaterialConstraints;
					const auto& From = Physics.MaterialConstraints;
					To.BendDamping = From.BendConstraint.BendDamping;
					To.BendStiffness = From.BendConstraint.BendStiffness;
					To.StretchDamping = From.StretchConstraint.StretchDamping;
					To.StretchStiffness = From.StretchConstraint.StretchStiffness;
					To.StaticFriction = From.CollisionConstraint.StaticFriction;
					To.KineticFriction = From.CollisionConstraint.KineticFriction;
					To.StrandsViscosity = From.CollisionConstraint.StrandsViscosity;
					To.CollisionRadius = From.CollisionConstraint.CollisionRadius;
				}
				// Overridden settings only simulate with this flag, and it must be set before the asset.
				Groom->SimulationSettings.bOverrideSettings = true;
				Groom->SimulationSettings.SolverSettings.bEnableSimulation = true;
				Groom->SimulationSettings.SimulationSetup.LocalBone = TEXT("head");
				Groom->SimulationSettings.SimulationSetup.TeleportDistance = 300.f;
				Groom->SetGroomAsset(Asset, Binding);
				// The strands rest on the shoulders and back, not only on the skull.
				TInlineComponentArray<USkeletalMeshComponent*> Meshes(Visual);
				for (USkeletalMeshComponent* Mesh : Meshes)
				{
					if (Mesh->GetPhysicsAsset()) Groom->AddCollisionComponent(Mesh);
				}
				Groom->AddCollisionComponent(Character->GetMesh());
				Groom->ResetSimulation();
				Hair = Groom;
			}
		}
		if (!Hair.IsValid()) return;
	}

	const bool bSimulate = CVarHairSimulation.GetValueOnGameThread() != 0 && !PlanetQuality::HairCards();
	if (Hair->SimulationSettings.SolverSettings.bEnableSimulation != bSimulate) Hair->SetEnableSimulation(bSimulate);
	using namespace PlanetHair;
	const FForces Flow = Forces(Medium(), WindHere(), Character->GetVelocity());
	FHairSimulationSettings& Settings = Hair->SimulationSettings;
	Settings.ExternalForces.GravityVector = Medium() == EMedium::Vacuum && Action != EPlanetAction::Space
		? FVector(0.0, 0.0, -980.0 * Planet->GetGravityShare()) : Flow.Gravity * Planet->GetGravityShare();
	Settings.ExternalForces.AirDrag = Flow.AirDrag;
	Settings.ExternalForces.AirVelocity = Flow.AirVelocity;
}

FVector UPlanetCharacterComponent::WindHere() const
{
	return AirWind * (Planet && Planet->Sites ? Planet->Sites->GetAround().Outside : 1.0);
}

PlanetHair::EMedium UPlanetCharacterComponent::Medium() const
{
	using PlanetHair::EMedium;
	return Action == EPlanetAction::Driving ? EMedium::Cabin
		: Action == EPlanetAction::Space || (Planet && !Planet->GetShape().HasAir()) ? EMedium::Vacuum
		: bUnderwater ? EMedium::Water : EMedium::Air;
}

void UPlanetCharacterComponent::UpdateAmbience(const FVector& Eye, bool bEyeUnder, const APlayerController* PC)
{
	if (!Ambience)
	{
		Ambience = NewObject<UPlanetAmbience>(GetOwner());
		Ambience->bAllowSpatialization = false;
		Ambience->RegisterComponent();
		Ambience->Start();
	}
	PlanetAmbience::FSurroundings Around;
	// The ears are where the camera is: under water as soon as it dips, whatever the body does.
	Around.Medium = bEyeUnder ? PlanetHair::EMedium::Water
		: Medium() == PlanetHair::EMedium::Water ? PlanetHair::EMedium::Air : Medium();
	Around.WindSpeed = float(AirWind.Size());
	Around.ListenerSpeed = PC->GetPawn() ? float(PC->GetPawn()->GetVelocity().Size()) : 0.f;
	Around.Altitude = Planet->AltitudeAt(Eye);
	Around.GroundHeight = Planet->GroundAt(Eye);
	const FVector Below = Planet->DirectionAt(Eye);
	const FPlanetShape& Shape = Planet->GetShape();
	const FLinearColor Matter = Shape.Weights(Below, Around.GroundHeight, 1.0);
	Around.Biome = Shape.Biome(Below, Around.GroundHeight, Matter);
	if (Planet->Sites)
	{
		Around.Outside = float(Planet->Sites->GetAround().Outside);
		Around.Damp = float(Planet->Sites->GetAround().Damp);
		Around.Stream = float(Planet->Sites->GetAround().Stream);
	}
	PlanetAmbience::FLevels Heard = PlanetAmbience::Levels(Around);
	if (const float Roar = Planet->SurgeRoar(Eye) * Around.Outside; Roar > 0.f)
	{
		// A tsunami is heard before it is seen: a long low thunder.
		Heard.Surf = FMath::Max(Heard.Surf, Roar);
		Heard.Deep = FMath::Max(Heard.Deep, 0.8f * Roar);
	}
	Ambience->SetLevels(Heard);

	PlanetWeather::FState Weather = PlanetWeather::At(Shape.Seed, GetWorld()->GetTimeSeconds(), Below,
		Shape.Climate(Below, Around.GroundHeight), Around.Biome);
	Weather = PlanetWeather::OnWorld(Weather, Shape);
	switch (CVarWeather.GetValueOnGameThread())
	{
	case 0: Weather = {}; break;
	case 1: Weather = { 1.f, 1.f, 0.f, 0.3f }; break;
	case 2: Weather = { 1.f, 0.f, 1.f, 0.3f }; break;
	case 3: Weather = { 0.8f, 0.f, 0.f, 1.f }; break;
	case 4: Weather = { 1.f, 1.f, 0.f, 0.15f, 1.f }; break;
	case 5: Weather = { 1.f, 0.f, 1.f, 0.4f, 1.f }; break;
	}
	if (!Sky)
	{
		Sky = NewObject<UPlanetSky>(GetOwner());
		Sky->RegisterComponent();
		Planet->SkyView = Sky;
	}
	const float Height = Around.Altitude - FMath::Max(0.f, Around.GroundHeight);
	Sky->SunShare = Planet->Systems ? Planet->Systems->GetSunShare() : 1.f;
	Sky->WhiteGround = Around.Biome == EPlanetBiome::Snow || Around.Biome == EPlanetBiome::Glacier ? 1.f : 0.f;
	Sky->SnowInGround = Matter.A;
	// Under the ground the eye stays with the dark: the meter does not open as it does under trees.
	const float DayIn = Planet->Sites ? float(Planet->Sites->GetDaylight()) : 1.f;
	Sky->AtGround = bEyeUnder ? 0.f : DayIn * (1.f - FMath::SmoothStep(20000.f, 200000.f, Height));
	Sky->FogStart = Planet->Sites ? float(Planet->Sites->GetAround().FogStart) : 0.f;
	Sky->FogShare = Planet->Sites ? float(Planet->Sites->GetAround().Outside) : 1.f;
	Sky->Apply(Weather, Eye.Z - Height, { Height, Around.Altitude, Shape.Radius }, Around.Altitude < PlanetFog::Ceiling && !bEyeUnder, GetWorld()->GetDeltaSeconds());
	Planet->FollowClouds(Weather, Eye, GetWorld()->GetDeltaSeconds());
	Sky->Weather(Shape.Climate(Below, Around.GroundHeight).TemperatureC, Around.WindSpeed, GetWorld()->GetDeltaSeconds());
	Planet->Air = Sky->Air();
	Planet->ForcedWater = UPlanetSky::ForcedWater();
	Planet->ForcedSnow = UPlanetSky::ForcedSnow();
	UPlanetExposure::Watch(GetOwner(), Planet, PlanetWetness::EMatter::Cloth);
	UPlanetReentry::Watch(GetOwner(), Planet);
	if (bEyeUnder && WaterView)
	{
		// A flood is brown from within too.
		const float Mud = float(PlanetSurge::Mud(PlanetSurge::Get(), Below * Shape.Radius, GetWorld()->GetTimeSeconds(), -Around.GroundHeight, PlanetWaves::LongShare(Shape.Exposure(Below, Around.GroundHeight))));
		PlanetWater::FWater Water = FPlanetShape::WaterCoefficients(Shape.WaterLook(Below));
		Water.Absorption = FMath::Lerp(Water.Absorption, decltype(Water.Absorption)(0.0018f, 0.0022f, 0.0036f), Mud);
		Water.Scattering = FMath::Lerp(Water.Scattering, decltype(Water.Scattering)(0.0050f, 0.0041f, 0.0028f), Mud);
		WaterView->SetVectorParameterValue(TEXT("Absorption"), FLinearColor(Water.Absorption));
		WaterView->SetVectorParameterValue(TEXT("Scattering"), FLinearColor(Water.Scattering));
		WaterView->SetVectorParameterValue(TEXT("Up"), FLinearColor(FVector3f(Planet->UpAt(Eye))));
		WaterView->SetScalarParameterValue(TEXT("CameraDepth"), float(Planet->SeaHeightAt(Eye) - Planet->AltitudeAt(Eye)));
		WaterView->SetScalarParameterValue(TEXT("Sunlight"), Sky->Illuminance());
		const FVector ToSun = Sky->ToSun();
		WaterView->SetVectorParameterValue(TEXT("Sun"), FLinearColor(FVector3f(ToSun)));
		WaterView->SetVectorParameterValue(TEXT("EyeAt"), FLinearColor(FVector3f(Eye)));
		// Clouds spread the light: no net without a sun, nor when it only grazes the sea.
		const float Direct = (1.f - 0.9f * Sky->Shown().Cloud) * float(FMath::SmoothStep(0.05, 0.35, FVector::DotProduct(ToSun, Planet->UpAt(Eye))));
		WaterView->SetScalarParameterValue(TEXT("Caustics"), CVarCaustics.GetValueOnGameThread() != 0 ? Direct : 0.f);
	}

	if (!Drift)
	{
		Drift = NewObject<UPlanetDrift>(GetOwner());
		Drift->RegisterComponent();
	}
	// The sky is that of the camera: at the wheel the rider hears a cabin, but it rains around the machine all the same.
	const bool bOpenAir = !bEyeUnder && Shape.HasAir() && Action != EPlanetAction::Space;
	Drift->Show(*Planet, Eye, Around.Biome, bOpenAir && DayIn > 0.95f,
		AirWind, Sky->Shown().Rain);
	if (!Curl)
	{
		Curl = NewObject<UPlanetCurl>(GetOwner());
		Curl->RegisterComponent();
	}
	FVector Shore, Out;
	const bool bShore = Drift->GetShore(Shore, Out);
	Curl->Show(*Planet, Shore, Out, bShore);
	if (!Giants)
	{
		Giants = NewObject<UPlanetGiants>(GetOwner());
		Giants->RegisterComponent();
	}
	Giants->Show(*Planet, Eye);
	{
		// The band the sea keeps wet on what stands at its edge (build_wetness.py): height of the sea in the world under the eye, how fast the
		// round of the planet drops away from there, and as high as the crests reach.
		static const TCHAR* Path = TEXT("/Game/ProceduralPlanet/Explorer/MPC_PlanetWind.MPC_PlanetWind");
		const double High = Planet->AltitudeAt(Eye);
		const float Shown = Shape.IsDry() ? 0.f : float(1.0 - FMath::SmoothStep(20000.0, 60000.0, High));
		if (UMaterialParameterCollection* Set = LoadObject<UMaterialParameterCollection>(nullptr, Path))
			UKismetMaterialLibrary::SetVectorParameterValue(this, Set, TEXT("SeaLine"),
				FLinearColor(float(Eye.Z - High), float(0.5 / Shape.Radius), float(30.0 + 30.0 * PlanetWaves::WindGain(GetWorld()->GetTimeSeconds()) * PlanetWaves::SeaState()), Shown));
	}

	if (!Storms)
	{
		Storms = NewObject<UPlanetStorm>(GetOwner());
		Storms->RegisterComponent();
	}
	// Snow falls from storms too, without lightning.
	Storms->Show(*Planet, Eye, bOpenAir && Height < 200000.f ? Sky->Shown().Storm * float(FMath::SmoothStep(0.1f, 0.4f, Sky->Shown().Rain)) : 0.f, Around.Outside * DayIn,
		float(FMath::SmoothStep(-0.05, 0.3, Sky->SunUp(Planet->UpAt(Eye)))) * (1.f - 0.5f * Sky->Shown().Cloud));
	for (const UPlanetStorm::FThunder& T : Storms->Thunder)
	{
		const float Kept = FMath::Lerp(0.25f, 1.f, Around.Outside) * (Around.Medium == PlanetHair::EMedium::Water ? 0.2f : Around.Medium == PlanetHair::EMedium::Cabin ? 0.5f : 1.f);
		Ambience->Clap(float(T.After), T.Near, Kept);
	}
	Storms->Thunder.Reset();
	UpdateMotes(Eye, uint8(Around.Biome), bOpenAir, Height, Sky->Shown().Rain, Sky->Shown().Snow,
		bEyeUnder ? float(Planet->SeaHeightAt(Eye) - Planet->AltitudeAt(Eye)) : 0.f);
}

void UPlanetCharacterComponent::MarkSky(APlayerController* PC, const APlanetCraft* Ship, float Dt)
{
	const UPlanetSystemComponent* Space = Planet->Systems;
	const bool bShip = Action == EPlanetAction::Driving && Ship && Ship->Kind == EPlanetCraftKind::Hybrid;
	FString Name, Detail;
	FVector Way = FVector::ZeroVector;
	double Angle = 0.0;
	int32 What = INDEX_NONE;
	if (Space && !Space->IsLeaping() && (bShip || Action == EPlanetAction::Space))
	{
		FVector Eye;
		FRotator Look;
		PC->GetPlayerViewPoint(Eye, Look);
		const int32 Body = bShip && Ship->GetCourse() != INDEX_NONE ? Ship->GetCourse() : Space->Aimed(Eye, Look.Vector(), 8.0);
		const int32 Star = Body == INDEX_NONE && (!bShip || Ship->IsCosmic()) ? Space->AimedStar(Look.Vector(), 6.0) : INDEX_NONE;
		if (Body != INDEX_NONE)
		{
			const FVector To = Space->GetBodyCentre(Body) - Eye;
			const double Away = To.Size();
			What = Body;
			Way = To / FMath::Max(1.0, Away);
			Angle = FMath::Asin(FMath::Min(1.0, Space->GetBodyRadius(Body) / FMath::Max(1.0, Away)));
			Name = Space->GetBodyName(Body);
			Detail = Space->GetBodyKind(Body) + TEXT("  ") + PlanetHudModel::Number(FMath::Max(0.0, Away - Space->GetBodyRadius(Body)) / 1.0e5) + TEXT("\u00a0km");
		}
		else if (Star != INDEX_NONE)
		{
			What = 1000 + Star;
			Way = Space->GetStarDirection(Star);
			Name = Space->GetStarName(Star);
			Detail = FString(PlanetGalaxy::Sort(Space->GetStar(Star).Mass)) + TEXT("  ") + PlanetHudModel::Number(Space->GetStarDistance(Star)) + TEXT("\u00a0millions de km");
		}
	}
	if (Goal.IsSet() && GoalWorld != Planet->GetShape().Seed) Goal.Reset();
	if (What == INDEX_NONE && Goal.IsSet())
	{
		FVector Eye;
		FRotator Look;
		PC->GetPlayerViewPoint(Eye, Look);
		const FVector There = Planet->SurfacePoint(Goal->Dir, 250.f), To = There - Eye;
		// Along the ground while one is on it: the straight way goes through the planet.
		const double Along = FMath::Acos(FMath::Clamp(FVector::DotProduct(Goal->Dir, Planet->DirectionAt(Eye)), -1.0, 1.0)) * Planet->GetShape().Radius;
		if (Along < 1500.0) Goal.Reset();
		else
		{
			What = 600;
			// Below the horizon it is shown on it, that way.
			const FVector Up = Planet->UpAt(Eye), Level = FVector::VectorPlaneProject(To, Up).GetSafeNormal();
			Way = To.GetSafeNormal();
			if (FVector::DotProduct(Way, Up) < -0.05 && Along > 300000.0) Way = (Level - Up * 0.01).GetSafeNormal();
			Name = Goal->Name;
			Detail = PlanetMap::Distance(Along / 100.0);
		}
	}
	FVector2D At = FVector2D::ZeroVector;
	int32 Wide = 0, High = 0;
	PC->GetViewportSize(Wide, High);
	FVector Eye;
	FRotator Look;
	PC->GetPlayerViewPoint(Eye, Look);
	const bool bSeen = What != INDEX_NONE && Wide > 0 && High > 0 && FVector::DotProduct(Way, Look.Vector()) > 0.1 && PC->ProjectWorldLocationToScreen(Eye + Way * 1.0e5, At);
	const float View = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetFOVAngle() : 90.f;
	if (Gear && Gear->IsAiming())
	{
		// The sight of the bow: the same ring, small, where one looks.
		MarkAt = FVector2D(0.5, 0.5);
		Mark.Step(500, true, 0.012f, Dt);
		Hud.SetMark(MarkAt, Mark, TEXT(" "), FString());
		return;
	}
	const double Share = bSeen ? PlanetHudModel::RingShare(Angle, View, double(Wide) / High) : 0.0;
	Mark.Step(What, bSeen && Share > 0.0, float(Share), Dt);
	if (bSeen) MarkAt = At / FVector2D(Wide, High);
	Hud.SetMark(MarkAt, Mark, Name, Detail);
}

void UPlanetCharacterComponent::UpdateMotes(const FVector& Eye, uint8 Biome, bool bInAir, float HeightAboveGround, float Rain, float Snow, float Depth)
{
	using namespace PlanetMotes;
	if (!Motes)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Mote.M_Mote"));
		if (!Plane || !Material) return;
		Motes = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		Motes->SetStaticMesh(Plane);
		Motes->SetUsingAbsoluteLocation(true);
		Motes->SetUsingAbsoluteRotation(true);
		Motes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Motes->SetCastShadow(false);
		Motes->SetVisibleInRayTracing(false);
		// Specks too small to light anything: keep them out of Lumen and the distance fields.
		Motes->bAffectDynamicIndirectLighting = false;
		Motes->bAffectDistanceFieldLighting = false;
		MoteMaterial = UMaterialInstanceDynamic::Create(Material, Motes);
		Motes->SetMaterial(0, MoteMaterial);
		Motes->RegisterComponent();
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Count);
		Motes->AddInstances(Hidden, false, true);
	}

	const bool bOpen = CVarMotes.GetValueOnGameThread() != 0 && bInAir && Depth <= 0.f;
	const ACharacter* Character = GetCharacter();
	const APawn* Mover = Action == EPlanetAction::Driving && Vehicle ? Vehicle.Get() : Cast<APawn>(GetOwner());

	// Nothing falls through a hill, a rock or a roof: each column of air has its lowest open sky.
	const EKind Drifting = KindFor(EPlanetBiome(Biome));
	// Far above the ground there is no roof left to look for.
	const bool bHigh = HeightAboveGround > 6000.f;
	if (bOpen && !bHigh)
	{
		if (FVector::DistSquared(Eye, SkylineEye) > FMath::Square(3000.0)) Skyline.Forget();
		SkylineEye = Eye;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(MoteRoof), false, GetOwner());
		Query.AddIgnoredActor(Mover);   // the machine one drives does not leave its roof behind on the road
		const bool bBuilt = Rain > 0.01f || Snow > 0.01f;
		Skyline.Refresh(Eye, [&](const FVector& At)
		{
			double Top = At.Z + Planet->GroundAt(At) - Planet->AltitudeAt(At);
			FHitResult Hit;
			const FVector From(At.X, At.Y, FMath::Max(Top, At.Z) + 3000.0);
			if (bBuilt && GetWorld()->LineTraceSingleByChannel(Hit, From, FVector(At.X, At.Y, FMath::Max(Top, At.Z - 1500.0)), ECC_Visibility, Query)) Top = FMath::Max(Top, Hit.ImpactPoint.Z);
			return Top;
		});
	}

	// Rain, snow and leaves: the graphics card's (T302).
	if (!Precipitation)
	{
		Precipitation = NewObject<UPlanetFalling>(GetOwner());
		Precipitation->RegisterComponent();
	}
	UPlanetFalling::FAir Air;
	// As high as the clouds they fall from.
	const float Under = 1.f - FMath::SmoothStep(70000.f, 110000.f, HeightAboveGround);
	// In the snows a few flakes always hang in the air.
	const float Flakes = FMath::Max(Snow, Drifting == EKind::Snow ? 0.06f : 0.f);
	Air.Kind = !bOpen ? PlanetFalling::EKind::None : Rain >= Flakes ? PlanetFalling::EKind::Rain : PlanetFalling::EKind::Snow;
	Air.Amount = FMath::Max(Rain, Flakes) * Under;
	Air.Wind = AirWind;
	Air.Leaves = bOpen ? PlanetFalling::LeavesIn(EPlanetBiome(Biome), Air.Wind.Size()) : 0.f;
	Air.Eye = Eye;
	Air.EyeSpeed = Mover ? Mover->GetVelocity() : FVector::ZeroVector;
	Air.bHigh = bHigh;
	if (Mover && Mover != Character)
	{
		FVector Middle, Half;
		Mover->GetActorBounds(true, Middle, Half);
		Air.Shelter = Middle;
		Air.ShelterSize = float(FMath::Min(Half.GetMin() * 1.1, 400.0));
	}
	Precipitation->Show(Air, Skyline);

	const EKind Kind = CVarMotes.GetValueOnGameThread() == 0 ? EKind::None : Depth > 0.f ? EKind::Marine
		: bInAir && !bHigh && Rain < 0.15f && Drifting == EKind::Pollen ? EKind::Pollen : EKind::None;
	Motes->SetVisibility(Kind != EKind::None);
	if (Kind == EKind::None) return;

	const float Size = Kind == EKind::Marine ? 0.013f : 0.014f;   // of the unit plane (1 m)
	MoteMaterial->SetVectorParameterValue(TEXT("Colour"), Kind == EKind::Marine ? FLinearColor(0.8f, 0.8f, 0.7f) : FLinearColor(0.75f, 0.65f, 0.25f));

	const double Time = GetWorld()->GetTimeSeconds();
	// The sea carries its specks far slower than the wind does.
	MotesCarried += AirWind * (WindDrag * (Kind == EKind::Marine ? 0.03 : 1.0) * GetWorld()->GetDeltaSeconds());
	MotesWere.SetNumZeroed(Count);
	const double Clear = Kind == EKind::Marine ? 60.0 : Clearance;
	TArray<FTransform> Transforms;
	Transforms.Reserve(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Place = Position(Kind, i, Time, Eye, MotesCarried);
		// One that leaves by a side of the box comes back by the other: hidden for that frame, or it draws a streak across the picture.
		const bool bCameRound = FVector::DistSquared(Place, MotesWere[i]) > FMath::Square(200.0);
		MotesWere[i] = Place;
		if (bCameRound || (Kind != EKind::Marine && i >= Count / 2) || FVector::DistSquared(Place, Eye) < FMath::Square(Clear)
			|| (Kind == EKind::Marine ? Place.Z - Eye.Z > Depth - 20.0 : Place.Z < Skyline.Over(Place)))
		{
			Transforms.Emplace(FQuat::Identity, Place, FVector::ZeroVector);
			continue;
		}
		const float Spin = float(Time) * (40.f + i % 90) + i * 37.f;
		// Under water, many fine grains and a few flakes.
		const float Own = Kind == EKind::Marine ? Size * (0.35f + 0.9f * FMath::Pow(float(i % 97) / 96.f, 4.f)) : Size;
		Transforms.Emplace(FRotator(Spin, i * 53.f, Spin * 0.6f), Place, FVector(Own));
	}
	// Not "mark the render state dirty": that makes the whole proxy anew, and now and then the engine then reads the
	// instances while its own task is still writing them (assertion in InstanceDataSceneProxy.h, 2026-12-20).
	Motes->BatchUpdateInstancesTransforms(0, Transforms, true, false, true);
}

void UPlanetCharacterComponent::UpdateWind(float Dt)
{
	const float Storm = Sky ? Sky->Shown().Storm : 0.f;
	AirWind = Planet && Planet->GetShape().HasAir() ? PlanetStorm::Wind(GetWorld()->GetTimeSeconds(), Storm) : FVector::ZeroVector;
	// The sea takes minutes to rise and to lie down again.
	PlanetWaves::SetSeaState(FMath::Lerp(PlanetWaves::SeaState(), 1.0 + 0.75 * Storm, FMath::Min(1.0, Dt / 60.0)));
	if (!WindParameters)
	{
		WindParameters = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MPC_PlanetWind.MPC_PlanetWind"));
		if (!WindParameters) return;
	}
	const FVector Wind = AirWind;
	const double Bent = PlanetStorm::Bend(Wind.Size());
	// Integrated, so that gust fronts never jump when the strength changes.
	GustTravel += Bent * 390.0 * Dt;

	const ACharacter* Character = GetCharacter();
	const bool bDriving = Action == EPlanetAction::Driving && Vehicle;
	const FVector Walker = bDriving ? Vehicle->GetActorLocation()
		: Character->GetActorLocation() - FVector(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());

	auto Scalar = [this](const TCHAR* Name, double Value) { UKismetMaterialLibrary::SetScalarParameterValue(this, WindParameters, Name, float(Value)); };
	auto Vector = [this](const TCHAR* Name, const FVector& Value) { UKismetMaterialLibrary::SetVectorParameterValue(this, WindParameters, Name, FLinearColor(Value)); };
	Scalar(TEXT("Enabled"), 1.0);
	Scalar(TEXT("Strength"), Bent);
	Scalar(TEXT("SeaState"), PlanetWaves::SeaState());
	Scalar(TEXT("Travel"), GustTravel);
	Scalar(TEXT("Radius"), bDriving ? 320.0 : 90.0);
	Vector(TEXT("Direction"), Wind.GetSafeNormal());
	Vector(TEXT("Walker"), Walker);
}

bool UPlanetCharacterComponent::IsWorn(const UPrimitiveComponent& Part, const USceneComponent* Body)
{
	return !Part.IsUsingAbsoluteLocation() && Part.GetAttachmentRoot() == Body;
}

void UPlanetCharacterComponent::ClearView(const APlayerController* PC)
{
	ACharacter* Character = GetCharacter();
	if (!PC || !PC->PlayerCameraManager || !Character || !Character->GetMesh()) return;
	const double Away = FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), Character->GetMesh()->GetSocketLocation(TEXT("head")));
	const bool bTight = PC->GetViewTarget() == Character && Away < (bTightView ? 75.0 : 60.0);
	if (bTight == bTightView) return;
	bTightView = bTight;
	if (bTight)
	{
		// The dressed body, its hair and its hat are an actor of their own, worn by the character.
		TArray<AActor*> Worn;
		Character->GetAttachedActors(Worn, true, true);
		Worn.Add(Character);
		for (AActor* Actor : Worn)
		{
			if (!Actor->IsOwnedBy(Character)) Actor->SetOwner(Character);
			TInlineComponentArray<UPrimitiveComponent*> Parts(Actor);
			for (UPrimitiveComponent* Part : Parts)
			{
				if (Part->bOwnerNoSee || !IsWorn(*Part, Character->GetRootComponent())) continue;
				Part->SetOwnerNoSee(true);
				OutOfView.Add(Part);
			}
		}
		return;
	}
	for (const TWeakObjectPtr<UPrimitiveComponent>& Part : OutOfView)
	{
		if (Part.IsValid()) Part->SetOwnerNoSee(false);
	}
	OutOfView.Reset();
}

void UPlanetCharacterComponent::UpdateRipples()
{
	if (!WindParameters || !Planet) return;
	const double Time = GetWorld()->GetTimeSeconds();
	const ACharacter* Character = GetCharacter();
	const FTransform& Home = Planet->GetActorTransform();
	const FVector Near = Character->GetActorLocation();

	auto Look = [&](const AActor* Body, double Size)
	{
		const FVector At = Body->GetActorLocation();
		if (FVector::DistSquared(At, Near) > FMath::Square(8000.0)) return;
		// Cheap first: most bodies are nowhere near the water.
		const double Altitude = Planet->AltitudeAt(At);
		const double Level = Planet->WaterLevelAt(At);
		if (Level < Planet->GroundAt(At) || FMath::Abs(Altitude - Level) > Size + 400.0) return;
		const FVector Up = Planet->UpAt(At);
		const double Water = Planet->SeaHeightAt(At);
		const FVector Velocity = Body->GetVelocity();
		const double Rising = FVector::DotProduct(Velocity, Up);
		// Under way a hull leaves a wake, not rings.
		if (Body != Character && (Velocity - Up * Rising).SizeSquared() > FMath::Square(350.0)) return;
		const FVector Surface = Planet->GetActorLocation() + Up * (Planet->Radius + Water);
		Ripples.Touch(Body->GetUniqueID(), Home.InverseTransformPositionNoScale(Surface), Altitude - Water, Size,
			(Velocity - Up * Rising).Size(), -Rising, Time);
	};
	if (!(Action == EPlanetAction::Driving && Vehicle)) Look(Character, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	for (const TWeakObjectPtr<AActor>& Rider : Planet->GetRiders())
	{
		const AActor* Body = Rider.Get();
		if (!Body || Body == Character) continue;
		FVector Origin, Extent;
		Body->GetActorBounds(true, Origin, Extent);
		Look(Body, FMath::Clamp(double(Extent.Z), 10.0, 400.0));
	}

	static const TArray<FName> Names = []()
	{
		TArray<FName> Out;
		for (int32 i = 0; i < FPlanetRipples::Count; ++i) Out.Add(*FString::Printf(TEXT("Ring%d"), i));
		return Out;
	}();
	for (int32 i = 0; i < FPlanetRipples::Count; ++i)
	{
		const FPlanetRipples::FRing& Ring = Ripples.Rings[i];
		const float W = FPlanetRipples::Pack(Ring, Time);
		if (W <= 0.f && Time - Ring.Born > FPlanetRipples::Life + 1.0) continue;   // already told once it was over
		const FVector World = Home.TransformPositionNoScale(Ring.Local);
		UKismetMaterialLibrary::SetVectorParameterValue(this, WindParameters, Names[i], FLinearColor(float(World.X), float(World.Y), float(World.Z), W));
	}
}

void UPlanetCharacterComponent::UpdateWake()
{
	if (!WindParameters || !Planet) return;
	const double Time = GetWorld()->GetTimeSeconds();
	const FTransform& Home = Planet->GetActorTransform();
	const APlanetCraft* Craft = Action == EPlanetAction::Driving ? Cast<APlanetCraft>(Vehicle) : nullptr;
	if (Craft && Craft != WakeOf.Get())
	{
		WakeOf = Vehicle;
		// The hull alone: the whole actor counts its camera and what hangs from it.
		const UStaticMeshComponent* Hull = Craft->FindComponentByClass<UStaticMeshComponent>();
		const FVector Half = Hull && Hull->GetStaticMesh() ? Hull->GetStaticMesh()->GetBounds().BoxExtent * Hull->GetComponentScale() : FVector(200.0, 90.0, 60.0);
		Wake.HalfLength = FMath::Clamp(Half.X, 50.0, 1500.0);
		Wake.HalfBeam = FMath::Clamp(Half.Y * 0.8, 30.0, 500.0);
		Wake.Leave();
	}
	bool bAfloat = false;
	if (Craft)
	{
		const FVector At = Craft->GetActorLocation();
		const FVector Up = Planet->UpAt(At);
		const double Over = Planet->AltitudeAt(At) - Planet->WaterLevelAt(At);
		// Cheap first: most of the time there is no water anywhere near.
		if (FMath::Abs(Over) < 500.0 && Planet->WaterLevelAt(At) > Planet->GroundAt(At) && FMath::Abs(Planet->AltitudeAt(At) - Planet->SeaHeightAt(At)) < 130.0)
		{
			const FVector Along = FVector::VectorPlaneProject(Craft->GetActorForwardVector(), Up).GetSafeNormal();
			const FVector Stern = At - Along * Wake.HalfLength;
			Wake.Step(Home.InverseTransformPositionNoScale(Stern), FVector::VectorPlaneProject(Craft->GetVelocity(), Up).Size(), Time);
			bAfloat = true;
		}
	}
	if (!bAfloat) Wake.Leave();
	const bool bWasDrawn = Wake.Points.Num() > 0;
	Wake.Age(Time);
	if (!bWasDrawn) return;

	static const TArray<FName> Names = []()
	{
		TArray<FName> Out;
		for (int32 i = 0; i < FPlanetWake::Count; ++i) Out.Add(*FString::Printf(TEXT("Wake%d"), i));
		return Out;
	}();
	FBox Around(ForceInit);
	for (int32 i = 0; i < FPlanetWake::Count; ++i)
	{
		FLinearColor Told(0.f, 0.f, 0.f, 0.f);
		if (Wake.Points.IsValidIndex(i))
		{
			const FVector World = Home.TransformPositionNoScale(Wake.Points[i].Local);
			Around += World;
			Told = FLinearColor(float(World.X), float(World.Y), float(World.Z), FPlanetWake::Pack(Wake.Points[i], Time));
		}
		UKismetMaterialLibrary::SetVectorParameterValue(this, WindParameters, Names[i], Told);
	}
	const FVector Middle = Around.IsValid ? Around.GetCenter() : FVector::ZeroVector;
	const double Reach = Around.IsValid ? Around.GetExtent().Size() * (1.0 + Wake.Opening()) + 2.0 * Wake.HalfLength + 1500.0 : 0.0;
	UKismetMaterialLibrary::SetVectorParameterValue(this, WindParameters, TEXT("WakeBound"), FLinearColor(float(Middle.X), float(Middle.Y), float(Middle.Z), float(Reach)));
	UKismetMaterialLibrary::SetVectorParameterValue(this, WindParameters, TEXT("WakeHull"),
		FLinearColor(float(Wake.HalfBeam), float(Wake.HalfLength), float(Wake.Opening()), float(FPlanetWake::Life)));
}

static TAutoConsoleVariable<int32> CVarParting(TEXT("planet.Parting"), 1,
	TEXT("Plants give way to bodies. 0: they do not. 2: every patch in use around the player, to measure the worst cost."));

void UPlanetCharacterComponent::UpdateParting()
{
	if (!WindParameters || !Planet) return;
	const double Time = GetWorld()->GetTimeSeconds();
	const ACharacter* Character = GetCharacter();
	const FTransform& Home = Planet->GetActorTransform();
	const bool bDriving = Action == EPlanetAction::Driving && Vehicle;
	const FVector Near = bDriving ? Vehicle->GetActorLocation() : Character->GetActorLocation();

	auto Stand = [&](const AActor* Body, const FVector& At, double Below, double Reach)
	{
		const double Ground = Planet->GroundAt(At);
		if (Planet->AltitudeAt(At) - Below - Ground > 60.0) return;   // in the air, or on something
		const FVector Foot = Planet->GetActorLocation() + Planet->UpAt(At) * (Planet->Radius + Ground);
		Parting.Touch(Body->GetUniqueID(), Home.InverseTransformPositionNoScale(Foot), Reach, Time);
	};
	if (!bDriving) Stand(Character, Near, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), 90.0);
	TArray<APawn*> Fleet = Planet->GetVehiclePawns();
	Fleet.RemoveAll([&](const APawn* Pawn) { return !Pawn || FVector::DistSquared(Pawn->GetActorLocation(), Near) > FMath::Square(6000.0); });
	Fleet.Sort([&](const APawn& A, const APawn& B) { return FVector::DistSquared(A.GetActorLocation(), Near) < FVector::DistSquared(B.GetActorLocation(), Near); });
	// Half of the patches at most are held by bodies: the others are for what moves.
	for (int32 i = 0; i < FMath::Min(Fleet.Num(), FPlanetParting::Count / 2); ++i)
	{
		FVector Origin, Extent;
		Fleet[i]->GetActorBounds(true, Origin, Extent);
		Stand(Fleet[i], Origin, Extent.Z, FMath::Clamp((Extent.X + Extent.Y) * 0.5 + 60.0, 90.0, 350.0));
	}
	Parting.Step(Time);

	static const TArray<FName> Names = []()
	{
		TArray<FName> Out;
		for (int32 i = 0; i < FPlanetParting::Count; ++i) Out.Add(*FString::Printf(TEXT("Part%d"), i));
		return Out;
	}();
	for (int32 i = 0; i < FPlanetParting::Count; ++i)
	{
		FPlanetParting::FPatch Patch = Parting.Patches[i];
		const int32 Wanted = CVarParting.GetValueOnGameThread();
		if (Wanted == 0) Patch.Radius = 0.0;
		if (Wanted == 2)
		{
			Patch.Radius = 200.0;
			Patch.bHeld = true;
			Patch.Local = Home.InverseTransformPositionNoScale(Near + FVector(FMath::Cos(i * 0.52), FMath::Sin(i * 0.52), 0.0) * 500.0);
		}
		const FVector World = Home.TransformPositionNoScale(Patch.Local);
		UKismetMaterialLibrary::SetVectorParameterValue(this, WindParameters, Names[i], FLinearColor(float(World.X), float(World.Y), float(World.Z), FPlanetParting::Pack(Patch, Time)));
	}
}

void UPlanetCharacterComponent::LiftTo(float Altitude)
{
	ACharacter* Character = GetCharacter();
	if (!Character || !Planet) return;
	const FVector Up = Planet->UpAt(Character->GetActorLocation());
	Character->SetActorLocation(Planet->GetActorLocation() + Up * (Planet->Radius + Altitude), false, nullptr, ETeleportType::TeleportPhysics);
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}

void UPlanetCharacterComponent::TakeCourse(APlayerController* PC, bool bAlongNose)
{
	APlanetCraft* Ship = Cast<APlanetCraft>(Vehicle);
	if (!Ship || !Planet->Systems) return;
	if (Ship->GetCourse() != INDEX_NONE)
	{
		Ship->SetCourse(INDEX_NONE);
		return;
	}
	FVector Eye;
	FRotator Look;
	PC->GetPlayerViewPoint(Eye, Look);
	if (bAlongNose) Look = Ship->GetActorRotation();   // the eyes are on the button
	const int32 World = Planet->Systems->Aimed(Eye, Look.Vector(), 8.0);
	if (World != INDEX_NONE) Ship->SetCourse(World);
	else if (Ship->IsCosmic()) Planet->Systems->Leap(Planet->Systems->AimedStar(Look.Vector(), 6.0));
}

bool UPlanetCharacterComponent::UseCockpit(APlayerController* PC, const FPlanetIntent& In)
{
	using PlanetCockpit::EButton;
	APlanetCraft* Ship = Action == EPlanetAction::Driving ? Cast<APlanetCraft>(Vehicle) : nullptr;
	UPlanetCockpitView* Cockpit = Ship && Ship->IsInside() ? Ship->GetCockpit() : nullptr;
	if (!Cockpit) return false;
	// A key does what its button does: the button shows it.
	if (In.bModePressed) Cockpit->Press(int32(EButton::Flight));
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Course)) Cockpit->Press(int32(EButton::Course));
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Lights, true)) PushButton(int32(EButton::Lights));
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Holo, true)) PushButton(int32(EButton::Holo));
	if (PlanetActions::Pressed(PC, PlanetActions::EAct::Range, true)) PushButton(int32(EButton::Range));
	const int32 Aim = Cockpit->GetAimed();
	if (Aim == INDEX_NONE || Menu.IsOpen() || !PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) return false;
	return PushButton(Aim);
}

bool UPlanetCharacterComponent::PushButton(int32 Button)
{
	using PlanetCockpit::EButton;
	APlanetCraft* Ship = Cast<APlanetCraft>(Vehicle);
	UPlanetCockpitView* Cockpit = Ship ? Ship->GetCockpit() : nullptr;
	if (!Cockpit || Button < 0 || Button >= PlanetCockpit::Buttons) return false;
	Cockpit->Press(Button);
	switch (EButton(Button))
	{
	case EButton::Flight: Ship->AskMode(); break;
	case EButton::Course: TakeCourse(GetPlayer(), true); break;
	case EButton::Lights: Ship->SetLights(!Ship->HasLights()); break;
	case EButton::Exit: return true;
	default: Cockpit->Obey(EButton(Button)); break;
	}
	return false;
}

void UPlanetCharacterComponent::UpdateHud(APlayerController* PC)
{
	FrameRate.Add(FPlatformTime::Seconds());
	Hud.SetRate(FPlanetMenu::ShowsRate() && !FrameRate.Text.IsEmpty()
		? FrameRate.Text + TEXT("\n") + PlanetReadout::Mode(PlanetQuality::Name(PlanetQuality::Current()), PlanetQuality::HasVSync(), FCommandLine::Get()) : FString());
	const APawn* Pawn = PC->GetPawn();
	if (!Pawn) Pawn = Cast<APawn>(GetOwner());
	const float Dt = GetWorld()->GetDeltaSeconds();
	const FVector Here = Pawn->GetActorLocation();
	const double Altitude = Planet->AltitudeAt(Here) / 100.0;
	// A limp body is moved by its bones: the capsule itself has no speed.
	const FVector Going = Action == EPlanetAction::Ragdoll ? GetCharacter()->GetMesh()->GetPhysicsLinearVelocity(TEXT("pelvis")) : Pawn->GetVelocity();
	const double Speed = Going.Size() * 0.036;
	const APlanetCraft* Ship = Cast<APlanetCraft>(Vehicle);
	const bool bCosmic = Ship && Ship->IsCosmic();
	FString Figure, Unit;
	PlanetHudModel::Speed(Going.Size(), Figure, Unit);
	// Under water the depth is what matters; at the surface, the height of the water.
	const double Under = !bCosmic && Planet->GroundAt(Here) < Planet->WaterLevelAt(Here) ? Planet->SeaHeightAt(Here) - Altitude * 100.0 : 0.0;
	FString Status = PlanetHudModel::Height(Altitude * 100.0 + FMath::Clamp(Under, 0.0, 100.0), Under > 100.0 ? Under : 0.0);
	// Two ways to fly the ship, two sets of controls: say which.
	if (Ship && Ship->Kind == EPlanetCraftKind::Hybrid && Under > PlanetHandling::Deepest * 0.93) Status += TEXT("   limite de la coque");
	if (Ship && Ship->Kind == EPlanetCraftKind::Hybrid) Status = (Ship->IsSixAxis() ? TEXT("six axes   ") : TEXT("VTOL   ")) + Status;
	if (bCosmic) Status += TEXT(" de ") + Planet->Systems->GetBodyName(Planet->Systems->GetReference());
	else if (Action == EPlanetAction::Space || Action == EPlanetAction::Parachute || (Ship && !Ship->IsRoadCraft() && Ship->Kind != EPlanetCraftKind::Boat))
	{
		const FString Climb = PlanetHudModel::Climb(FVector::DotProduct(Going, Planet->UpAt(Here)));
		if (!Climb.IsEmpty()) Status += TEXT("   ") + Climb;
	}
	if (Ship && (Ship->Kind == EPlanetCraftKind::Plane || Ship->Kind == EPlanetCraftKind::Helicopter || Ship->Kind == EPlanetCraftKind::Hybrid) && !Ship->IsCosmic())
	{
		// Only where it matters: low, and slow enough to be about to land or to take off. Five times a second.
		const double Above = Altitude - FMath::Max(Planet->GroundAt(Ship->GetActorLocation()), Planet->WaterLevelAt(Ship->GetActorLocation())) / 100.0;
		const bool bPlane = Ship->Kind == EPlanetCraftKind::Plane;
		if (Above > (bPlane ? 80.0 : 40.0) || Speed > (bPlane ? 160.0 : 60.0)) StripText.Reset();
		else if (const double Now = GetWorld()->GetTimeSeconds(); Now > StripTime)
		{
			StripTime = Now + 0.2;
			const FVector2D Strip = Planet->GetStrip(Ship);
			const bool bClear = Strip.X < 0.0 || Strip.X >= Strip.Y;
			StripText = bClear ? FString(bPlane ? TEXT("   piste dégagée") : TEXT("")) : bPlane
				? FString::Printf(TEXT("   piste %.0f m sur %.0f"), Strip.X, Strip.Y) : FString(TEXT("   place trop étroite"));
		}
		Status += StripText;
	}
	else StripText.Reset();
	if (Gear && Action == EPlanetAction::None) Status += Gear->GetStatus();
	AirGauge.Step(float(Breath), bUnderwater || Breath < 0.999, 0.25f, Dt);
	if (Action != EPlanetAction::Space) SuitThrust = 0.f;
	ThrustGauge.Step(SuitThrust, SuitThrust > 0.02f, 0.f, Dt);
	Hud.SetGauges(AirGauge, ThrustGauge);

	using PlanetActions::EAct;
	FPlanetHud::FHint Hint;
	if (Action == EPlanetAction::Driving && Ship && Planet->Systems && Ship->Kind == EPlanetCraftKind::Hybrid)
	{
		const UPlanetSystemComponent& Space = *Planet->Systems;
		FVector Eye;
		FRotator Look;
		PC->GetPlayerViewPoint(Eye, Look);
		const int32 Aim = Ship->GetCourse() != INDEX_NONE ? Ship->GetCourse() : Space.Aimed(Eye, Look.Vector(), 8.0);
		Hint = { FString(), EAct::Use, TEXT("descendre") };
		const int32 Star = Aim == INDEX_NONE && Ship->IsCosmic() ? Space.AimedStar(Look.Vector(), 6.0) : INDEX_NONE;
		if (Space.IsLeaping()) Hint = { TEXT("saut vers une autre étoile") };
		else if (Star != INDEX_NONE)
		{
			Hint = { FString::Printf(TEXT("%s, %s  —  %.0f millions de km"), *Space.GetStarName(Star), PlanetGalaxy::Sort(Space.GetStar(Star).Mass), Space.GetStarDistance(Star)), EAct::Course, TEXT("sauter") };
		}
		else if (Aim != INDEX_NONE)
		{
			const double Km = FMath::Max(0.0, FVector::Dist(Eye, Space.GetBodyCentre(Aim)) - Space.GetBodyRadius(Aim)) / 1.0e5;
			Hint = { FString::Printf(TEXT("%s, %s  —  %s km"), *Space.GetBodyName(Aim), *Space.GetBodyKind(Aim), *FText::AsNumber(FMath::RoundToInt64(Km)).ToString()), EAct::Course, Ship->GetCourse() != INDEX_NONE ? TEXT("reprendre les commandes") : TEXT("mettre le cap") };
		}
	}
	else if (Action == EPlanetAction::Driving) Hint = { FString(), EAct::Use, TEXT("descendre") };
	else if (Action == EPlanetAction::Ragdoll) Hint = { FString(), EAct::Ragdoll, TEXT("se relever") };
	else if (Action == EPlanetAction::Climb) Hint = { FString(), EAct::Crouch, TEXT("lâcher") };
	else if (const TOptional<FPlanetHud::FHint> Held = Gear && !bOrbit && Action == EPlanetAction::None && !NearestVehicle() ? Gear->GetHint() : TOptional<FPlanetHud::FHint>()) Hint = Held.GetValue();
	else if (!bOrbit && NearestVehicle()) Hint = { FString(), EAct::Use, TEXT("monter") };
	else if (Action == EPlanetAction::Space)
	{
		if (Altitude * 100.0 - Planet->SpaceBase() > PlanetMoves::ZeroGAltitude) Hint = { TEXT("apesanteur") };
		else Hint = { TEXT("rentrée"), EAct::Jump, TEXT("freiner") };
	}
	if (UPlanetCockpitView* Cockpit = Ship && Ship->IsInside() ? Ship->GetCockpit() : nullptr)
	{
		const UPlanetSystemComponent* Space = Planet->Systems;
		UPlanetCockpitView::FReading Now;
		FRotator Look;
		PC->GetPlayerViewPoint(Now.Eye, Look);
		Now.Look = Look.Vector();
		Now.Speed = Figure;
		Now.SpeedUnit = Unit;
		Now.Mode = Ship->IsSixAxis() ? TEXT("six axes") : TEXT("VTOL");
		Now.bSpace = bCosmic;
		Now.bSixAxis = Ship->IsSixAxis();
		Now.bLights = Ship->HasLights();
		Now.bCourse = Ship->GetCourse() != INDEX_NONE;
		Now.Velocity = Going;
		Now.YawRate = Ship->GetYawRate();
		const TArray<float> Controls = Ship->GetControls();
		Now.Power = FMath::Max(FMath::Abs(Controls[4]), FMath::Abs(Controls[5]));
		if (bCosmic && Space) Now.Height = Space->GetBodyName(Space->GetReference());
		else if (const double Sunk = Planet->WaterLevelAt(Here) / 100.0 - Altitude; Sunk > 1.0) Now.Height = FString::Printf(TEXT("-%s"), *PlanetCockpit::Distance(Sunk));
		else Now.Height = PlanetCockpit::Distance(Altitude - FMath::Max(Planet->GroundAt(Here), Planet->WaterLevelAt(Here)) / 100.0);
		Now.Climb = bCosmic ? PlanetCockpit::Distance(Altitude) : PlanetHudModel::Climb(FVector::DotProduct(Going, Planet->UpAt(Here)));
		if (Space)
		{
			Now.Aim = Now.bCourse ? Ship->GetCourse() : Space->Aimed(Now.Eye, Now.Look, 8.0);
			if (Now.Aim != INDEX_NONE)
			{
				Now.Target = Space->GetBodyName(Now.Aim);
				Now.TargetAway = PlanetCockpit::Distance((FVector::Dist(Now.Eye, Space->GetBodyCentre(Now.Aim)) - Space->GetBodyRadius(Now.Aim)) / 100.0);
			}
		}
		Cockpit->Step(*Planet, Now, Dt);
		// Told by the hologram: not twice.
		if (Cockpit->HasHologram())
		{
			Figure.Reset();
			Unit.Reset();
			Status = StripText;
		}
		if (const int32 Aim = Cockpit->GetAimed(); Aim != INDEX_NONE) Hint = { TEXT("clic gauche : ") + FString(PlanetCockpit::Button(Aim).Label) };
	}
	Hud.Update(Figure, Unit, Status, Hint);
	MarkSky(PC, Ship, Dt);

	// The help waits for the menu to be closed: behind it nobody reads it.
	using PlanetActions::EPlace;
	const ACharacter* Body = Cast<ACharacter>(GetOwner());
	const bool bSwimNow = Body && Body->GetCharacterMovement()->IsSwimming();
	const bool bRoad = Action == EPlanetAction::Driving && (!Ship || Ship->IsRoadCraft());
	Hud.ShowHelp(Action == EPlanetAction::Driving ? (bRoad ? EPlace::Road : Ship->Kind == EPlanetCraftKind::Boat ? EPlace::Boat : Ship->Kind == EPlanetCraftKind::Plane ? EPlace::Plane : Ship->Kind != EPlanetCraftKind::Hybrid ? EPlace::Air : Ship->IsSixAxis() ? EPlace::Ship : EPlace::Vtol)
		: Action == EPlanetAction::Space ? EPlace::Space
		: Action == EPlanetAction::Parachute || (Body && Body->GetCharacterMovement()->IsFalling() && FallSpeed > 1200.0) ? EPlace::Fall
		: bUnderwater || Breath < 1.0 || bSwimNow ? EPlace::Water : EPlace::Foot, Menu.IsOpen() || Map.IsOpen() ? 0.f : Dt);

	FString Info;
	if (CVarInfo.GetValueOnGameThread() && Sky)
	{
		const FVector Where = Pawn->GetActorLocation();
		const FVector Below = Planet->DirectionAt(Where);
		const FPlanetShape& Shape = Planet->GetShape();
		const double Ground = Planet->GroundAt(Where);
		const FPlanetClimate Climate = Shape.Climate(Below, Ground);
		const EPlanetBiome Biome = Shape.Biome(Below, Ground, Shape.Weights(Below, Ground, 1.0));
		const PlanetWeather::FState& Weather = Sky->Shown();
		const double Depth = Planet->SeaHeightAt(Where) - Planet->AltitudeAt(Where);

		PlanetReadout::FData Data;
		Data.Seed = Shape.Seed;
		Data.TemperatureC = Climate.TemperatureC;
		Data.AirHumidity = PlanetReadout::AirHumidity(Climate.Moisture, Weather.Rain, Weather.Fog);
		// What the place holds plus what the weather added, as the terrain material shows it.
		const double Level = Planet->WaterLevelAt(Where);
		Data.GroundWater = FMath::Clamp(Shape.GroundWater(Climate, Biome, Ground)
			+ FMath::Max(0.f, Sky->GroundSurface().Water - 0.1f), 0.f, 1.f);
		static const TCHAR* States[] = { TEXT("desséché"), TEXT("sec"), TEXT("légèrement humide"), TEXT("très humide"),
			TEXT("mouillé"), TEXT("trempé"), TEXT("détrempé"), TEXT("noyé") };
		Data.Ground = States[int32(PlanetWetness::Level(Data.GroundWater, Ground < Level))];
		Data.SnowCover = Ground < Level ? 0.f : Sky->GroundSurface().Snow;
		Data.Rain = Weather.Rain;
		Data.Snow = Weather.Snow;
		Data.Up = Planet->UpAt(Where);
		Data.North = Planet->GetActorUpVector();
		Data.Velocity = Pawn->GetVelocity();
		Data.Wind = WindHere();
		// Under the rock: its own damp, and nothing of what falls outside.
		if (const PlanetUnderground::FAround In = Planet->Sites ? Planet->Sites->GetAround() : PlanetUnderground::FAround(); In.Outside < 1.0)
		{
			const float Out = float(In.Outside);
			Data.GroundWater = FMath::Lerp(float(In.Damp), Data.GroundWater, Out);
			Data.Ground = States[int32(PlanetWetness::Level(Data.GroundWater, false))];
			Data.AirHumidity = FMath::Lerp(FMath::Clamp(55.f + 60.f * float(In.Damp), 0.f, 100.f), Data.AirHumidity, Out);
			Data.Rain = Data.Snow = 0.f;
			Data.SnowCover *= Out;
		}
		Data.bAtWater = Ground < Level;
		const FTransform Turn = Planet->GetActorTransform();
		Data.Current = Planet->CurrentAt(Where);
		Data.Lux = PlanetReadout::Lux(Sky->SunUp(Data.Up), Weather.Cloud, Ground < Level ? Depth : 0.0);
		Info = PlanetReadout::Format(Data);
	}
	Hud.SetInfo(Info);
}
