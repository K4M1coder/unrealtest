#include "PlanetFaunaView.h"
#include "PlanetFauna.h"
#include "PlanetFaunaModel.h"
#include "PlanetHerdMass.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlanetGear.h"
#include "PlanetShape.h"
#include "PlanetHydrology.h"
#include "ProceduralPlanet.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace PlanetFauna;

namespace
{
	uint32 Mix(uint32 A, uint32 B)
	{
		return HashCombineFast(A * 2654435761u, B + 0x9e3779b9u);
	}
}

double UPlanetFaunaComponent::SizeOf(const FString& Name)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		if (FString(GetSpecies(i).Name).Contains(Name)) return GetSpecies(i).SizeCm;
	}
	return 0.0;
}

FString UPlanetFaunaComponent::GetSpeciesShown() const
{
	TArray<FString> Names;
	for (const FGroup& G : Groups) Names.AddUnique(GetSpecies(G.Species).Name);
	return FString::Join(Names, TEXT(","));
}

FVector UPlanetFaunaComponent::NearestAnimal(FVector World, const FString& Name) const
{
	FVector Best = FVector::ZeroVector;
	double BestDistance = TNumericLimits<double>::Max();
	for (const TPair<int32, FBody>& Pair : Bodies)
	{
		if (!Name.IsEmpty() && !FString(GetSpecies(Pair.Key).Name).Contains(Name)) continue;
		const UInstancedStaticMeshComponent* Trunk = Pair.Value.Skin;
		if (!Trunk) continue;
		for (int32 i = 0; i < Trunk->GetInstanceCount(); ++i)
		{
			FTransform T;
			Trunk->GetInstanceTransform(i, T, true);
			if (T.GetScale3D().IsNearlyZero()) continue;  // a spare instance
			const double D = FVector::DistSquared(T.GetLocation(), World);
			if (D < BestDistance)
			{
				BestDistance = D;
				Best = T.GetLocation();
			}
		}
	}
	return Best;
}

FVector4 UPlanetFaunaComponent::CrowdAround(FVector World, const FString& Name) const
{
	FVector Middle = World;
	double Wide = 0.0;
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		FVector Sum = FVector::ZeroVector;
		double Off = 0.0;
		int32 Many = 0;
		for (const TPair<int32, FBody>& Pair : Bodies)
		{
			const UInstancedStaticMeshComponent* Trunk = Pair.Value.Skin;
			if (!Trunk || !FString(GetSpecies(Pair.Key).Name).Contains(Name)) continue;
			for (int32 i = 0; i < Trunk->GetInstanceCount(); ++i)
			{
				FTransform T;
				Trunk->GetInstanceTransform(i, T, true);
				const double D = FVector::Dist(T.GetLocation(), Middle);
				if (T.GetScale3D().IsNearlyZero() || D > 12000.0) continue;
				Sum += T.GetLocation() - World;
				Off += D * D;
				++Many;
			}
		}
		if (!Many) break;
		Middle = World + Sum / Many;
		Wide = 1.4 * FMath::Sqrt(Off / Many);
	}
	return FVector4(Middle, Wide);
}

UPlanetFaunaComponent::FQuarry UPlanetFaunaComponent::Shoot(const FVector& A, const FVector& B)
{
	FQuarry Out;
	double Best = TNumericLimits<double>::Max();
	FIntPoint Who(0, INDEX_NONE);
	FTransform Body;
	for (const TPair<int32, FBody>& Pair : Bodies)
	{
		const FSpecies& S = GetSpecies(Pair.Key);
		if (!Pair.Value.Skin || S.SizeCm < 12.0) continue;
		// Half the height of the body and half its depth; a wingspan is mostly wings.
		const double Half = S.SizeCm * (S.Medium == EHabitat::Air ? 0.12 : 0.24);
		for (int32 i = 0; i < Pair.Value.Who.Num() && i < Pair.Value.Skin->GetInstanceCount(); ++i)
		{
			if (Pair.Value.Who[i].Y == INDEX_NONE) continue;
			FTransform T;
			Pair.Value.Skin->GetInstanceTransform(i, T, true);
			const FVector Middle = T.GetLocation() + T.GetUnitAxis(EAxis::Z) * (S.Medium == EHabitat::Land ? S.SizeCm * 0.38 : 0.0);
			const FVector Along = T.GetUnitAxis(EAxis::X) * (S.SizeCm * 0.25);
			FVector OnPath, OnBody;
			FMath::SegmentDistToSegmentSafe(A, B, Middle - Along, Middle + Along, OnPath, OnBody);
			if (FVector::Dist(OnPath, OnBody) > Half || FVector::DistSquared(OnPath, A) > Best) continue;
			Best = FVector::DistSquared(OnPath, A);
			Out.Species = Pair.Key;
			Out.Place = OnPath;
			Who = Pair.Value.Who[i];
			Body = T;
		}
	}
	if (Out.Species == INDEX_NONE) return Out;
	const FIntVector Key(Out.Species, Who.X, Who.Y);
	Startle(Out.Place, 6000.0);
	if (++Struck.FindOrAdd(Key) < PlanetGear::Arrows(GetSpecies(Out.Species).SizeCm)) return Out;
	Struck.Remove(Key);
	Missing.Add(Key);
	Out.bDown = true;
	FDown& D = Down.AddDefaulted_GetRef();
	const FTransform Local = Body.GetRelativeTransform(GetAttachParent() ? GetAttachParent()->GetComponentTransform() : FTransform::Identity);
	D.Species = Out.Species;
	D.Seed = Who.X;
	D.Member = Who.Y;
	D.Facing = Local.GetRotation();
	D.Place = Local.GetLocation();
	D.Since = Clock;
	const AProceduralPlanet* Planet = Cast<AProceduralPlanet>(GetOwner());
	D.Ground = Planet ? Planet->GetShape().Radius + FMath::Max(Planet->GroundAt(Body.GetLocation()), Planet->WaterLevelAt(Body.GetLocation())) : D.Place.Size();
	return Out;
}

