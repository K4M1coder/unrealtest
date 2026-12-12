#include "PlanetCharacterComponent.h"
#include "ProceduralPlanet.h"
#include "PlanetCraft.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr double SwimDraft = 100.0;   // depth of the feet below the surface when floating

	bool MoveKeys(const APlayerController* PC, double& X, double& Y)
	{
		auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
		X = (Down(EKeys::W) || Down(EKeys::Z) || Down(EKeys::Up) ? 1.0 : 0.0) - (Down(EKeys::S) || Down(EKeys::Down) ? 1.0 : 0.0);
		Y = (Down(EKeys::D) || Down(EKeys::Right) ? 1.0 : 0.0) - (Down(EKeys::A) || Down(EKeys::Q) || Down(EKeys::Left) ? 1.0 : 0.0);
		X = FMath::Clamp(X + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY), -1.0, 1.0);
		Y = FMath::Clamp(Y + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX), -1.0, 1.0);
		return X != 0.0 || Y != 0.0;
	}
}

UPlanetCharacterComponent::UPlanetCharacterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

ACharacter* UPlanetCharacterComponent::GetCharacter() const { return Cast<ACharacter>(GetOwner()); }

APlayerController* UPlanetCharacterComponent::GetPlayer() const { return GetWorld()->GetFirstPlayerController(); }

void UPlanetCharacterComponent::BeginPlay()
{
	Super::BeginPlay();
	ACharacter* Character = GetCharacter();
	if (!Character || !Planet) return;

	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	Move->AddTickPrerequisiteComponent(this);
	DefaultFriction = Move->GroundFriction;
	DefaultBraking = Move->BrakingDecelerationWalking;

	OrbitCamera = NewObject<UCameraComponent>(Character, TEXT("PlanetOrbitCamera"));
	OrbitCamera->SetupAttachment(Character->GetRootComponent());
	OrbitCamera->SetUsingAbsoluteLocation(true);
	OrbitCamera->SetUsingAbsoluteRotation(true);
	OrbitCamera->bAutoActivate = false;
	OrbitCamera->RegisterComponent();

	CreateHud();
}

void UPlanetCharacterComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Hud.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
	{
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Hud.ToSharedRef());
	}
	Hud.Reset();
	Status.Reset();
	Prompt.Reset();
	Help.Reset();
	Super::EndPlay(Reason);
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

void UPlanetCharacterComponent::ToggleRagdoll()
{
	if (Action == EPlanetAction::Driving) return;
	if (Action == EPlanetAction::Ragdoll)
	{
		CallEvent(TEXT("Ragdoll_End"));
		Action = EPlanetAction::None;
	}
	else
	{
		if (Action == EPlanetAction::Slide) EndSlide();
		StopAction(0.05f);
		CallEvent(TEXT("Ragdoll_Start"));
		Action = EPlanetAction::Ragdoll;
	}
	ActionTime = 0.0;
}

bool UPlanetCharacterComponent::StartSlide()
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Move || Action != EPlanetAction::None || !Move->IsMovingOnGround() || Move->Velocity.Size2D() < 420.0) return false;

	Action = EPlanetAction::Slide;
	ActionTime = 0.0;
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

void UPlanetCharacterComponent::UpdateSlide(APlayerController* PC, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	ActionTime += Dt;
	// The character graph may rewrite these every frame.
	Move->GroundFriction = 0.15f;
	Move->BrakingDecelerationWalking = 220.f;
	Character->ConsumeMovementInputVector();

	// Gravity along the slope speeds the slide up downhill.
	if (Move->CurrentFloor.bBlockingHit)
	{
		const FVector Normal = Move->CurrentFloor.HitResult.ImpactNormal;
		Move->Velocity += FVector::VectorPlaneProject(FVector(0, 0, -980.0), Normal) * Dt * 0.8;
	}
	const bool bDone = ActionTime > 0.35 && (Move->Velocity.Size2D() < 250.0 || !Move->IsMovingOnGround()
		|| PC->WasInputKeyJustPressed(EKeys::SpaceBar) || ActionTime > 4.0);
	if (bDone)
	{
		EndSlide();
		Character->UnCrouch();
	}
}

