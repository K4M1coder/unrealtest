#include "PlanetSitesView.h"
#include "PlanetCaves.h"
#include "PlanetSiteDressing.h"
#include "PlanetDetail.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "PlanetSky.h"
#include "ProceduralPlanet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Async/Async.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<float> CVarCaveDay(TEXT("planet.CaveDay"), 2.5f, TEXT("Daylight that comes in by the mouth of a cave, candelas for a sun of 1."));
static TAutoConsoleVariable<float> CVarCaveGlow(TEXT("planet.CaveGlow"), 0.15f,
	TEXT("Brightness of one patch of glowing mushrooms (read when a cave is laid out)."));

static TAutoConsoleVariable<float> CVarCaveSoak(TEXT("planet.CaveSoak"), -1.f,
	TEXT("Rain that sank into the ground above the caves, 0..1; negative: what the weather gave."));

namespace
{
	// Custom floats of a cave's mesh. The ground around its mouth reads those up to 8 (build_terrain.py).
	constexpr int32 CaveSurfaceSlot = 10, CaveSoakSlot = 11;
}

UPlanetSitesComponent::UPlanetSitesComponent()
{
	// In the order of EPart: log, plank, stone, block, fence. All have their long side along X.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Log(TEXT("/Game/Meadow_Environment_Set/Environment/Fence/Meshes/Fence_Construction_Set/SM_wood_log_01"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plank(TEXT("/Game/Meadow_Environment_Set/Environment/Fence/Meshes/Fence_Construction_Set/SM_thick_board"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Stone(TEXT("/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Rock_02/S_Rock_02"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Slab_02/S_Cliff_Slab_02"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Fence(TEXT("/Game/Meadow_Environment_Set/Environment/Fence/Meshes/Fence_Merged/SM_wood_fence_type_02_A"));
	// In the order of PlanetCaves::EDecor.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Mushroom(TEXT("/Game/Meadow_Environment_Set/Environment/Foliage/Meshes/SM_mushroom_01"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Tall(TEXT("/Game/Meadow_Environment_Set/Environment/Foliage/Meshes/SM_mushroom_02"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Pebbles(TEXT("/Game/Brushify/Materials/Landscape/ProceduralMeshes/Rocks/Pebbles_01/S_Pebbles_01_mud"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Fern(TEXT("/Game/NordicForest/Meshes/SM_Fern_A"));
	CaveMeshes = { Mushroom.Object, Tall.Object, Stone.Object, Pebbles.Object, Fern.Object };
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
	if (APlanetSiteDressing::Has(Site.Kind))
	{
		New.Dressing = GetWorld()->SpawnActor<APlanetSiteDressing>();
		if (New.Dressing.IsValid()) New.Dressing->Lay(Atlas, Site, this);
	}
	if (Site.Kind == PlanetSites::EKind::Cave)
	{
		New.Cave = Async(EAsyncExecution::ThreadPool, [Planet = Atlas, Site]()
		{
			TSharedPtr<PlanetCaves::FMesh> Mesh = MakeShared<PlanetCaves::FMesh>();
			PlanetCaves::Build(Planet->GetShape(), Site, *Mesh);
			return Mesh;
		});
	}
}