double UPlanetFaunaComponent::Sight(const FVector& A, const FVector& B, double Else) const
{
	double Best = Else;
	for (const TPair<int32, FBody>& Pair : Bodies)
	{
		const FSpecies& S = GetSpecies(Pair.Key);
		if (!Pair.Value.Skin || S.SizeCm < 12.0) continue;
		for (int32 i = 0; i < Pair.Value.Who.Num() && i < Pair.Value.Skin->GetInstanceCount(); ++i)
		{
			if (Pair.Value.Who[i].Y == INDEX_NONE) continue;
			FTransform T;
			Pair.Value.Skin->GetInstanceTransform(i, T, true);
			const FVector Middle = T.GetLocation() + T.GetUnitAxis(EAxis::Z) * (S.Medium == EHabitat::Land ? S.SizeCm * 0.38 : 0.0);
			const FVector There = FMath::ClosestPointOnSegment(Middle, A, B);
			if (FVector::Dist(There, Middle) < S.SizeCm * 0.5 + 30.0) Best = FMath::Min(Best, FVector::Dist(There, A));
		}
	}
	return Best;
}

void UPlanetFaunaComponent::Startle(const FVector& World, double Within)
{
	const FVector Local = GetAttachParent() ? GetAttachParent()->GetComponentTransform().InverseTransformPositionNoScale(World) : World;
	Alarms.Add({ Local, Within, Clock + 3.0 });
	for (const FGroup& G : Groups)
	{
		if (G.Herd != INDEX_NONE) continue;   // those hear it as anything else that comes near
		// The homes are directions: compared at the height of what frightens them.
		if (FVector::Dist(G.Home * Local.Size(), Local) > Within + GroupReach(GetSpecies(G.Species))) continue;
		Frights.FindOrAdd(G.Seed).Until = Clock + 12.0;
	}
}

int32 UPlanetFaunaComponent::Gather(const FVector& World, double Reach, bool bLookOnly)
{
	const FVector Local = GetAttachParent() ? GetAttachParent()->GetComponentTransform().InverseTransformPositionNoScale(World) : World;
	for (int32 i = 0; i < Down.Num(); ++i)
	{
		const FDown& D = Down[i];
		if (Clock - D.Since < 1.0 || FVector::Dist(D.Place.GetSafeNormal() * D.Ground, Local) > Reach + GetSpecies(D.Species).SizeCm * 0.5) continue;
		const int32 Species = D.Species;
		if (!bLookOnly) Down.RemoveAt(i);
		return Species;
	}
	return INDEX_NONE;
}

UPlanetFaunaComponent::FBody& UPlanetFaunaComponent::BodyFor(int32 Species)
{
	if (FBody* Found = Bodies.Find(Species)) return *Found;
	FBody& Body = Bodies.Add(Species);
	const FSpecies& S = GetSpecies(Species);
	const FString Name = PlanetFaunaModel::AssetName(Species);
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(TEXT("/Game/ProceduralPlanet/Explorer/Fauna/") + Name + TEXT(".") + Name));
	if (!Mesh) return Body;
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh);
	C->SetNumCustomDataFloats(7);
	C->SetupAttachment(this);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(S.SizeCm >= 10.0);
	C->SetCullDistances(0, int32(FMath::Clamp(S.SizeCm * 400.0, 3000.0, Range)));
	// How far this body bows to graze and sinks to lie.
	const PlanetFaunaModel::FStance Stance = PlanetFaunaModel::StanceOf(Species);
	if (UMaterialInterface* Look = Mesh->GetMaterial(0))
	{
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Look, C);
		Own->SetVectorParameterValue(TEXT("Stance"), FLinearColor(Stance.ShoulderX, Stance.ShoulderZ, Stance.Bow, Stance.Sink));
		C->SetMaterial(0, Own);
	}
	C->RegisterComponent();
	Body.Skin = C;
	return Body;
}