void UPlanetCharacterComponent::UpdateSwim(APlayerController* PC, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();
	const FVector Location = Character->GetActorLocation();
	const double HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const double Feet = Planet->AltitudeAt(Location) - HalfHeight;
	const double Ground = Planet->GroundAt(Location);

	if (Action != EPlanetAction::Swim)
	{
		if (Action == EPlanetAction::Ragdoll || Ground > -SwimDraft - 20.0 || Feet > -SwimDraft) return;
		if (Action == EPlanetAction::Slide) EndSlide();
		StopAction();
		Action = EPlanetAction::Swim;
		Character->UnCrouch();
		Move->SetMovementMode(MOVE_Flying);
		PlayAction(Planet->SwimIdleAnimation, 1.f, 0.4f);
		ActionTime = 0.0;
		return;
	}

	if (Ground > -SwimDraft + 10.0 || Feet > 30.0)
	{
		StopAction(0.4f);
		Action = EPlanetAction::None;
		Move->SetMovementMode(MOVE_Falling);
		return;
	}

	const FVector Up = Planet->UpAt(Location);
	double X, Y;
	MoveKeys(PC, X, Y);
	const FRotator View = PC->GetControlRotation();
	const FVector Forward = FVector::VectorPlaneProject(View.Vector(), Up).GetSafeNormal();
	const FVector Right = FVector::CrossProduct(Up, Forward);
	const FVector Wish = (Forward * X + Right * Y).GetClampedToMaxSize(1.0);
	const double Speed = PC->IsInputKeyDown(EKeys::LeftShift) ? 420.0 : 260.0;
	const FVector Planar = FMath::VInterpTo(FVector::VectorPlaneProject(Move->Velocity, Up), Wish * Speed, Dt, 2.5f);
	const double Bob = FMath::Sin(GetWorld()->GetTimeSeconds() * 2.2) * 4.0;
	const double Rise = FMath::Clamp((-SwimDraft + Bob - Feet) * 4.0, -250.0, 300.0);

	Character->ConsumeMovementInputVector();
	Move->SetMovementMode(MOVE_Flying);
	Move->MaxFlySpeed = 450.f;
	Move->BrakingDecelerationFlying = 0.f;
	Move->Velocity = Planar + Up * Rise;

	const bool bStroking = Planar.Size() > 60.0;
	if (bStroking)
	{
		Character->SetActorRotation(FMath::RInterpTo(Character->GetActorRotation(), Planar.Rotation(), Dt, 5.f));
	}
	// Switch between treading water and stroking.
	const double Wanted = bStroking ? 1.0 : 0.0;
	if (Wanted != ActionTime)
	{
		ActionTime = Wanted;
		StopAction(0.4f);
		PlayAction(bStroking ? Planet->SwimAnimation : Planet->SwimIdleAnimation, 1.f, 0.4f);
	}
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

void UPlanetCharacterComponent::UpdateClimb(APlayerController* PC, float Dt)
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Move = Character->GetCharacterMovement();

	if (Action != EPlanetAction::Climb)
	{
		const bool bWants = PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
		FHitResult Hit;
		// Falling against a wall with jump held, or jumping at one too tall to vault.
		if (Action != EPlanetAction::None || !bWants || !Move->IsFalling() || !FindWall(Hit, 0.0) || !FindWall(Hit, 110.0)) return;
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

	if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right))
	{
		Leave(WallNormal * 150.0);
		return;
	}
	double X, Y;
	MoveKeys(PC, X, Y);
	if (!bChest || (!bHead && X > 0.0))
	{
		// Over the edge: hop up and forward onto the top.
		Leave(Up * 620.0 - FVector::VectorPlaneProject(WallNormal, Up).GetSafeNormal() * 260.0);
		return;
	}
	if (ActionTime > 0.5 && PC->WasInputKeyJustPressed(EKeys::SpaceBar) && X <= 0.0 && Y == 0.0)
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
	Move->Velocity = (Along * X + Right * Y).GetClampedToMaxSize(1.0) * 190.0 - WallNormal * FMath::Clamp(Gap * 6.0, -150.0, 250.0);
	Character->SetActorRotation(FVector::VectorPlaneProject(-WallNormal, Up).Rotation());

	if (UAnimInstance* Anim = Character->GetMesh()->GetAnimInstance())
	{
		if (ActionMontage) Anim->Montage_SetPlayRate(ActionMontage, (X != 0.0 || Y != 0.0) ? 1.f : 0.01f);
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
	StopAction(0.1f);
	SetOrbitView(false);

	Action = EPlanetAction::Driving;
	Vehicle = Target;
	Character->UnCrouch();
	Character->GetCharacterMovement()->StopMovementImmediately();
	Character->GetCharacterMovement()->DisableMovement();
	Character->SetActorEnableCollision(false);
	Character->SetActorHiddenInGame(true);
	Character->AttachToActor(Target, FAttachmentTransformRules::KeepWorldTransform);
	Planet->SetVehicleActive(Target, true);
	PC->Possess(Target);
	if (APlanetCraft* Craft = Cast<APlanetCraft>(Target)) Craft->SetDriven(true);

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

	if (const ULocalPlayer* Player = PC->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			for (const TObjectPtr<UInputMappingContext>& Context : Planet->VehicleInput)
			{
				if (Context) Input->RemoveMappingContext(Context);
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

	Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Character->SetActorLocationAndRotation(Location, FRotator(0.0, PC->GetControlRotation().Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Character->SetActorHiddenInGame(false);
	Character->SetActorEnableCollision(true);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	PC->Possess(Character);

	if (APlanetCraft* Craft = Cast<APlanetCraft>(Left)) Craft->SetDriven(false);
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

void UPlanetCharacterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ACharacter* Character = GetCharacter();
	APlayerController* PC = GetPlayer();
	if (!Character || !PC || !Planet) return;

	if (!bPlaced)
	{
		bPlaced = true;
		Respawn();
		return;
	}

	const bool bInteract = PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top);
	if (PC->WasInputKeyJustPressed(EKeys::BackSpace)) Respawn();
	if (PC->WasInputKeyJustPressed(EKeys::N))
	{
		SetOrbitView(false);
		if (Action == EPlanetAction::Driving) ExitVehicle();
		Planet->Seed = FMath::RandRange(1, 999999);
		Planet->Regenerate();
		Respawn();
		Planet->SpawnVehicles();
	}
	if (PC->WasInputKeyJustPressed(EKeys::O)) SetOrbitView(!bOrbit);
	if (PC->WasInputKeyJustPressed(EKeys::H) && Help.IsValid())
	{
		Help->SetVisibility(Help->GetVisibility() == EVisibility::Collapsed ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}

	if (Action == EPlanetAction::Driving)
	{
		if (!Vehicle || bInteract) ExitVehicle();
	}
	else if (bOrbit)
	{
		UpdateOrbit(PC, DeltaTime);
	}
	else
	{
		if (bInteract) EnterVehicle(NearestVehicle());
		if (PC->WasInputKeyJustPressed(EKeys::R) || PC->WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick)) ToggleRagdoll();

		UCharacterMovementComponent* Move = Character->GetCharacterMovement();
		if (Action != EPlanetAction::Driving && Action != EPlanetAction::Ragdoll)
		{
			// A hard landing knocks the character down.
			const double Falling = Move->IsFalling() ? -Move->Velocity.Z : 0.0;
			if (Falling == 0.0 && FallSpeed > 1700.0 && Action == EPlanetAction::None) ToggleRagdoll();
			FallSpeed = Falling;

			if (Action == EPlanetAction::None
				&& (PC->WasInputKeyJustPressed(EKeys::C) || PC->WasInputKeyJustPressed(EKeys::LeftControl) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)))
			{
				StartSlide();
			}
			if (Action == EPlanetAction::Slide) UpdateSlide(PC, DeltaTime);
			UpdateSwim(PC, DeltaTime);
			if (Action == EPlanetAction::None || Action == EPlanetAction::Climb) UpdateClimb(PC, DeltaTime);
		}
		else if (Action == EPlanetAction::Ragdoll)
		{
			ActionTime += DeltaTime;
		}

		// Safety net: never drop below the terrain.
		const double HalfHeight = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const double Feet = Planet->AltitudeAt(Character->GetActorLocation()) - HalfHeight;
		const double Ground = Planet->GroundAt(Character->GetActorLocation());
		if (Action != EPlanetAction::Ragdoll && Feet < Ground - 150.0)
		{
			const FVector Up = Planet->UpAt(Character->GetActorLocation());
			Character->SetActorLocation(Character->GetActorLocation() + Up * (Ground - Feet + 40.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	UpdateHud(PC);
}

void UPlanetCharacterComponent::CreateHud()
{
	if (!GetWorld()->GetGameViewport()) return;
	const FSlateFontInfo Small = FCoreStyle::GetDefaultFontStyle("Regular", 11);
	const FSlateColor White(FLinearColor(1.f, 1.f, 1.f, 0.9f));
	const FLinearColor Shadow(0.f, 0.f, 0.f, 0.7f);

	SAssignNew(Hud, SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(32.f)
		[
			SAssignNew(Status, STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Light", 16)).ColorAndOpacity(White)
			.ShadowOffset(FVector2D(1.0, 1.0)).ShadowColorAndOpacity(Shadow)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 96.f)
		[
			SAssignNew(Prompt, STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(White)
			.ShadowOffset(FVector2D(1.0, 1.0)).ShadowColorAndOpacity(Shadow)
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(32.f)
		[
			SAssignNew(Help, STextBlock).Font(Small).ColorAndOpacity(White)
			.ShadowOffset(FVector2D(1.0, 1.0)).ShadowColorAndOpacity(Shadow)
			.Text(FText::FromString(TEXT("Maj  courir     Espace  sauter / grimper     C  s’accroupir / glisser\n")
				TEXT("E  monter ou descendre     F  décoller (hybride)     R  ragdoll\n")
				TEXT("O  orbite     N  nouvelle planète     Retour  départ     H  masquer")))
		];
	Hud->SetVisibility(EVisibility::HitTestInvisible);
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(Hud.ToSharedRef(), 10);
}

void UPlanetCharacterComponent::UpdateHud(APlayerController* PC)
{
	if (!Status.IsValid()) return;
	const APawn* Pawn = PC->GetPawn();
	if (!Pawn) Pawn = Cast<APawn>(GetOwner());
	const double Altitude = Planet->AltitudeAt(Pawn->GetActorLocation()) / 100.0;
	const double Speed = Pawn->GetVelocity().Size() * 0.036;
	Status->SetText(FText::FromString(FString::Printf(TEXT("%.0f km/h   %.0f m"), Speed, Altitude)));

	FString Hint;
	if (Action == EPlanetAction::Driving) Hint = TEXT("E  descendre");
	else if (Action == EPlanetAction::Ragdoll) Hint = TEXT("R  se relever");
	else if (Action == EPlanetAction::Climb) Hint = TEXT("C  lâcher");
	else if (!bOrbit && NearestVehicle()) Hint = TEXT("E  monter");
	Prompt->SetText(FText::FromString(Hint));
}