void UPlanetSitesComponent::ShowCave(FShown& Place, const PlanetCaves::FMesh& Cave)
{
	const FPlanetShape& Shape = Atlas->GetShape();
	UMaterialInterface* Rock = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCave.M_PlanetCave"));
	UMaterialInterface* Glowing = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_CaveMushroom.M_CaveMushroom"));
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
	C->SetCollisionEnabled(Place.bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	int32 Index = 0;
	for (const FPlanetSection* S : { &Cave.Patch, &Cave.Walls, &Cave.Columns })
	{
		C->CreateMeshSection_LinearColor(Index, S->Vertices, S->Triangles, S->Normals, TArray<FVector2D>(), S->TintRG, S->TintB,
			TArray<FVector2D>(), S->Colors, TArray<FProcMeshTangent>(), true, false);
		C->SetMaterial(Index, Index > 0 && Rock ? Rock : Ground.Get());
		++Index;
	}
	Place.Parts.Add(C);
	{
		// What the land above holds, over the middle of the cave; and it has been raining for a while already if it rains now.
		const FVector Over = Place.Site.At(Shape.Radius, 0.5 * PlanetCaves::Length, PlanetCaves::Axis(Place.Site, 0.5 * PlanetCaves::Length));
		const double H = Shape.Height(Over);
		Place.Surface = Shape.GroundWater(Shape.Climate(Over, H), Shape.Biome(Over, H, Shape.Weights(Over, H, 1.0)), H);
		const AProceduralPlanet* World = Cast<AProceduralPlanet>(GetOwner());
		if (World && World->SkyView.IsValid()) Place.Soak = PlanetUnderground::StepSoak(0.0, World->SkyView->Shown().Rain, World->SkyView->Air().TemperatureC, 200.0);
		if (Place.Site.bStream) Place.Surface = FMath::Max(Place.Surface, 0.55);   // its spray and its breath
		C->SetCustomPrimitiveDataFloat(CaveSurfaceSlot, float(Place.Surface));
		Place.Rock = C;
	}
	if (UMaterialInterface* River = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetRiver.M_PlanetRiver")); River && Cave.Water.Num() > 0)
	{
		// The colour the sky gives to open water does not reach this one.
		UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(River, this);
		Dark->SetScalarParameterValue(TEXT("OpenSky"), 0.f);
		UMaterialInterface* Fall = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_CaveFall.M_CaveFall"));
		UProceduralMeshComponent* Water = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Water->SetMobility(EComponentMobility::Movable);
		Water->SetupAttachment(this);
		Water->SetRelativeLocation(Cave.Origin);
		Water->SetCustomPrimitiveDataVector3(0, Cave.Origin);
		Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Water->SetCanEverAffectNavigation(false);
		Water->SetCastShadow(false);
		Water->RegisterComponent();
		for (int32 i = 0; i < Cave.Water.Num(); ++i)
		{
			const FPlanetSheet& Sheet = Cave.Water[i];
			Water->CreateMeshSection_LinearColor(i, Sheet.Vertices, Sheet.Triangles, Sheet.Normals, TArray<FVector2D>(), Sheet.FlowXY, Sheet.FlowZ,
				TArray<FVector2D>(), Sheet.Colors, TArray<FProcMeshTangent>(), false, false);
			Water->SetMaterial(i, i == 1 && Fall ? Fall : Dark);
		}
		Place.Decor.Add(Water);
	}
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Mote.M_Mote"));
	if (Plane && Water && Cave.Drips.Num() > 0)
	{
		UInstancedStaticMeshComponent* Drops = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Drops->SetMobility(EComponentMobility::Movable);
		Drops->SetStaticMesh(Plane);
		Drops->SetupAttachment(this);
		Drops->SetRelativeLocation(Cave.Origin);
		Drops->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Drops->SetCastShadow(false);
		Drops->SetVisibleInRayTracing(false);
		Drops->bAffectDynamicIndirectLighting = false;
		Drops->bAffectDistanceFieldLighting = false;
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Water, Drops);
		Look->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.12f, 0.13f, 0.14f));   // M_Mote shines a little: no spark in the dark
		Drops->SetMaterial(0, Look);
		Drops->RegisterComponent();
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Cave.Drips.Num());
		Drops->AddInstances(Hidden, false, false);
		for (const PlanetCaves::FDrip& D : Cave.Drips) Place.Tips.Add(FVector4(D.Tip, D.Height));
		Place.Drops = Drops;
		Place.Decor.Add(Drops);
	}

	for (int32 Kind = 0; Kind < CaveMeshes.Num(); ++Kind)
	{
		UStaticMesh* Mesh = CaveMeshes[Kind];
		TArray<FTransform> Places;
		TArray<FLinearColor> Glows;
		for (const PlanetCaves::FDecor& D : Cave.Decor)
		{
			if (int32(D.Kind) != Kind) continue;
			Places.Emplace(D.Place.GetRotation(), D.Place.GetLocation(), FVector(D.Size));
			Glows.Add(D.Glow);
		}
		if (!Mesh || Places.Num() == 0) continue;
		const bool bGlows = Kind <= int32(PlanetCaves::EDecor::TallMushroom);
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Many->SetMobility(EComponentMobility::Movable);
		Many->SetStaticMesh(Mesh);
		Many->SetupAttachment(this);
		Many->SetRelativeLocation(Cave.Origin);
		Many->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Many->SetCanEverAffectNavigation(false);
		Many->SetCullDistances(0, 12000);
		if (bGlows)
		{
			Many->NumCustomDataFloats = 3;
			for (int32 m = 0; Glowing && m < Many->GetNumMaterials(); ++m) Many->SetMaterial(m, Glowing);
		}
		Many->RegisterComponent();
		Many->AddInstances(Places, false, false);
		for (int32 i = 0; bGlows && i < Glows.Num(); ++i)
		{
			Many->SetCustomData(i, { Glows[i].R, Glows[i].G, Glows[i].B }, i + 1 == Glows.Num());
		}
		Place.Decor.Add(Many);
	}

	// The sky light is put out under the rock (DimSky): what the mouth lets in is a window as wide as it, facing inwards.
	{
		const double R = Shape.Radius;
		auto On = [&](double X, double Up) { return Place.Site.At(R, X, PlanetCaves::Axis(Place.Site, X)) * (R + Place.Site.Level + PlanetCaves::Floor(Place.Site, X) + Up); };
		URectLightComponent* Day = NewObject<URectLightComponent>(GetOwner(), NAME_None, RF_Transient);
		Day->SetMobility(EComponentMobility::Movable);
		Day->SetupAttachment(this);
		Day->SetRelativeLocation(On(150.0, 0.5 * PlanetCaves::Headroom(Place.Site, 150.0)));
		Day->SetRelativeRotation((On(700.0, 100.0) - On(150.0, 150.0)).Rotation());
		Day->SetIntensityUnits(ELightUnits::Candelas);
		Day->SetIntensity(0.f);
		Day->SetSourceWidth(float(1.6 * PlanetCaves::HalfWidth(Place.Site, 150.0)));
		Day->SetSourceHeight(float(0.8 * PlanetCaves::Headroom(Place.Site, 150.0)));
		Day->SetBarnDoorLength(0.f);
		Day->SetLightColor(FLinearColor(0.78f, 0.88f, 1.f));
		Day->SetAttenuationRadius(3200.f);
		Day->MaxDrawDistance = 9000.f;
		Day->RegisterComponent();
		Place.Mouth = Day;
		Place.Decor.Add(Day);
	}

	// The light the mushrooms give: weak, close to them, of their colour.
	for (const PlanetCaves::FGlow& Glow : Cave.Glows)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(this);
		Light->SetRelativeLocation(Cave.Origin + Glow.At);
		// A soft fall-off: the glow is spread over the patch, no point of it burns the rock.
		Light->bUseInverseSquaredFalloff = false;
		Light->SetLightFalloffExponent(float(PlanetCaves::GlowFalloff));
		Light->SetIntensity(CVarCaveGlow.GetValueOnGameThread());
		Light->SetLightColor(FMath::Lerp(Glow.Color, FLinearColor::White, 0.5f));
		Light->SetAttenuationRadius(float(Glow.Reach));
		Light->SetSourceRadius(45.f);
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		Place.Decor.Add(Light);
	}
}