void UPlanetFaunaComponent::Refresh(const FPlanetShape& Shape, const FVector& LocalView)
{
	// Wildlife cells: cubes of space cut by the planet's surface, one per column on average.
	const FVector ViewDir = LocalView.GetSafeNormal();
	const double Shell = Shape.Radius + Shape.Height(ViewDir);
	const FIntVector Cell(FMath::FloorToInt32(LocalView.X / CellSize), FMath::FloorToInt32(LocalView.Y / CellSize), FMath::FloorToInt32(LocalView.Z / CellSize));
	const int32 Reach = FMath::CeilToInt32(Range / CellSize) + 1;

	struct FFound { FVector Dir; int64 Id; double Distance; };
	TArray<FFound> Found;
	for (int32 i = -Reach; i <= Reach; ++i)
	for (int32 j = -Reach; j <= Reach; ++j)
	for (int32 k = -Reach; k <= Reach; ++k)
	{
		const FIntVector C = Cell + FIntVector(i, j, k);
		const FVector Middle = (FVector(C) + FVector(0.5)) * CellSize;
		if (FMath::Abs(Middle.Size() - Shell) > CellSize * 0.5) continue;
		const FVector Dir = Middle.GetSafeNormal();
		const double Distance = FVector::Dist(Dir * Shell, LocalView);
		if (Distance > Range) continue;
		const int64 Id = (int64(C.X & 0x1FFFFF) << 42) | (int64(C.Y & 0x1FFFFF) << 21) | int64(C.Z & 0x1FFFFF);
		Found.Add({ Dir, Id, Distance });
	}
	Found.Sort([](const FFound& A, const FFound& B) { return A.Distance < B.Distance; });

	TArray<FGroup> Next;
	TArray<int32> Here;
	int32 Alive = 0;
	for (const FFound& F : Found)
	{
		if (Next.Num() >= MaxGroups) break;
		const double H = Shape.Height(F.Dir);
		const double Water = Shape.WaterLevel(F.Dir);
		const double Slope = FVector::DotProduct(Shape.Normal(F.Dir, 150.0), F.Dir);
		const EPlanetBiome Biome = Shape.Biome(F.Dir, H, Shape.Weights(F.Dir, H, Slope), Slope);
		const double Temperature = Shape.Climate(F.Dir, FMath::Max(H, Water)).TemperatureC;
		const EDepth Depth = DepthAt(Biome, H, Shape.OceanDepth);
		const bool bSea = Biome == EPlanetBiome::Underwater || Biome == EPlanetBiome::Trench;
		SpeciesInCell(Shape.Seed, F.Id, Biome, bSea ? WaterTemperature(Temperature, Depth == EDepth::Surface ? 0.0 : Water - H, Shape.OceanDepth) : Temperature, Depth, Here);
		if (bSea && Depth != EDepth::Surface)
		{
			// The open sea: those of the surface swim above those of the bottom.
			TArray<int32> Above;
			SpeciesInCell(Shape.Seed, F.Id, EPlanetBiome::Underwater, Temperature, EDepth::Surface, Above);
			for (int32 Species : Above) Here.AddUnique(Species);
		}
		for (int32 Species : Here)
		{
			if (Next.Num() >= MaxGroups) break;
			// Sea animals keep to the sea: a river or a lake bed also reads as under water.
			if (GetSpecies(Species).Medium == EHabitat::Sea && (Water > 50.0 || H > Water - LeastDepth(GetSpecies(Species)))) continue;
			FGroup& G = Next.AddDefaulted_GetRef();
			G.Species = Species;
			G.Seed = int32(Mix(uint32(F.Id) ^ uint32(F.Id >> 32), uint32(Species)));
			// Somewhere in the cell, not all at its middle.
			FVector T, B;
			F.Dir.FindBestAxisVectors(T, B);
			FRandomStream Rng(G.Seed);
			const double Aside = CellSize * 0.35 / Shape.Radius;
			G.Home = (F.Dir + (T * Rng.FRandRange(-1.0, 1.0) + B * Rng.FRandRange(-1.0, 1.0)) * Aside).GetSafeNormal();
			G.Home.FindBestAxisVectors(G.Along, G.Across);
			G.Water = Shape.WaterLevel(G.Home);
			if (PlanetHerd::Lives(GetSpecies(Species)))
			{
				// One already there goes on with its life; a new one comes with the size its place gives it.
				FGroup* Known = Groups.FindByPredicate([&G](const FGroup& O) { return O.Seed == G.Seed && O.Species == G.Species && O.Herd != INDEX_NONE; });
				if (Known)
				{
					Alive += Herds->Get(Known->Herd).Are.Num();
					FGroup Same = MoveTemp(*Known);
					Known->Herd = INDEX_NONE;
					G = MoveTemp(Same);
					continue;
				}
				const int32 Many = PlanetHerd::SizeOf(Species, G.Seed);
				if (Alive + Many > MaxAlive) { Next.Pop(); continue; }
				Alive += Many;
				G.Spread = { Rng.FRand() };
				G.Square = float(FMath::Clamp(GetSpecies(Species).SizeCm * 0.9, 120.0, 300.0));
				G.Under = Shape.Height(G.Home);
				G.Herd = Herds->Add(Species, G.Seed, Many, Clock);
				continue;
			}
			const int32 Count = ShownCount(GetSpecies(Species), FMath::Min(MaxPerGroup, BandLimit(GetSpecies(Species).Band)));
			G.Ground.Init(Shape.Height(G.Home), Count);
			G.Rise.Init(0.f, Count);
			G.Side.Init(0, Count);
			G.Spread.SetNum(Count);
			for (float& U : G.Spread) U = Rng.FRand();
			// A group already there keeps its footing: from the height of its centre every animal would hop at each refresh.
			const FGroup* Was = Groups.FindByPredicate([&G](const FGroup& O) { return O.Seed == G.Seed && O.Species == G.Species; });
			if (Was && Was->Ground.Num() == Count)
			{
				G.Ground = Was->Ground;
				G.Rise = Was->Rise;
				G.Side = Was->Side;
			}
		}
	}
	for (const FGroup& Gone : Groups) if (Gone.Herd != INDEX_NONE) Herds->Remove(Gone.Herd);
	Groups = MoveTemp(Next);
}

