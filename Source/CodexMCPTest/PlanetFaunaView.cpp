#include "PlanetFaunaView.h"
#include "PlanetFauna.h"
#include "PlanetShape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace PlanetFauna;

namespace
{
	enum class EShape : uint8 { Cube, Sphere, Cylinder };

	/** One part of a body: a basic shape, its place and size in the animal's frame, in body lengths. */
	struct FPartSpec
	{
		EShape Shape;
		FVector Offset;
		FVector Size;
	};

	// Parts by body plan. Quadruped: body, head, four legs. Flier: body, left wing, right wing.
	// Swimmer: body, tail. Crawler: body.
	const FPartSpec QuadrupedParts[] = {
		{ EShape::Cube,     FVector(0.0, 0.0, 0.62),    FVector(0.60, 0.22, 0.25) },
		{ EShape::Sphere,   FVector(0.38, 0.0, 0.82),   FVector(0.25, 0.12, 0.14) },
		{ EShape::Cylinder, FVector(0.22, 0.08, 0.25),  FVector(0.06, 0.06, 0.45) },
		{ EShape::Cylinder, FVector(0.22, -0.08, 0.25), FVector(0.06, 0.06, 0.45) },
		{ EShape::Cylinder, FVector(-0.22, 0.08, 0.25), FVector(0.06, 0.06, 0.45) },
		{ EShape::Cylinder, FVector(-0.22, -0.08, 0.25),FVector(0.06, 0.06, 0.45) },
	};
	const FPartSpec FlierParts[] = {
		{ EShape::Sphere, FVector(0.0, 0.0, 0.0),   FVector(0.35, 0.12, 0.12) },
		{ EShape::Cube,   FVector(0.0, 0.24, 0.0),  FVector(0.22, 0.45, 0.02) },
		{ EShape::Cube,   FVector(0.0, -0.24, 0.0), FVector(0.22, 0.45, 0.02) },
	};
	const FPartSpec SwimmerParts[] = {
		{ EShape::Sphere, FVector(0.0, 0.0, 0.0),   FVector(0.80, 0.22, 0.30) },
		{ EShape::Cube,   FVector(-0.45, 0.0, 0.0), FVector(0.15, 0.02, 0.25) },
	};
	const FPartSpec CrawlerParts[] = {
		{ EShape::Sphere, FVector(0.0, 0.0, 0.15), FVector(1.0, 0.7, 0.3) },
	};

	TArrayView<const FPartSpec> PartsOf(EBodyPlan Plan)
	{
		switch (Plan)
		{
		case EBodyPlan::Quadruped: return QuadrupedParts;
		case EBodyPlan::Flier: return FlierParts;
		case EBodyPlan::Swimmer: return SwimmerParts;
		default: return CrawlerParts;
		}
	}

	UStaticMesh* MeshOf(EShape Shape)
	{
		switch (Shape)
		{
		case EShape::Cube: return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		case EShape::Sphere: return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		default: return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		}
	}

