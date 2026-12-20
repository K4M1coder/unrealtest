#include "PlanetReentry.h"
#include "PlanetMoves.h"
#include "PlanetWaterCamera.h"
#include "ProceduralPlanet.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	static TAutoConsoleVariable<float> CVarEntryHeat(TEXT("planet.EntryHeat"), -1.f,
		TEXT("Forces the entry glow on the player and the vehicles, 0 to 1, to look at it; -1 follows the flight."));

	/** Speed the heat flux is counted against, cm/s: a game scale, nothing glows that slowly in reality. */
	constexpr double EntrySpeed = 4000.0;
	/** Height over which the air thins by e, cm. */
	constexpr double ScaleHeight = 30000.0;
	/** Coming down slower than this is no longer entering, cm/s; after that long the entry is over, s. */
	constexpr double Sinking = 500.0;
	constexpr float Patience = 2.f;
}

UPlanetReentry::UPlanetReentry()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

float UPlanetReentry::Glow(double Speed, double Altitude)
{
	if (Altitude >= 100000.0) return 0.f;
	// Sutton-Graves: the flux goes as the square root of the density and the cube of the speed.
	const double Density = FMath::Exp(-FMath::Max(0.0, Altitude) / ScaleHeight);
	const double Flux = FMath::Sqrt(Density) * FMath::Cube(Speed / EntrySpeed);
	return float(FMath::SmoothStep(0.25, 1.5, Flux));
}

bool UPlanetReentry::StepEntry(FEntry& Entry, double Altitude, double DownSpeed, bool bGrounded, double Dt)
{
	if (bGrounded)
	{
		Entry = FEntry();
		return false;
	}
	if (Altitude >= PlanetMoves::SpaceAltitude) Entry.bActive = true;
	if (!Entry.bActive) return false;
	// Floating up there is not coming down: the wait only counts inside the air.
	Entry.Level = DownSpeed > Sinking || Altitude >= PlanetMoves::SpaceAltitude ? 0.f : Entry.Level + float(Dt);
	if (Entry.Level > Patience) Entry = FEntry();
	return Entry.bActive;
}

void UPlanetReentry::Watch(AActor* Actor, AProceduralPlanet* Planet)
{
	if (!Actor || !Planet || Actor->FindComponentByClass<UPlanetReentry>()) return;
	UPlanetReentry* Reentry = NewObject<UPlanetReentry>(Actor);
	Reentry->Planet = Planet;
	Reentry->RegisterComponent();
}

bool UPlanetDiveCamera::ModifyCamera(float Dt, FMinimalViewInfo& View)
{
	Super::ModifyCamera(Dt, View);
	const ACharacter* Character = CameraOwner ? Cast<ACharacter>(CameraOwner->GetViewTargetPawn()) : nullptr;
	if (!Character) return false;
	const FVector Body = Character->GetActorLocation();
	// Much farther than any lag: the orbit view, left alone.
	if (FVector::DistSquared(View.Location, Body) > FMath::Square(5000.0)) return false;
	// The gameplay camera trails behind a fast body by about a tenth of its speed: hold it close instead.
	const double Held = FMath::SmoothStep(1000.0, 2500.0, Character->GetVelocity().Size());
	if (Held <= 0.0) return false;
	const FVector Close = Body - View.Rotation.Vector() * 350.0 + FVector(0.0, 0.0, 50.0);
	View.Location = FMath::Lerp(View.Location, Close, Held);
	return false;
}

bool UPlanetReentry::Shows(const UMeshComponent* Mesh) const
{
	if (!Mesh->IsVisible() || Mesh->bHiddenInGame) return false;
	// Hiding an actor does not touch what hangs on it: walk up to the owner.
	for (const AActor* Part = Mesh->GetOwner(); Part; Part = Part->GetAttachParentActor())
	{
		if (Part->IsHidden()) return false;
		if (Part == GetOwner()) return true;
		// A passenger glows with their own component, not with the vehicle's.
		if (Part->FindComponentByClass<UPlanetReentry>()) return false;
	}
	return true;
}

void UPlanetReentry::Clear()
{
	for (UMeshComponent* Shell : Shells)
	{
		if (Shell) Shell->DestroyComponent();
	}
	Shells.Reset();
	Followed.Reset();
}

