#include "PlanetSiteDressing.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Data/PCGBasePointData.h"
#include "PCGComponent.h"
#include "PCGContext.h"
#include "PCGGraph.h"
#include "PCGPin.h"

APlanetSiteDressing::APlanetSiteDressing()
{
	PrimaryActorTick.bCanEverTick = false;
	// PCG works in the box of its actor and refuses one without.
	UBoxComponent* Room = CreateDefaultSubobject<UBoxComponent>(TEXT("Room"));
	Room->SetBoxExtent(FVector(2000.0, 2000.0, 1000.0));
	Room->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Room->SetGenerateOverlapEvents(false);
	Room->SetCanEverAffectNavigation(false);
	RootComponent = Room;
	RootComponent->SetMobility(EComponentMobility::Movable);
	Graph = CreateDefaultSubobject<UPCGComponent>(TEXT("Graph"));
	Graph->GenerationTrigger = EPCGComponentGenerationTrigger::GenerateOnDemand;
}

void APlanetSiteDressing::Lay(const TSharedPtr<PlanetSites::FAtlas>& InAtlas, const PlanetSites::FSite& InSite, USceneComponent* Under)
{
	Atlas = InAtlas;
	Site = InSite;
	Pieces.Reset();
	PlanetSites::Build(Atlas->GetShape(), Site, Pieces);
	AttachToComponent(Under, FAttachmentTransformRules::KeepRelativeTransform);
	// X along the site, Z up: the grid of the graph is laid in this frame.
	SetActorRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(Site.Forward, Site.Dir).ToQuat(), Atlas->GetShape().Surface(Site.Dir)));
	// Not found by the constructor: the graphs use a node of this very module, not there yet when its classes are made.
	// The folder is always cooked (DefaultGame.ini).
	UPCGGraph* Use = LoadObject<UPCGGraph>(nullptr, Site.Kind == PlanetSites::EKind::Camp ? TEXT("/Game/ProceduralPlanet/Explorer/PCG_SiteCamp.PCG_SiteCamp")
		: TEXT("/Game/ProceduralPlanet/Explorer/PCG_SiteRuins.PCG_SiteRuins"));
	if (!Use) return;
	Graph->Seed = Site.Seed;
	// The planet may turn under the player while the graph runs, over several frames: what it lays is put back on its ground.
	const FTransform Asked = GetActorTransform();
	Graph->OnPCGGraphGeneratedDelegate.AddWeakLambda(this, [this, Asked](UPCGComponent*)
	{
		const FTransform Turned = Asked.Inverse() * GetActorTransform();
		TInlineComponentArray<UInstancedStaticMeshComponent*> Laid(this);
		for (UInstancedStaticMeshComponent* C : Laid)
		{
			C->SetCanEverAffectNavigation(false);
			// Attached before the turn or after it, only the first kind has moved already.
			if (!C->GetAttachParent()) C->SetWorldTransform(C->GetComponentTransform() * Turned);
		}
	});
	Graph->SetGraphLocal(Use);
	Graph->GenerateLocal(true);
}

int32 APlanetSiteDressing::GetCount() const
{
	int32 Count = 0;
	TInlineComponentArray<UInstancedStaticMeshComponent*> Laid(this);
	for (const UInstancedStaticMeshComponent* C : Laid) Count += C->GetInstanceCount();
	return Count;
}

bool APlanetSiteDressing::Project(double X, double Y, int32 Index, FTransform& OutWorld, float& OutDensity) const
{
	const FPlanetShape& Shape = Atlas->GetShape();
	const double Share = PlanetSites::OpenGround(Shape, Site, Pieces, X, Y);
	if (Share <= 0.0) return false;
	const FVector Dir = Site.At(Shape.Radius, X, Y);
	const FTransform Planet = RootComponent->GetAttachParent()->GetComponentTransform();
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	constexpr double Span = 60.0;
	const FVector At = Shape.Surface(Dir);
	const FVector Up = FVector::CrossProduct(Shape.Surface((Dir + T * (Span / Shape.Radius)).GetSafeNormal()) - At, Shape.Surface((Dir + B * (Span / Shape.Radius)).GetSafeNormal()) - At).GetSafeNormal();
	const FVector Normal = FVector::DotProduct(Up, Dir) < 0.0 ? -Up : Up;
	OutWorld = FTransform(FRotationMatrix::MakeFromZX(Normal, Site.Forward).ToQuat(), At) * Planet;
	const FRandomStream Rng(HashCombine(Site.Seed, Index));
	OutDensity = float(Share * Rng.GetFraction());
	return true;
}

/** The planet is asked on the game thread, for a few hundred points at most. */
class FPCGPlanetGroundElement : public IPCGElement
{
public:
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext*) const override { return true; }
	virtual bool IsCacheable(const UPCGSettings*) const override { return false; }
	virtual bool SupportsBasePointDataInputs(FPCGContext*) const override { return true; }

protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override
	{
		const UPCGPlanetGroundSettings* Settings = Context->GetInputSettings<UPCGPlanetGroundSettings>();
		const UPCGComponent* Source = Cast<UPCGComponent>(Context->ExecutionSource.GetObject());
		const APlanetSiteDressing* Dressing = Source ? Cast<APlanetSiteDressing>(Source->GetOwner()) : nullptr;
		if (!Dressing) return true;   // the graph opened alone in the editor: nothing to lay it on
		for (const FPCGTaggedData& Input : Context->InputData.GetInputsByPin(PCGPinConstants::DefaultInputLabel))
		{
			const UPCGBasePointData* In = Cast<UPCGBasePointData>(Input.Data);
			if (!In) continue;
			TArray<int32> Kept;
			TArray<FTransform> Places;
			TArray<float> Densities;
			const auto From = In->GetConstTransformValueRange();
			for (int32 i = 0; i < In->GetNumPoints(); ++i)
			{
				const FVector Local = Dressing->GetActorTransform().InverseTransformPosition(From[i].GetLocation());
				const FRandomStream Rng(HashCombine(Source->Seed, i * 7 + 1));
				FTransform Place;
				float Density = 0.f;
				if (!Dressing->Project(Local.X + Rng.FRandRange(-1.0, 1.0) * Settings->Jitter, Local.Y + Rng.FRandRange(-1.0, 1.0) * Settings->Jitter, i, Place, Density)) continue;
				Kept.Add(i);
				Places.Add(Place);
				Densities.Add(Density);
			}
			UPCGBasePointData* Out = FPCGContext::NewPointData_AnyThread(Context);
			Out->InitializeFromData(In);
			Out->SetPointsFrom(In, Kept);
			Out->AllocateProperties(EPCGPointNativeProperties::Transform | EPCGPointNativeProperties::Density | EPCGPointNativeProperties::Seed);
			auto Transforms = Out->GetTransformValueRange();
			auto Density = Out->GetDensityValueRange();
			auto Seeds = Out->GetSeedValueRange();
			for (int32 k = 0; k < Kept.Num(); ++k)
			{
				Transforms[k] = Places[k];
				Density[k] = Densities[k];
				Seeds[k] = int32(HashCombine(Source->Seed, Kept[k] * 13 + 5) & 0x7fffffff);
			}
			Context->OutputData.TaggedData.Emplace_GetRef(Input).Data = Out;
		}
		return true;
	}
};

FPCGElementPtr UPCGPlanetGroundSettings::CreateElement() const
{
	return MakeShared<FPCGPlanetGroundElement>();
}