	/** A plausible coat, plumage or scale colour, the same for a species everywhere. */
	FLinearColor ColorOf(const FSpecies& S)
	{
		const FString Name(S.Name);
		if (Name.Contains(TEXT("Crab")) || Name.Contains(TEXT("Fire"))) return FLinearColor(0.45f, 0.08f, 0.03f);
		if (Name.Contains(TEXT("Snow")) || Name.Contains(TEXT("Gull")) || Name.Contains(TEXT("Petrel"))) return FLinearColor(0.8f, 0.8f, 0.78f);
		if (Name.Contains(TEXT("Macaw"))) return FLinearColor(0.6f, 0.05f, 0.03f);
		if (Name.Contains(TEXT("Butterfly"))) return FLinearColor(0.75f, 0.45f, 0.05f);
		if (Name.Contains(TEXT("Mammoth")) || Name.Contains(TEXT("Yak"))) return FLinearColor(0.18f, 0.1f, 0.05f);
		if (Name.Contains(TEXT("Elephant")) || Name.Contains(TEXT("Whale")) || Name.Contains(TEXT("Shark")) || Name.Contains(TEXT("Dolphin")))
			return FLinearColor(0.2f, 0.21f, 0.23f);
		if (S.Medium == EHabitat::Sea) return FLinearColor(0.35f, 0.4f, 0.45f);
		if (S.Medium == EHabitat::Air) return FLinearColor(0.25f, 0.2f, 0.15f);
		const float Tint = float(GetTypeHash(Name) % 100) / 100.f;
		return FMath::Lerp(FLinearColor(0.25f, 0.15f, 0.07f), FLinearColor(0.45f, 0.33f, 0.2f), Tint);
	}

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
		const UInstancedStaticMeshComponent* Trunk = Pair.Value.Parts.Num() > 0 ? Pair.Value.Parts[0].Get() : nullptr;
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

UPlanetFaunaComponent::FBody& UPlanetFaunaComponent::BodyFor(int32 Species)
{
	if (FBody* Found = Bodies.Find(Species)) return *Found;
	FBody& Body = Bodies.Add(Species);
	const FSpecies& S = GetSpecies(Species);
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* Coat = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
	if (Coat) Coat->SetVectorParameterValue(TEXT("Color"), ColorOf(S));
	for (const FPartSpec& Part : PartsOf(BodyPlanOf(S)))
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(MeshOf(Part.Shape));
		if (Coat) C->SetMaterial(0, Coat);
		C->SetupAttachment(this);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(S.SizeCm >= 100.0);
		C->SetCullDistances(0, int32(FMath::Clamp(S.SizeCm * 400.0, 3000.0, Range)));
		C->RegisterComponent();
		Body.Parts.Add(C);
	}
	Body.Pending.SetNum(Body.Parts.Num());
	Body.LastUsed.Init(0, Body.Parts.Num());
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
	for (const FFound& F : Found)
	{
		if (Next.Num() >= MaxGroups) break;
		const double H = Shape.Height(F.Dir);
		const double Water = Shape.WaterLevel(F.Dir);
		const double Slope = FVector::DotProduct(Shape.Normal(F.Dir, 150.0), F.Dir);
		const EPlanetBiome Biome = Shape.Biome(F.Dir, H, Shape.Weights(F.Dir, H, Slope), Slope);
		const double Temperature = Shape.Climate(F.Dir, FMath::Max(H, Water)).TemperatureC;
		SpeciesInCell(Shape.Seed, F.Id, Biome, Temperature, DepthAt(Biome, H, Shape.OceanDepth), Here);
		for (int32 Species : Here)
		{
			if (Next.Num() >= MaxGroups) break;
			// Sea animals keep to the sea: a river or a lake bed also reads as under water.
			if (GetSpecies(Species).Medium == EHabitat::Sea && Water > 50.0) continue;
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
			const int32 Count = ShownCount(GetSpecies(Species), MaxPerGroup);
			G.Ground.Init(Shape.Height(G.Home), Count);
			G.Spread.SetNum(Count);
			for (float& U : G.Spread) U = Rng.FRand();
		}
	}
	Groups = MoveTemp(Next);
}

void UPlanetFaunaComponent::AddAnimal(FBody& Body, int32 Species, const FTransform& Animal, double TimeSeconds, double Phase)
{
	const FSpecies& S = GetSpecies(Species);
	const EBodyPlan Plan = BodyPlanOf(S);
	const TArrayView<const FPartSpec> Parts = PartsOf(Plan);
	const double L = S.SizeCm;
	for (int32 p = 0; p < Parts.Num() && p < Body.Pending.Num(); ++p)
	{
		const FPartSpec& Part = Parts[p];
		FQuat Turn = FQuat::Identity;
		FVector Offset = Part.Offset * L;
		if (Plan == EBodyPlan::Flier && p > 0)
		{
			// Wings hinge at the body's side.
			const double Side = p == 1 ? 1.0 : -1.0;
			Turn = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(WingAngle(S, TimeSeconds, Phase)) * -Side);
			Offset = Turn.RotateVector(Offset);
		}
		else if (Plan == EBodyPlan::Quadruped && p >= 2)
		{
			// Legs swing from the hip, diagonal pairs together.
			const double Stride = 2.0 * PI * (S.CruiseSpeedCms / FMath::Max(30.0, L) * TimeSeconds + Phase);
			const double Pair = (p == 2 || p == 5) ? 0.0 : PI;
			Turn = FQuat(FVector::RightVector, FMath::DegreesToRadians(22.0 * FMath::Sin(Stride + Pair)));
			const FVector Hip = Offset + FVector(0.0, 0.0, Part.Size.Z * L * 0.5);
			Offset = Hip + Turn.RotateVector(FVector(0.0, 0.0, -Part.Size.Z * L * 0.5));
		}
		else if (Plan == EBodyPlan::Swimmer && p == 1)
		{
			const double Beat = 25.0 * FMath::Sin(2.0 * PI * (WingRate(S) * 0.5 * TimeSeconds + Phase));
			Turn = FQuat(FVector::UpVector, FMath::DegreesToRadians(Beat));
			Offset = Turn.RotateVector(Offset);
		}
		const FTransform Local(Turn, Offset, Part.Size * L / 100.0);
		Body.Pending[p].Add(Local * Animal);
	}
}