double UPlanetSitesComponent::StreamDepth(const FVector& Local) const
{
	double Deep = 0.0;
	for (const FShown& S : Shown)
	{
		if (S.Site.bStream && S.bSolid) Deep = FMath::Max(Deep, PlanetCaves::StreamDepth(S.Site, Atlas->GetShape().Radius, Local.GetSafeNormal(), Local.Size() - Atlas->GetShape().Radius));
	}
	return Deep;
}

void UPlanetSitesComponent::Seep(const FVector& LocalView)
{
	Around = PlanetUnderground::FAround();
	const AProceduralPlanet* World = Cast<AProceduralPlanet>(GetOwner());
	if (!World || !GetWorld()) return;
	const double SoakAsked = CVarCaveSoak.GetValueOnGameThread(), Time = GetWorld()->GetTimeSeconds();
	const FPlanetShape& Shape = Atlas->GetShape();
	const FVector Dir = LocalView.GetSafeNormal();
	const double Height = LocalView.Size() - Shape.Radius;
	for (FShown& S : Shown)
	{
		UPrimitiveComponent* Rock = S.Rock.Get();
		if (!Rock) continue;
		if (World->SkyView.IsValid()) S.Soak = PlanetUnderground::StepSoak(S.Soak, World->SkyView->Shown().Rain, World->SkyView->Air().TemperatureC, GetWorld()->GetDeltaSeconds());
		const double Soak = SoakAsked >= 0.0 ? FMath::Min(SoakAsked, 1.0) : S.Soak;
		if (FMath::Abs(Soak - S.SoakShown) > 0.01)
		{
			S.SoakShown = Soak;
			Rock->SetCustomPrimitiveDataFloat(CaveSoakSlot, float(Soak));
		}
		Around.FogStart = FMath::Max(Around.FogStart, PlanetCaves::FogStart(S.Site, Shape.Radius, Dir, Height));
		const double Left = PlanetCaves::Daylight(S.Site, Shape.Radius, Dir, Height);
		if (Left < Around.Outside)
		{
			Around.Outside = Left;
			Around.Roof = FMath::Max(0.0, Shape.Height(Dir) - Height);
			Around.Damp = PlanetUnderground::Damp(S.Surface, Around.Roof, Soak);
		}
		if (S.Site.bStream && PlanetCaves::Inside(S.Site, Shape.Radius, Dir, Height, 100.0))
		{
			const double Fall = FVector::Dist(LocalView, PlanetCaves::StreamPoint(S.Site, Shape.Radius, 0.0));
			const double Run = FVector::Dist(LocalView, PlanetCaves::StreamPoint(S.Site, Shape.Radius, S.Site.Where(Shape.Radius, Dir).X));
			Around.Stream = FMath::Max(1.0 / (1.0 + FMath::Square(Fall / 450.0)), 0.35 / (1.0 + FMath::Square(Run / 250.0)));
		}
		UInstancedStaticMeshComponent* Drops = S.Drops.Get();
		if (!Drops) continue;
		const bool bNear = PlanetCaves::Inside(S.Site, Shape.Radius, Dir, Height, 300.0);
		if (Drops->IsVisible() != bNear) Drops->SetVisibility(bNear);
		if (!bNear) continue;
		const FVector Eye = LocalView - Drops->GetRelativeLocation();
		TArray<FTransform> Places;
		Places.Reserve(S.Tips.Num());
		for (int32 i = 0; i < S.Tips.Num(); ++i)
		{
			const FVector Tip(S.Tips[i]);
			const double Fallen = PlanetUnderground::Drop(i, Time, PlanetUnderground::Damp(S.Surface, Around.Roof, Soak), S.Tips[i].W, 980.0 * World->GetGravityShare());
			const FVector At = Tip - Dir * Fallen, ToEye = Eye - At;
			if (Fallen < 0.0 || ToEye.SizeSquared() < 900.0)
			{
				Places.Emplace(FQuat::Identity, Tip, FVector::ZeroVector);
				continue;
			}
			// A speck stretched by its speed, seen from the side: the plane faces the eye, its long side is upright.
			const double Tall = 0.007 + 0.00006 * Fallen;
			Places.Emplace(FRotationMatrix::MakeFromXZ(Dir, ToEye).ToQuat(), At, FVector(Tall, 0.005, 1.0));
		}
		Drops->BatchUpdateInstancesTransforms(0, Places, false, false, true);
	}
}

