#include "PlanetReentry.h"
#include "ProceduralPlanet.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr int32 Tongues = 700;
	/** A tongue closer to the eye than this would fill the screen, cm. */
	constexpr double EyeClearance = 250.0;
	/** Below this speed nothing heats up, cm/s. */
	constexpr double Spark = 3000.0;
	/** Height over which the air thins by e, cm. */
	constexpr double ScaleHeight = 30000.0;
}

UPlanetReentry::UPlanetReentry()
{
	PrimaryComponentTick.bCanEverTick = true;
}

float UPlanetReentry::Glow(double Speed, double Altitude)
{
	if (Speed <= Spark || Altitude >= 100000.0) return 0.f;
	const double Density = FMath::Exp(-FMath::Max(0.0, Altitude) / ScaleHeight);
	const double Excess = (Speed - Spark) / 1000.0;
	return float(FMath::SmoothStep(0.5, 10.0, Density * Excess * Excess * Excess));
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

void UPlanetReentry::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Dt, TickType, Tick);
	if (!Planet) return;
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Driver = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (Driver && Driver->PlayerCameraManager && !Driver->PlayerCameraManager->FindCameraModifierByClass(UPlanetDiveCamera::StaticClass()))
	{
		Driver->PlayerCameraManager->AddNewCameraModifier(UPlanetDiveCamera::StaticClass());
	}
	const FVector Velocity = GetOwner()->GetVelocity();
	const FVector Body = GetOwner()->GetActorLocation();
	const float Heat = Glow(Velocity.Size(), Planet->AltitudeAt(Body));
	if (Heat <= 0.01f)
	{
		if (Flames) Flames->SetVisibility(false);
		return;
	}
	if (!Flames)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Mote.M_Mote"));
		if (!Plane || !Material) return;
		Flames = NewObject<UInstancedStaticMeshComponent>(GetOwner());
		Flames->SetStaticMesh(Plane);
		Flames->SetUsingAbsoluteLocation(true);
		Flames->SetUsingAbsoluteRotation(true);
		Flames->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Flames->SetCastShadow(false);
		Flames->bAffectDistanceFieldLighting = false;
		UMaterialInstanceDynamic* Fire = UMaterialInstanceDynamic::Create(Material, Flames);
		// Far brighter than white: the material glows with a quarter of it, and bloom does the rest.
		Fire->SetVectorParameterValue(TEXT("Colour"), FLinearColor(5.f, 0.35f, 0.01f));
		Flames->SetMaterial(0, Fire);
		Flames->RegisterComponent();
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, Body, FVector::ZeroVector), Tongues);
		Flames->AddInstances(Hidden, false, true);
	}
	Flames->SetVisibility(true);

	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	FVector Eye = Body;
	FRotator Unused;
	if (PC) PC->GetPlayerViewPoint(Eye, Unused);
	const FVector Back = -Velocity.GetSafeNormal();
	FVector Side, Over;
	Back.FindBestAxisVectors(Side, Over);
	const double Length = 250.0 + 900.0 * Heat;
	const double Time = GetWorld()->GetTimeSeconds();
	TArray<FTransform> Transforms;
	Transforms.Reserve(Tongues);
	for (int32 i = 0; i < Tongues; ++i)
	{
		FRandomStream Rng(i * 733 + 7);
		// Each tongue runs down the trail and starts again at the body.
		const double T = FMath::Frac(Rng.FRand() + Time * (1.6 + Rng.FRand()));
		const double Angle = Rng.FRand() * 2.0 * UE_DOUBLE_PI + Time * 3.0;
		const double Spread = (35.0 + 70.0 * T) * FMath::Sqrt(0.4 + 0.6 * Rng.FRand());
		const FVector Place = Body + Back * (T * Length - 40.0) + (Side * FMath::Cos(Angle) + Over * FMath::Sin(Angle)) * Spread;
		const double Width = FVector::Dist(Eye, Place) < EyeClearance ? 0.0 : 0.028 * (1.0 - T) * Heat * (0.5 + Rng.FRand());
		const FVector Across = FVector::CrossProduct(Back, Eye - Place).GetSafeNormal();
		Transforms.Emplace(FRotationMatrix::MakeFromXY(Back, Across).ToQuat(), Place, FVector(Width * 18.0, Width, 1.0));
	}
	Flames->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}
