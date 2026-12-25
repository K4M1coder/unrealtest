#include "PlanetExposure.h"
#include "PlanetCraft.h"
#include "PlanetSitesView.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralPlanet.h"

#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/MeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GroomComponent.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

UPlanetExposure::UPlanetExposure()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f; // water moves slowly
}

void UPlanetExposure::Watch(AActor* Actor, AProceduralPlanet* Planet, PlanetWetness::EMatter Matter)
{
	if (!Actor || !Planet || Actor->FindComponentByClass<UPlanetExposure>()) return;
	UPlanetExposure* Exposure = NewObject<UPlanetExposure>(Actor);
	Exposure->Planet = Planet;
	Exposure->Matter = Matter;
	Exposure->RegisterComponent();
}

void UPlanetExposure::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Dt, TickType, Tick);
	if (!Planet) return;
	FVector Middle, Extent;
	GetOwner()->GetActorBounds(true, Middle, Extent);
	const FVector Up = Planet->UpAt(Middle);
	const double Half = FMath::Abs(Extent.Z);
	const FVector Feet = Middle - Up * Half;
	const bool bOverWater = Planet->GroundAt(Feet) < Planet->WaterLevelAt(Feet);
	const double Immersed = bOverWater ? Planet->SeaHeightAt(Feet) - Planet->AltitudeAt(Feet)
		: Planet->Sites ? Planet->Sites->StreamDepth(Planet->GetActorTransform().InverseTransformPositionNoScale(Feet)) : 0.0;
	// Under a roof, a bridge or a canopy the snow does not settle: look up now and then (6 m is the reach).
	SinceRoof += Dt;
	if (SinceRoof > 0.5f)
	{
		SinceRoof = 0.f;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(SnowRoof), false, GetOwner());
		TArray<AActor*> Parts;
		GetOwner()->GetAttachedActors(Parts, true, true);
		Query.AddIgnoredActors(Parts);
		const FVector Top = Middle + Up * Half;
		Roofed = GetWorld()->LineTraceTestByChannel(Top + Up * 5.0, Top + Up * 600.0, ECC_Visibility, Query)
			|| Planet->GroundAt(Middle) - Planet->AltitudeAt(Middle) > 150.0 ? 1.f : 0.f;   // in a cave, however high its vault
	}
	PlanetWetness::FExposure Sky = Planet->Air;
	Sky.Shelter = Roofed;
	if (const double Warm = Planet->WarmthAt(Middle); Warm > 0.0)
	{
		// By a fire one dries as in a hot dry wind, and the snow melts off.
		Sky.TemperatureC += 45.0 * Warm;
		Sky.Sun = FMath::Max(Sky.Sun, float(Warm));
		Sky.WindCmS += float(300.0 * Warm);
		Sky.Baseline *= float(1.0 - Warm);
	}
	State = PlanetWetness::StepBody(State, Matter, Sky, float(Immersed), float(Half * 2.0), Dt);

	const float Water = Planet->ForcedWater >= 0.f ? Planet->ForcedWater : State.Top.Water;
	const float Snow = Planet->ForcedSnow >= 0.f ? Planet->ForcedSnow : State.Top.Snow;
	const float Below = State.LineCm > 0.f ? State.Low.Water : 0.f;
	// The deck of a boat lies under the waterline and stays dry.
	const APlanetCraft* Craft = Cast<APlanetCraft>(GetOwner());
	const bool bDecked = Craft && Craft->Kind == EPlanetCraftKind::Boat;
	const float SnowBelow = bDecked ? Snow : State.LineCm > 0.f ? State.Low.Snow : 0.f;
	const bool bShows = Water > 0.2f || Snow > 0.02f || Below > 0.2f || SnowBelow > 0.02f;
	// Nothing shows on what the sea covers: the water around it does the rendering.
	const float SeaZ = Immersed > 0.0 ? float(Feet.Z + Immersed) : -1.0e9f; // the shader overflows on larger ones
	// The waterline follows every image, the rest is slow.
	const float Pace = bShows && Immersed > 0.0 ? 0.f : 0.1f;
	if (PrimaryComponentTick.TickInterval != Pace) SetComponentTickInterval(Pace);
	SinceCover += Dt;
	// Parts attach late (the MetaHuman, what is picked up): look again now and then.
	if (bShows != bCovered || (bShows && SinceCover > 2.f)) Cover(bShows);
	for (const TWeakObjectPtr<UMeshComponent>& Cloth : Sewn)
	{
		if (!Cloth.IsValid()) continue;
		Cloth->SetCustomPrimitiveDataFloat(9, Water);    // read by build_outfit.py
		Cloth->SetCustomPrimitiveDataFloat(10, Snow);
	}
	if (!bShows || !Film) return;
	double Turned = 0.0;
	const FQuat Hull = GetOwner()->GetActorQuat();
	for (FSpinning& Each : Spinning)
	{
		const USceneComponent* Part = Each.Part.Get();
		if (!Part) continue;
		const FQuat Now = Hull.Inverse() * Part->GetComponentQuat();
		if (!Each.Last.IsIdentity()) Turned = FMath::Max(Turned, Now.AngularDistance(Each.Last));
		Each.Last = Now;
	}
	Spun = FMath::Max(Snow, SnowBelow) > 0.02f ? PlanetWetness::Thrown(Spun, Turned, Sky.Snow * (1.f - Sky.Shelter), Dt) : 0.f;
	for (UMaterialInstanceDynamic* Each : { Film.Get(), SkinFilm.Get() })
	{
		Each->SetScalarParameterValue(TEXT("Water"), Water);
		Each->SetScalarParameterValue(TEXT("Snow"), Snow);
		Each->SetScalarParameterValue(TEXT("LineCm"), State.LineCm);
		Each->SetScalarParameterValue(TEXT("LineWater"), Below);
		Each->SetScalarParameterValue(TEXT("LineSnow"), SnowBelow);
		Each->SetScalarParameterValue(TEXT("SeaZ"), SeaZ);
		Each->SetScalarParameterValue(TEXT("Spun"), Spun);
	}
}