void UPlanetSitesComponent::DimSky(const FVector& LocalView)
{
	double Left = 1.0;
	for (const FShown& S : Shown)
	{
		if (S.Site.Kind == PlanetSites::EKind::Cave)
		{
			Left = FMath::Min(Left, PlanetCaves::Daylight(S.Site, Atlas->GetShape().Radius, LocalView.GetSafeNormal(), LocalView.Size() - Atlas->GetShape().Radius));
		}
	}
	const AProceduralPlanet* World = Cast<AProceduralPlanet>(GetOwner());
	const float Outside = World && World->SkyView.IsValid() ? World->SkyView->Illuminance() * (1.f - 0.6f * World->SkyView->Shown().Cloud) : 0.f;
	for (const FShown& S : Shown)
	{
		// The window takes over as the sky light goes out.
		if (URectLightComponent* Day = S.Mouth.Get()) Day->SetIntensity(CVarCaveDay.GetValueOnGameThread() * Outside * float(1.0 - Left));
	}
	const float Gain = World && World->SkyView.IsValid() ? World->SkyView->GetAmbientGain() : 1.f;
	if (Left == Daylight && Gain == Ambient) return;
	if (!Sky.IsValid())
	{
		for (TActorIterator<ASkyLight> It(GetWorld()); It && !Sky.IsValid(); ++It) Sky = It->GetLightComponent();
		if (!Sky.IsValid()) return;
		SkyIntensity = Sky->Intensity;
		// The light across from the sun casts shadows at night only (PlanetSky): by day it would shine through the rock.
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			const UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
			if (!Light || (Light->IsUsedAsAtmosphereSunLight() && Light->GetAtmosphereSunLightIndex() == 0)) continue;
			NightFill = It->GetLightComponent();
			NightIntensity = NightFill->Intensity;
		}
	}
	Daylight = Left;
	Ambient = Gain;
	Sky->SetIntensity(SkyIntensity * Gain * float(Left));
	if (NightFill.IsValid()) NightFill->SetIntensity(NightIntensity * float(Left));
}

void UPlanetSitesComponent::Hide(int32 Index)
{
	for (const TWeakObjectPtr<USceneComponent>& C : Shown[Index].Parts)
	{
		if (C.IsValid()) C->DestroyComponent();
	}
	for (const TWeakObjectPtr<USceneComponent>& C : Shown[Index].Decor)
	{
		if (C.IsValid()) C->DestroyComponent();
	}
	if (Shown[Index].Dressing.IsValid()) Shown[Index].Dressing->Destroy();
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
	if (!Atlas.IsValid()) return;
	for (FShown& S : Shown)
	{
		if (S.Cave.IsValid() && S.Cave.IsReady()) ShowCave(S, *S.Cave.Consume());
	}
	DimSky(LocalView);
	Seep(LocalView);
	if (FVector::DistSquared(LocalView, LastLook) < FMath::Square(1000.0)) return;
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
