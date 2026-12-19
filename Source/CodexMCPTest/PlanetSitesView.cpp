#include "PlanetSitesView.h"
#include "PlanetCaves.h"
#include "PlanetDetail.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

UPlanetSitesComponent::UPlanetSitesComponent()
{
	// In the order of EPart: log, plank, stone, block, fence. All have their long side along X.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Log(TEXT("/Game/Meadow_Environment_Set/Environment/Fence/Meshes/Fence_Construction_Set/SM_wood_log_01"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plank(TEXT("/Game/Meadow_Environment_Set/Environment/Fence/Meshes/Fence_Construction_Set/SM_thick_board"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Rock_02/S_Rock_02"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Slab_02/S_Cliff_Slab_02"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Fence(TEXT("/Game/Meadow_Environment_Set/Environment/Fence/Meshes/Fence_Merged/SM_wood_fence_type_02_A"));
	Meshes = { Log.Object, Plank.Object, Stone.Object, Block.Object, Fence.Object };
}

FString UPlanetSitesComponent::GetSitesShown() const
{
	TArray<FString> Names;
	for (const FShown& S : Shown) Names.Add(FString::Printf(TEXT("%s %d"), PlanetSites::KindName(S.Site.Kind), S.Pieces));
	return FString::Join(Names, TEXT(", "));
}

void UPlanetSitesComponent::Show(const PlanetSites::FSite& Site)
{
	TArray<PlanetSites::FPiece> Pieces;
	PlanetSites::Build(Atlas->GetShape(), Site, Pieces);
	FShown& New = Shown.AddDefaulted_GetRef();
	New.Site = Site;
	New.Pieces = Pieces.Num();
	const FVector Origin = Atlas->GetShape().Surface(Site.Dir);
	for (int32 Part = 0; Part < Meshes.Num(); ++Part)
	{
		UStaticMesh* Mesh = Meshes[Part];
		if (!Mesh) continue;
		const FBox Box = Mesh->GetBoundingBox();
		const FVector Full = Box.GetSize().ComponentMax(FVector(1.0));
		TArray<FTransform> Places;
		for (const PlanetSites::FPiece& P : Pieces)
		{
			if (int32(P.Part) != Part) continue;
			// The mesh fills the box of the piece, whatever its own size and pivot.
			const FVector Scale = P.Size / Full;
			const FQuat Turn = P.Place.GetRotation();
			Places.Emplace(Turn, P.Place.GetLocation() - Origin - Turn.RotateVector(Box.GetCenter() * Scale), Scale);
		}
		if (Places.Num() == 0) continue;
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetupAttachment(this);
		C->SetRelativeLocation(Origin);
		C->SetCollisionProfileName(TEXT("BlockAll"));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		C->AddInstances(Places, false, false);
		New.Parts.Add(C);
	}
	if (Site.Kind == PlanetSites::EKind::Cave) ShowCave(New);
}

void UPlanetSitesComponent::ShowCave(FShown& Place)
{
	const FPlanetShape& Shape = Atlas->GetShape();
	PlanetCaves::FMesh Cave;
	PlanetCaves::Build(Shape, Place.Site, Cave);
	UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	C->SetMobility(EComponentMobility::Movable);
	C->bUseAsyncCooking = true;
	C->SetupAttachment(this);
	C->SetRelativeLocation(Cave.Origin);
	// What the ground material reads, as on the squares of the planet.
	C->SetCustomPrimitiveDataVector3(0, Cave.Origin);
	C->SetCustomPrimitiveDataFloat(3, float(Shape.Radius));
	C->SetCustomPrimitiveDataVector3(4, PlanetDetail::TextureOffset(Cave.Origin));
	C->SetCollisionProfileName(TEXT("BlockAll"));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	int32 Index = 0;
	for (const FPlanetSection* S : { &Cave.Walls, &Cave.Patch })
	{
		C->CreateMeshSection_LinearColor(Index, S->Vertices, S->Triangles, S->Normals, TArray<FVector2D>(), S->TintRG, S->TintB,
			TArray<FVector2D>(), S->Colors, TArray<FProcMeshTangent>(), true, false);
		C->SetMaterial(Index++, Ground);
	}
	Place.Parts.Add(C);
	for (const FVector& At : Cave.Lights)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(this);
		Light->SetRelativeLocation(Cave.Origin + At);
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(350.f);
		Light->SetLightColor(FLinearColor(1.f, 0.72f, 0.42f));
		Light->SetAttenuationRadius(1600.f);
		Light->SetSourceRadius(40.f);
		Light->RegisterComponent();
		Place.Parts.Add(Light);
	}
}

void UPlanetSitesComponent::Hide(int32 Index)
{
	for (const TWeakObjectPtr<USceneComponent>& C : Shown[Index].Parts)
	{
		if (C.IsValid()) C->DestroyComponent();
	}
	Shown.RemoveAtSwap(Index);
}

void UPlanetSitesComponent::Update(const TSharedPtr<PlanetSites::FAtlas>& Planet, const FVector& LocalView)
{
	if (Atlas != Planet)
	{
		while (Shown.Num() > 0) Hide(Shown.Num() - 1);
		Atlas = Planet;
		LastLook = FVector(1.0e30);
	}
	if (!Atlas.IsValid() || FVector::DistSquared(LocalView, LastLook) < FMath::Square(1000.0)) return;
	LastLook = LocalView;
	const double Radius = Atlas->GetShape().Radius;
	TArray<PlanetSites::FSite> Here;
	// From high above nothing this small shows.
	if (LocalView.Size() - Radius < 1.0e6) Atlas->Near(LocalView.GetSafeNormal(), Range, Here);

	for (int32 i = Shown.Num() - 1; i >= 0; --i)
	{
		// Kept a little farther than where they appear, so that they do not come and go at the edge.
		if (FVector::Dist(Shown[i].Site.Dir, LocalView.GetSafeNormal()) * Radius < Range * 1.15 && LocalView.Size() - Radius < 1.2e6) continue;
		Hide(i);
	}
	for (const PlanetSites::FSite& Site : Here)
	{
		if (!Shown.ContainsByPredicate([&Site](const FShown& S) { return S.Site.Seed == Site.Seed && S.Site.Dir.Equals(Site.Dir, 1.0e-12); })) Show(Site);
	}
	for (FShown& S : Shown)
	{
		const bool bSolid = FVector::Dist(Atlas->GetShape().Surface(S.Site.Dir), LocalView) < PlanetSites::Reach(S.Site.Kind) + SolidRange;
		if (bSolid == S.bSolid) continue;
		S.bSolid = bSolid;
		for (const TWeakObjectPtr<USceneComponent>& Part : S.Parts)
		{
			if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(Part.Get())) C->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
}