bool UPlanetExposure::Spins(const UMeshComponent& Mesh) const
{
	if (Mesh.ComponentHasTag(TEXT("PlanetSpins"))) return true;
	// The tyres of Epic's cars are parts of their own, hung on the bones of the wheels.
	if (!GetOwner()->FindComponentByClass<UChaosWheeledVehicleMovementComponent>()) return false;
	for (const USceneComponent* Each = &Mesh; Each; Each = Each->GetAttachParent())
	{
		if (Each->GetAttachSocketName().ToString().Contains(TEXT("Wheel"))) return true;   // Phys_Wheel_FL, VisWheel_FL
	}
	return false;
}

void UPlanetExposure::Frame(UMeshComponent& Mesh, const TArray<AActor*>& Parts)
{
	if (Framed.Contains(&Mesh)) return;
	Framed.Add(&Mesh);
	constexpr int32 Slot = 12, SpinSlot = 4;   // read by build_overlay.py
	if (Mesh.IsA<USkeletalMeshComponent>())
	{
		// Bodies and cars are modelled standing on their origin; their bones move, the pose they were made in does not.
		// The skin cache does not hand that pose on to the material; clothes wear their film without it.
		if (Matter == PlanetWetness::EMatter::Cloth && PlanetWetness::FilmOn(Matter, Mesh.GetFName(), false, false) == PlanetWetness::EFilm::Full)
		{
			USkeletalMeshComponent& Garment = static_cast<USkeletalMeshComponent&>(Mesh);
			Garment.SkinCacheUsage.Init(ESkinCacheUsage::Disabled, FMath::Max(1, Garment.GetNumLODs()));
			Garment.MarkRenderStateDirty();
		}
		Mesh.SetCustomPrimitiveDataVector4(Slot, FVector4(0.0, 0.0, 1.0, 0.0));
		return;
	}
	const FTransform Owner = GetOwner()->GetActorTransform();
	if (Mesh.IsA<UProceduralMeshComponent>()) Sewn.Add(&Mesh);
	if (!bLowest)
	{
		bLowest = true;
		if (const ACharacter* Body = Cast<ACharacter>(GetOwner())) Lowest = -Body->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
		else if (!Cast<USkeletalMeshComponent>(GetOwner()->GetRootComponent()))
		{
			FBox All(ForceInit);
			for (const AActor* Part : Parts)
			{
				TInlineComponentArray<UStaticMeshComponent*> Still(Part);
				for (const UStaticMeshComponent* Each : Still)
				{
					if (Each->IsVisible() && !Each->ComponentHasTag(TEXT("PlanetFx"))) All += Each->CalcBounds(Each->GetComponentTransform().GetRelativeTransform(Owner)).GetBox();
				}
			}
			if (All.IsValid) Lowest = All.Min.Z;
		}
	}
	const FTransform In = Mesh.GetComponentTransform().GetRelativeTransform(Owner);
	const FVector Up = In.GetRotation().UnrotateVector(FVector::UpVector);
	Mesh.SetCustomPrimitiveDataVector4(Slot, FVector4(Up, In.GetTranslation().Z - Lowest));
	if (Spins(Mesh))
	{
		Mesh.SetCustomPrimitiveDataFloat(SpinSlot, 1.f);
		Spinning.Add({ &Mesh });
	}
}