void UPlanetFaunaComponent::BeginDestroy()
{
	Herds.Reset();
	Super::BeginDestroy();
}

void UPlanetFaunaComponent::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	UPlanetFaunaComponent* This = CastChecked<UPlanetFaunaComponent>(InThis);
	if (This->Herds) This->Herds->Keep(Collector);
	Super::AddReferencedObjects(InThis, Collector);
}

FString UPlanetFaunaComponent::GetGroups() const
{
	static const TCHAR* Doings[] = { TEXT("feed"), TEXT("rest"), TEXT("travel"), TEXT("watch"), TEXT("flee"), TEXT("stalk"), TEXT("chase") };
	FString Out;
	for (const FGroup& G : Groups)
	{
		if (G.Herd == INDEX_NONE) continue;
		const FPlanetHerds::FHerd& H = Herds->Get(G.Herd);
		Out += FString::Printf(TEXT("%s:%d:%s:%.0f;"), GetSpecies(G.Species).Name, H.Are.Num(), Doings[int32(H.Mind.Doing)], FVector::Dist(G.Home * LastRefresh.Size(), LastRefresh) / 100.0);
	}
	return Out;
}

void UPlanetFaunaComponent::Bid(const FString& Name, int32 Doing, float Seconds)
{
	for (const FGroup& G : Groups)
	{
		if (G.Herd == INDEX_NONE || !FString(GetSpecies(G.Species).Name).Contains(Name)) continue;
		PlanetHerd::FMind& Mind = Herds->Get(G.Herd).Mind;
		Mind.OldGoal = Mind.Goal;
		Mind.OldAway = Mind.Away;
		PlanetHerd::Change(Mind, PlanetHerd::EDoing(FMath::Clamp(Doing, 0, 4)), Mind.Middle - FVector3f(Mind.Extent, 0.f, 0.f), Clock);
		Mind.Until = Clock + Seconds;
		if (Mind.Doing == PlanetHerd::EDoing::Travel) Mind.Goal = Mind.Middle + (Mind.Middle.Size() > 3000.f ? -Mind.Middle.GetSafeNormal() : FVector3f::ForwardVector) * 12000.f;
	}
}