void UPlanetReentry::Build()
{
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Entry.M_Entry"));
	if (!Material) return;
	Sheath = UMaterialInstanceDynamic::Create(Material, this);
	Tail = UMaterialInstanceDynamic::Create(Material, this);

	TArray<AActor*> Parts;
	GetOwner()->GetAttachedActors(Parts, true, true);
	Parts.Insert(GetOwner(), 0);
	for (const AActor* Part : Parts)
	{
		TInlineComponentArray<UMeshComponent*> Meshes(Part);
		for (UMeshComponent* Mesh : Meshes)
		{
			if (!Shows(Mesh) || Mesh->ComponentHasTag(TEXT("PlanetFx"))) continue;
			UMeshComponent* Copies[2] = {};
			const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Mesh);
			const USkeletalMeshComponent* Skinned = Cast<USkeletalMeshComponent>(Mesh);
			if (Mesh->IsA<UInstancedStaticMeshComponent>() || (!Static && !Skinned)) continue;
			for (UMeshComponent*& Copy : Copies)
			{
				if (Static && Static->GetStaticMesh())
				{
					UStaticMeshComponent* Shell = NewObject<UStaticMeshComponent>(GetOwner());
					Shell->SetStaticMesh(Static->GetStaticMesh());
					// Nanite draws no translucent material: the copy uses the plain mesh.
					Shell->bDisallowNanite = true;
					Copy = Shell;
				}
				else if (Skinned && Skinned->GetSkeletalMeshAsset())
				{
					USkeletalMeshComponent* Shell = NewObject<USkeletalMeshComponent>(GetOwner());
					Shell->SetSkeletalMeshAsset(Skinned->GetSkeletalMeshAsset());
					Copy = Shell;
				}
				if (!Copy) break;
				Copy->ComponentTags.Add(TEXT("PlanetFx"));
				Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Copy->SetCastShadow(false);
				Copy->SetVisibleInRayTracing(false);
				Copy->bAffectDynamicIndirectLighting = false;
				Copy->bAffectDistanceFieldLighting = false;
				// The tail reaches far past the mesh.
				Copy->SetBoundsScale(6.f);
				Copy->SetupAttachment(Mesh);
				Copy->RegisterComponent();
				if (USkeletalMeshComponent* Shell = Cast<USkeletalMeshComponent>(Copy))
				{
					Shell->SetLeaderPoseComponent(const_cast<USkeletalMeshComponent*>(Skinned));
				}
				UMaterialInstanceDynamic* Look = &Copy == &Copies[0] ? Sheath.Get() : Tail.Get();
				for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot) Copy->SetMaterial(Slot, Look);
				Shells.Add(Copy);
				Followed.Add(Mesh);
			}
		}
	}
}

void UPlanetReentry::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Dt, TickType, Tick);
	if (!Planet) return;
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Driver = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (Driver && Driver->PlayerCameraManager && !Driver->PlayerCameraManager->FindCameraModifierByClass(UPlanetDiveCamera::StaticClass()))
	{
		Driver->PlayerCameraManager->AddNewCameraModifier(UPlanetDiveCamera::StaticClass());
		Driver->PlayerCameraManager->AddNewCameraModifier(UPlanetWaterCamera::StaticClass());
	}
	const FVector Velocity = GetOwner()->GetVelocity();
	const FVector Body = GetOwner()->GetActorLocation();
	const double Altitude = Planet->AltitudeAt(Body) - Planet->SpaceBase();   // as if the summits were 200 m
	const ACharacter* Character = Cast<ACharacter>(Pawn);
	const bool bGrounded = Character ? Character->GetCharacterMovement()->IsMovingOnGround() || Character->GetCharacterMovement()->IsSwimming()
		: Planet->AltitudeAt(Body) - FMath::Max(0.0, double(Planet->GroundAt(Body))) < 300.0;
	const double DownSpeed = -FVector::DotProduct(Velocity, Planet->UpAt(Body));
	// Riding, the passenger is part of the vehicle: nothing of their own.
	const bool bRiding = GetOwner()->GetAttachParentActor() != nullptr;
	const bool bEntering = !bRiding && StepEntry(Entry, Altitude, DownSpeed, bGrounded, Dt);
	const float ForcedHeat = CVarEntryHeat.GetValueOnGameThread();
	const float Wanted = ForcedHeat >= 0.f && !bRiding ? ForcedHeat : bEntering && DownSpeed > 0.0 ? Glow(Velocity.Size(), Altitude) * float(FMath::Min(1.0, Planet->GetShape().AirShare)) : 0.f;
	// Fades in and out in the air; on landing it is gone at once.
	Heat = bGrounded && ForcedHeat < 0.f ? 0.f : FMath::FInterpTo(Heat, Wanted, Dt, 4.f);

	if (Heat <= 0.02f)
	{
		if (!Shells.IsEmpty()) Clear();
		return;
	}
	if (Shells.IsEmpty()) Build();
	if (!Sheath || !Tail) return;
	// The relative wind: the air meets the faces turned towards the way the body goes.
	// Standing still (forced to be looked at), the wind is that of a fall.
	const FLinearColor Wind(FVector3f(Velocity.SizeSquared() > 100.0 ? Velocity.GetSafeNormal() : -Planet->UpAt(Body)));
	for (UMaterialInstanceDynamic* Each : { Sheath.Get(), Tail.Get() })
	{
		Each->SetVectorParameterValue(TEXT("Wind"), Wind);
		Each->SetScalarParameterValue(TEXT("Heat"), Heat);
	}
	Tail->SetScalarParameterValue(TEXT("Stretch"), 40.f + 240.f * Heat);
	for (int32 i = 0; i < Shells.Num(); ++i)
	{
		if (Shells[i] && Followed[i]) Shells[i]->SetVisibility(Shows(Followed[i]));
	}
}