void UPlanetExposure::Cover(bool bOn)
{
	bCovered = bOn;
	SinceCover = 0.f;
	if (bOn && !Film)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetWet.M_PlanetWet"));
		if (!Base) return;
		Film = UMaterialInstanceDynamic::Create(Base, this);
		SkinFilm = UMaterialInstanceDynamic::Create(Base, this);
		SkinFilm->SetScalarParameterValue(TEXT("Skin"), 1.f);
		// Patches as wide as a car roof would miss a shoulder altogether.
		if (Matter == PlanetWetness::EMatter::Cloth) Film->SetScalarParameterValue(TEXT("Grain"), 2.5f);
	}
	TArray<AActor*> Parts;
	GetOwner()->GetAttachedActors(Parts, true, true);
	Parts.Add(GetOwner());
	for (const AActor* Part : Parts)
	{
		TInlineComponentArray<UMeshComponent*> Meshes(Part);
		for (UMeshComponent* Mesh : Meshes)
		{
			if (Mesh->ComponentHasTag(TEXT("PlanetFx"))) continue;   // glows and specks take no film
			const PlanetWetness::EFilm Kind = PlanetWetness::FilmOn(Matter, Mesh->GetFName(), Mesh->IsA<UGroomComponent>(), Mesh->IsA<UInstancedStaticMeshComponent>());
			UMaterialInstanceDynamic* Lay = Kind == PlanetWetness::EFilm::Full ? Film.Get()
				: Kind == PlanetWetness::EFilm::Skin ? SkinFilm.Get() : nullptr;
			// Nanite draws no film: the few bodies that use it are drawn the plain way while they wear one.
			UStaticMeshComponent* Still = Cast<UStaticMeshComponent>(Mesh);
			if (Still && Lay && Still->GetStaticMesh() && Still->GetStaticMesh()->HasValidNaniteData() && Still->IsForceDisableNanite() != bOn) Still->SetForceDisableNanite(bOn);
			if (bOn && Lay) Frame(*Mesh, Parts);
			// These draw no overlay: their own material shows the weather.
			if (Mesh->IsA<UProceduralMeshComponent>()) continue;
			Mesh->SetOverlayMaterial(bOn ? Lay : nullptr);
		}
	}
}