void UPlanetFaunaComponent::Live(const FPlanetShape& Shape, const FVector& LocalView, const FVector& LocalPawn, double Noise, double SunHeight)
{
	using namespace PlanetHerd;
	const double R = Shape.Radius;
	Alarms.RemoveAll([this](const FAlarm& A) { return Clock > A.Until; });
	// A place of the planet as a group sees it: along and across from its home, and up from where it is carried.
	auto Seen = [R](const FGroup& G, const FVector& Place, double Carried)
	{
		const FVector Off = Place.GetSafeNormal() - G.Home;
		return FVector3f(float(FVector::DotProduct(Off, G.Along) * R), float(FVector::DotProduct(Off, G.Across) * R), float(Place.Size() - R - Carried));
	};
	auto Where = [R](const FGroup& G, const FVector3f& At) { return (G.Home + (G.Along * double(At.X) + G.Across * double(At.Y)) / R).GetSafeNormal(); };
	auto Carried = [&](const FGroup& G)
	{
		const FSpecies& S = GetSpecies(G.Species);
		if (HalfHeight(G.Species, 2) <= 0.f) return G.Under;   // those that walk, those that lie on the sand
		double Height = CarryHeight(S, G.Under, G.Water, G.Spread[0]);
		if (S.Medium == EHabitat::Sea && BodyPlanOf(S) == EBodyPlan::Swimmer)
		{
			// The whole school in the water, not cut flat by the surface or by the sand.
			const double Half = HalfHeight(G.Species, Herds->Get(G.Herd).Are.Num());
			Height = G.Water - G.Under > 2.0 * Half + 80.0 ? FMath::Clamp(Height, G.Under + Half + 30.0, G.Water - Half - 50.0) : 0.5 * (G.Under + G.Water);
		}
		return Height;
	};

	struct FNear { const FGroup* Group; FVector Place; bool bHunts; };
	TArray<FNear, TInlineAllocator<64>> Middles;
	for (const FGroup& G : Groups)
	{
		if (G.Herd == INDEX_NONE) continue;
		Middles.Add({ &G, Where(G, Herds->Get(G.Herd).Mind.Middle) * (R + G.Under), ConductOf(G.Species).bHunts });
	}
	for (const FNear& N : Middles)
	{
		const FGroup& G = *N.Group;
		const FSpecies& S = GetSpecies(G.Species);
		FPlanetHerds::FHerd& H = Herds->Get(G.Herd);
		const double Away = FVector::Dist(N.Place, LocalView), Sight = FMath::Clamp(S.SizeCm * 400.0, 3000.0, Range) + H.Mind.Extent;
		// Near ones at every picture, far ones seldom, those too small to be seen from here not at all.
		H.Every = Away > Sight + 6000.0 ? -1.f : Away < 9000.0 + H.Mind.Extent ? 0.f : Away < 20000.0 ? 0.03f : Away < 40000.0 ? 0.06f : 0.12f;
		if (H.Every < 0.f) { H.Last = Clock; continue; }
		const double Up = Carried(G);
		H.bAwake = S.Activity == EActivity::AllDay || (S.Activity == EActivity::Dawn ? FMath::Abs(SunHeight) < 0.4 : IsAwake(S, SunHeight));
		H.Threats.Reset();
		H.Threats.Add({ Seen(G, LocalPawn, Up), float(Noise), 150.f });
		if (FVector::DistSquared(LocalPawn, LocalView) < FMath::Square(5000.0)) H.Threats.Add({ Seen(G, LocalView, Up), 0.05f, 120.f });
		for (const FAlarm& A : Alarms) H.Threats.Add({ Seen(G, A.Place, Up), float(A.Within / (100.0 * ConductOf(G.Species).Flight)), 0.f });
		H.Prey.Reset();
		double Nearest = 40000.0;
		for (const FNear& O : Middles)
		{
			if (O.Group == &G || O.bHunts == N.bHunts || GetSpecies(O.Group->Species).Medium != S.Medium) continue;
			const double D = FVector::Dist(O.Place, N.Place);
			if (N.bHunts)
			{
				// What it can bring down.
				const double Size = GetSpecies(O.Group->Species).SizeCm;
				if (D < Nearest && Size > S.SizeCm * 0.25 && Size < S.SizeCm * 2.3) { Nearest = D; H.Prey = Seen(G, O.Place, Up); }
			}
			else if (D < 30000.0)
			{
				const FPlanetHerds::FHerd& Hunters = Herds->Get(O.Group->Herd);
				const float Loud = Hunters.Mind.Doing == EDoing::Chase ? 1.5f : Hunters.Mind.Doing == EDoing::Stalk ? 0.25f : 0.6f;
				// Mammoths do not run from a fox.
				if (GetSpecies(O.Group->Species).SizeCm > S.SizeCm * 0.45) H.Threats.Add({ Seen(G, O.Place, Up), Loud, 200.f, true });
			}
		}
		const bool bLand = S.Medium == EHabitat::Land;
		const double Deep = LeastDepth(S);
		H.CanGo = [&Shape, &G, Where, bLand, Deep, bAir = S.Medium == EHabitat::Air](const FVector3f& At)
		{
			if (bAir) return true;
			const FVector Dir = Where(G, At);
			const double Ground = Shape.Height(Dir), Water = Shape.WaterLevel(Dir);
			return bLand ? Ground > Water && FVector::DotProduct(Shape.Normal(Dir, 300.0), Dir) > 0.75 : Ground < Water - Deep;
		};
	}
	const double Began = FPlatformTime::Seconds();
	Herds->Step(Clock);
	Cost.X = (FPlatformTime::Seconds() - Began) * 1000.0;

	// The ground is looked at square by square, a few at a time: a herd walks on the squares its first ones have opened.
	int32 Budget = 220;
	for (FGroup& G : Groups)
	{
		if (G.Herd == INDEX_NONE) continue;
		const FPlanetHerds::FHerd& H = Herds->Get(G.Herd);
		if (H.Every < 0.f) continue;
		const FSpecies& S = GetSpecies(G.Species);
		FBody& Body = BodyFor(G.Species);
		const bool bWalks = HalfHeight(G.Species, 2) <= 0.f;
		if (!bWalks || G.Relief.IsEmpty())
		{
			const double Here = Shape.Height(Where(G, H.Mind.Middle));
			G.Under = G.Relief.IsEmpty() && bWalks ? Here : FMath::Lerp(G.Under, Here, 0.05);
		}
		if (G.Relief.Num() > 8000) G.Relief.Reset();
		const double Up = Carried(G);
		const float Age = float(FMath::Clamp(Clock - H.Last, 0.0, 0.2)), Glide = float(FMath::Max(1.0, S.CruiseSpeedCms));
		auto Corner = [&](int32 X, int32 Y, float& Out)
		{
			const FIntPoint C(X, Y);
			if (const float* Known = G.Relief.Find(C)) { Out = *Known; return true; }
			if (Budget <= 0) return false;
			--Budget;
			Out = G.Relief.Add(C, float(Shape.Height(Where(G, FVector3f(X * G.Square, Y * G.Square, 0.f)))));
			return true;
		};
		for (int32 m = 0; m < H.Are.Num(); ++m)
		{
			if (Missing.Num() > 0 && Missing.Contains(FIntVector(G.Species, G.Seed, m))) continue;
			const FAnimal& A = H.Are[m];
			// Between two steps of a far group they go straight on.
			const FVector3f At = A.At + A.Nose * (A.Speed * Age);
			const FVector Dir = Where(G, At);
			double Height;
			float Rise = 0.f;
			if (bWalks)
			{
				const float X = At.X / G.Square, Y = At.Y / G.Square;
				const int32 Xi = FMath::FloorToInt32(X), Yi = FMath::FloorToInt32(Y);
				float H00, H10, H01, H11;
				if (!Corner(Xi, Yi, H00) || !Corner(Xi + 1, Yi, H10) || !Corner(Xi, Yi + 1, H01) || !Corner(Xi + 1, Yi + 1, H11)) continue;   // next picture
				const float U = X - Xi, V = Y - Yi;
				const float Ground = FMath::Lerp(FMath::Lerp(H00, H10, U), FMath::Lerp(H01, H11, U), V);
				const float Gx = FMath::Lerp(H10 - H00, H11 - H01, V) / G.Square, Gy = FMath::Lerp(H01 - H00, H11 - H10, U) / G.Square;
				// Steeper than one in one the body would stand on its tail.
				Rise = FMath::Clamp(Gx * A.Nose.X + Gy * A.Nose.Y, -1.f, 1.f);
				if (S.Medium == EHabitat::Land && Ground < G.Water) continue;   // never in the sea
				Height = Ground + (S.Medium == EHabitat::Land ? 0.0 : S.SizeCm * 0.12);
			}
			else
			{
				Height = Up + At.Z;
				if (S.Medium == EHabitat::Sea) Height = FMath::Clamp(Height, G.Under + 0.3 * S.SizeCm, FMath::Max(G.Under + 0.3 * S.SizeCm, G.Water - FMath::Min(50.0, S.SizeCm)));
				else Height = FMath::Max(Height, FMath::Max(G.Under, G.Water) + 200.0);
				Rise = A.Nose.Z / FMath::Max(0.3f, FVector2f(A.Nose.X, A.Nose.Y).Size());
			}
			const FVector Forward = G.Along * double(A.Nose.X) + G.Across * double(A.Nose.Y);
			Body.Pending.Add(FTransform(FRotationMatrix::MakeFromXZ((Forward - Dir * FVector::DotProduct(Forward, Dir)).GetSafeNormal() + Dir * double(Rise), Dir + (G.Across * double(A.Nose.X) - G.Along * double(A.Nose.Y)) * FMath::Tan(double(A.Bank))).ToQuat(), Dir * (R + Height) - Origin, FVector(S.SizeCm * A.Scale / 100.0)));
			FBody::FPose& Pose = Body.Poses.AddDefaulted_GetRef();
			Pose.Beat = A.Beat;
			Pose.Phase = float(FMath::Frac(double(A.Stride) + double(A.Beat) * Age - Clock * double(A.Beat)));
			Pose.Gait = S.Medium == EHabitat::Land ? FMath::Min(1.f, A.Speed / (0.45f * Glide) + (A.Beat > 0.f && A.Speed < 5.f ? 0.35f : 0.f)) + float(FMath::SmoothStep(1.6 * S.CruiseSpeedCms, FMath::Max(1.7 * S.CruiseSpeedCms, 0.8 * S.FleeSpeedCms), double(A.Speed))) : 1.f;
			Pose.Graze = A.Graze;
			Pose.Lie = A.Lie;
			Body.Who.Emplace(G.Seed, m);
			++AnimalCount;
		}
	}
}