void UPlanetFaunaComponent::Update(const FPlanetShape& Shape, const FVector& LocalView, double TimeSeconds)
{
	const double Above = LocalView.Size() - Shape.Radius - Shape.Height(LocalView.GetSafeNormal());
	if (Above > 300000.0)
	{
		// Far above the ground nothing would be seen: drop everything.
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
		for (TArray<FTransform>& P : Pair.Value.Pending) P.Reset();
	}

	// A few ground heights each frame: animals follow the relief without sampling it for all of them at once.
	int32 Budget = 96;
	AnimalCount = 0;
	for (FGroup& G : Groups)
	{
		const FSpecies& S = GetSpecies(G.Species);
		FBody& Body = BodyFor(G.Species);
		const bool bWalks = S.Medium == EHabitat::Land;
		// The group drifts slowly around its home.
		const double Drift = 4000.0;
		const double DriftAngle = TimeSeconds * S.CruiseSpeedCms * 0.3 / Drift + (G.Seed & 1023) * 0.006;
		const FVector Centre = FVector(FMath::Cos(DriftAngle), FMath::Sin(DriftAngle), 0.0) * Drift;
		for (int32 m = 0; m < G.Ground.Num(); ++m)
		{
			auto Place = [&](double T)
			{
				const FVector Off = Centre + MemberOffset(S, G.Seed, m, T);
				return (G.Home + (G.Along * Off.X + G.Across * Off.Y) / Shape.Radius).GetSafeNormal();
			};
			const FVector Dir = Place(TimeSeconds);
			const FVector Ahead = Place(TimeSeconds + 0.2);
			if (Budget > 0 && (m + GroundCursor) % 7 == 0)
			{
				G.Ground[m] = Shape.Height(Dir);
				--Budget;
			}
			const double Bob = bWalks ? 0.0 : MemberOffset(S, G.Seed, m, TimeSeconds).Z;
			double Height = CarryHeight(S, G.Ground[m], G.Water, G.Spread[m]) + Bob;
			if (S.Medium == EHabitat::Sea) Height = FMath::Clamp(Height, G.Ground[m], G.Water - FMath::Min(50.0, S.SizeCm));
			if (S.Medium == EHabitat::Air) Height = FMath::Max(Height, G.Ground[m] + 40.0);
			// Land animals never stand in the sea, sea animals never leave it.
			if (bWalks && G.Ground[m] < G.Water) continue;
			if (S.Medium == EHabitat::Sea && G.Ground[m] > G.Water - FMath::Min(100.0, S.SizeCm * 0.3)) continue;
			const FVector Position = Dir * (Shape.Radius + Height) - Origin;
			FVector Forward = (Ahead - Dir) - Dir * FVector::DotProduct(Ahead - Dir, Dir);
			if (!Forward.Normalize()) Forward = G.Along;
			const FQuat Facing = FRotationMatrix::MakeFromXZ(Forward, Dir).ToQuat();
			AddAnimal(Body, G.Species, FTransform(Facing, Position), TimeSeconds, double(G.Spread[m]));
			++AnimalCount;
		}
	}
	GroundCursor = (GroundCursor + 1) % 7;

	for (TPair<int32, FBody>& Pair : Bodies)
	{
		FBody& Body = Pair.Value;
		for (int32 p = 0; p < Body.Parts.Num(); ++p)
		{
			UInstancedStaticMeshComponent* C = Body.Parts[p];
			if (!C) continue;
			// The instance count only grows, by blocks: the spare ones shrink to nothing. Clearing and adding
			// instances every few frames upset the renderer (instance data read while written, 2026-12-19).
			TArray<FTransform>& Want = Body.Pending[p];
			const int32 Have = C->GetInstanceCount();
			if (Want.Num() > Have)
			{
				const int32 Grow = Align(Want.Num(), 32) - Have;
				TArray<FTransform> Spare;
				Spare.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Grow);
				C->AddInstances(Spare, false, false);
			}
			const int32 Used = Want.Num();
			Want.SetNum(C->GetInstanceCount());
			for (int32 i = Used; i < Want.Num(); ++i) Want[i] = FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
			if (Want.Num() > 0 && (Used > 0 || Body.LastUsed[p] > 0)) C->BatchUpdateInstancesTransforms(0, Want, false, false, true);
			Body.LastUsed[p] = Used;
		}
	}
}