void UPlanetFaunaComponent::Update(const FPlanetShape& Shape, const FVector& LocalView, const FVector& LocalPawn, double TimeSeconds, double SunHeight, double Noise)
{
	const double Began = FPlatformTime::Seconds();
	if (!Herds) Herds = MakeShared<FPlanetHerds>(*this);

	// Who the big ones go round: the player and the camera together. A camera left far away counts alone.
	const double Apart = FVector::Dist(LocalView, LocalPawn);
	const bool bTogether = Apart < 5000.0;
	const FVector Someone = bTogether ? (LocalView + LocalPawn) * 0.5 : LocalView;
	const double Reach = (bTogether ? Apart * 0.5 : 0.0) + 150.0;
	const double Above = LocalView.Size() - Shape.Radius - Shape.Height(LocalView.GetSafeNormal());
	if (Above > 300000.0)
	{
		// Far above the ground nothing would be seen: drop everything.
		for (const FGroup& Gone : Groups) if (Gone.Herd != INDEX_NONE) Herds->Remove(Gone.Herd);
		Groups.Reset();
	}
	else if (FVector::Dist(LocalView, LastRefresh) > CellSize * 0.25 || TimeSeconds - LastRefreshTime > 5.0)
	{
		Refresh(Shape, LocalView);
		LastRefresh = LocalView;
		Origin = LocalView;
		SetRelativeLocation(Origin);
		LastRefreshTime = TimeSeconds;
	}

	for (TPair<int32, FBody>& Pair : Bodies)
	{
		Pair.Value.Pending.Reset();
		Pair.Value.Poses.Reset();
		Pair.Value.Who.Reset();
	}

	// A few ground heights each frame: animals follow the relief without sampling it for all of them at once.
	int32 Budget = 96;
	const double Passed = FMath::Clamp(TimeSeconds - Clock, 0.0, 0.2);
	Clock = TimeSeconds;
	Down.RemoveAll([&](const FDown& D) { return TimeSeconds - D.Since > 240.0; });
	AnimalCount = 0;
	Live(Shape, LocalView, LocalPawn, Noise, SunHeight);
	for (FGroup& G : Groups)
	{
		if (G.Herd != INDEX_NONE) continue;
		const FSpecies& S = GetSpecies(G.Species);
		FBody& Body = BodyFor(G.Species);
		const bool bWalks = S.Medium == EHabitat::Land;
		if (S.Band == EBand::Swarm && S.Medium == EHabitat::Air && !IsAwake(S, SunHeight)) continue;
		const bool bAsOne = TravelsAsOne(S.Band);
		// Frightened, they go the same way much faster, then settle down.
		double Now = TimeSeconds;
		if (FFright* Fright = Frights.Find(G.Seed))
		{
			const double Hurry = FMath::Clamp(S.FleeSpeedCms / FMath::Max(1.0, S.CruiseSpeedCms) - 1.0, 0.0, 12.0);
			Fright->Ahead += Hurry * FMath::SmoothStep(0.0, 3.0, Fright->Until - TimeSeconds) * Passed;
			Now += Fright->Ahead;
		}
		// Too far to be seen: one animal keeps the group's place, the others wait.
		const double Seen = FMath::Clamp(S.SizeCm * 400.0, 3000.0, Range) + GroupReach(S) + 6000.0;
		const int32 Shown = FVector::Dist(G.Home * LocalView.Size(), LocalView) > Seen ? 1 : G.Ground.Num();
		for (int32 m = 0; m < Shown; ++m)
		{
			if (Missing.Num() > 0 && Missing.Contains(FIntVector(G.Species, G.Seed, m))) continue;
			const FVector Off = MemberOffset(S, G.Seed, m, Now), Next = MemberOffset(S, G.Seed, m, Now + 0.2);
			auto Place = [&](const FVector& O) { return (G.Home + (G.Along * O.X + G.Across * O.Y) / Shape.Radius).GetSafeNormal(); };
			FVector Dir = Place(Off);
			FVector Ahead = Place(Next);
			// A school, a flock, a file of geese: carried as one, over the ground under its leader.
			const int32 Lead = bAsOne ? 0 : m;
			if (S.SizeCm >= 80.0)
			{
				const FVector Forward = (Ahead - Dir).GetSafeNormal(FPlanetHydrology::Tiny), Right = FVector::CrossProduct(Dir, Forward);
				// Passing well above or below, there is nobody to go round.
				const double Level = CarryHeight(S, G.Ground[Lead], G.Water, G.Spread[Lead]) + Shape.Radius;
				const double Room = (Reach + S.SizeCm * 0.6) * (1.0 - FMath::SmoothStep(500.0 + S.SizeCm, 1500.0 + S.SizeCm, FMath::Abs(Someone.Size() - Level)));
				auto Round = [&](const FVector& At, int8& Side)
				{
					const FVector From = At * Level - Someone;
					const double Y = FVector::DotProduct(From, Right);
					return (At + Right * ((Aside(FVector::DotProduct(From, Forward), Y, Room, Side) - Y) / Shape.Radius)).GetSafeNormal();
				};
				Dir = Round(Dir, G.Side[m]);
				int8 Later = G.Side[m];
				Ahead = Round(Ahead, Later);
			}
			if (Budget > 0 && m == Lead && (m + GroundCursor) % 7 == 0)
			{
				--Budget;
				// What flies or swims takes the relief in its stride.
				if (!bWalks) G.Ground[m] = FMath::Lerp(G.Ground[m], Shape.Height(Dir), 0.2);
				else
				{
					// From the front feet to the hind ones. Steeper than one in one the body would stand on its tail.
					const FVector Nose = FacingAlong(Dir, Ahead, G.Along).GetForwardVector() * (S.SizeCm * 0.3 / Shape.Radius);
					const double Front = Shape.Height((Dir + Nose).GetSafeNormal()), Hind = Shape.Height((Dir - Nose).GetSafeNormal());
					G.Ground[m] = (Front + Hind) * 0.5;
					G.Rise[m] = FMath::Lerp(G.Rise[m], float(FMath::Clamp((Front - Hind) / (S.SizeCm * 0.6), -1.0, 1.0)), 0.35f);
					--Budget;
				}
			}
			const double Ground = G.Ground[Lead];
			double Height = CarryHeight(S, Ground, G.Water, G.Spread[Lead]);
			// The whole school in the water, not cut flat by the surface or by the sand.
			const double Half = GroupHalfHeight(S);
			if (Half > 0.0) Height = G.Water - Ground > 2.0 * Half + 80.0 ? FMath::Clamp(Height, Ground + Half + 30.0, G.Water - Half - 50.0) : 0.5 * (Ground + G.Water);
			if (!bWalks) Height += Off.Z;
			if (S.Medium == EHabitat::Sea) Height = FMath::Clamp(Height, Ground, FMath::Max(Ground, G.Water - FMath::Min(50.0, S.SizeCm)));
			if (S.Medium == EHabitat::Air) Height = FMath::Max(Height, Ground + 40.0);
			// Land animals never stand in the sea, sea animals never leave it.
			if (bWalks && G.Ground[m] < G.Water) continue;
			if (S.Medium == EHabitat::Sea && Ground > G.Water - LeastDepth(S)) continue;
			const FVector Position = Dir * (Shape.Radius + Height) - Origin;
			// Wings and fins point where they climb; insects hover level.
			const double Climb = bWalks ? G.Rise[m] : S.Band == EBand::Swarm ? 0.0
				: FMath::Clamp((Next.Z - Off.Z) / FMath::Max(1.0, FVector::Dist2D(Next, Off)), -0.6, 0.6);
			const FQuat Facing = FacingAlong(Dir, Ahead, G.Along, Climb);
			Body.Pending.Add(FTransform(Facing, Position, FVector(S.SizeCm / 100.0)));
			Body.Poses.Add({ G.Spread[m], float(BeatRate(S)) * (0.9f + 0.2f * G.Spread[m]) });
			Body.Who.Emplace(G.Seed, m);
			++AnimalCount;
		}
	}
	GroundCursor = (GroundCursor + 1) % 7;
	for (const FDown& D : Down)
	{
		// Onto its side; what flew or leapt falls to the ground first.
		const double T = TimeSeconds - D.Since, High = D.Place.Size();
		const double Height = FMath::Max(D.Ground, High - 490.0 * T * T);
		const FQuat Lying = D.Facing * FQuat(FVector::ForwardVector, FMath::SmoothStep(0.0, 0.55, T) * UE_DOUBLE_HALF_PI * 0.94);
		FBody& Body = BodyFor(D.Species);
		const double Size = GetSpecies(D.Species).SizeCm;
		Body.Pending.Add(FTransform(Lying, D.Place.GetSafeNormal() * (Height + Size * 0.09 * FMath::Min(1.0, T / 0.55)) - Origin, FVector(Size / 100.0)));
		Body.Poses.Add({ 0.f, 0.f, 0.f });   // still
		Body.Who.Emplace(0, INDEX_NONE);
	}

	for (TPair<int32, FBody>& Pair : Bodies)
	{
		FBody& Body = Pair.Value;
		UInstancedStaticMeshComponent* C = Body.Skin;
		if (!C) continue;
		const FSpecies& S = GetSpecies(Pair.Key);
		// The instance count only grows, by blocks: the spare ones shrink to nothing. Clearing and adding
		// instances every few frames upset the renderer (instance data read while written, 2026-12-19).
		TArray<FTransform>& Want = Body.Pending;
		const FTransform Spare(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
		const int32 Used = Want.Num(), Have = C->GetInstanceCount();
		if (Used > Have)
		{
			TArray<FTransform> More;
			More.Init(Spare, Align(Used, 32) - Have);
			C->AddInstances(More, false, false);
			Body.Told.Init(FBody::FPose(), C->GetInstanceCount());
		}
		// Limbs move in the material: it needs each animal's place in the cycle, its pace, how much it glides, and whether the weather reaches it.
		const float Glide = float(GlideShare(S));
		for (int32 i = 0; i < Used; ++i)
		{
			const FBody::FPose& Want1 = Body.Poses[i];
			FBody::FPose& Sent = Body.Told[i];
			// The card goes on by itself with the pace it was told: told again only when that no longer holds.
			const float Slip = FMath::Abs(FMath::Frac(Want1.Phase - Sent.Phase + float(FMath::Frac(TimeSeconds * double(Want1.Beat - Sent.Beat))) + 0.5f) - 0.5f);
			if (Sent.Beat >= 0.f && Slip < 0.02f && FMath::Abs(Want1.Gait - Sent.Gait) < 0.03f && FMath::Abs(Want1.Graze - Sent.Graze) < 0.02f && FMath::Abs(Want1.Lie - Sent.Lie) < 0.02f) continue;
			Sent = Want1;
			const float Data[7] = { Want1.Phase, Want1.Beat, Glide, S.Medium == EHabitat::Sea ? 0.f : 1.f, Want1.Gait, Want1.Graze, Want1.Lie };
			C->SetCustomData(i, MakeArrayView(Data), false);
		}
		Want.Reserve(C->GetInstanceCount());
		while (Want.Num() < C->GetInstanceCount()) Want.Add(Spare);
		// Never mark the render state dirty here: it rebuilt every species each frame, up to 11 ms in the savanna (T274).
		if (Want.Num() > 0 && (Used > 0 || Body.LastUsed > 0)) C->BatchUpdateInstancesTransforms(0, Want, false, false, true);
		Body.LastUsed = Used;
	}
	Cost.Y = (FPlatformTime::Seconds() - Began) * 1000.0;
}
