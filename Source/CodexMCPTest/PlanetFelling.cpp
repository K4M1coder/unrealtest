// Vehicles against trees (docs/specs/contact-vegetation.md): the part of AProceduralPlanet that applies PlanetWood to the world.
#include "ProceduralPlanet.h"
#include "PlanetCharacterComponent.h"
#include "PlanetCraft.h"
#include "PlanetDetail.h"
#include "PlanetGear.h"
#include "PlanetHydrology.h"
#include "PlanetRandom.h"
#include "PlanetVehicleFx.h"

#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

namespace
{
	/** The tallest tree of the planet, cm. */
	constexpr double Tallest = 4500.0;
	/** How far lying trunks are shown, cm. */
	constexpr double ShownWithin = 60000.0;
	/** Two trees never stand this close, cm. */
	constexpr double SameTree = 20.0;

	/** Shrunk to nothing under its own place: the indices of the others stay put, its body goes with it. */
	FTransform Buried(FTransform T, const FVector& Up)
	{
		T.SetScale3D(FVector(0.001));
		T.AddToTranslation(-Up * 500.0);
		return T;
	}

	UStaticMesh* StumpOf(const FString& Tree)
	{
		const bool bConifer = Tree.Contains(TEXT("Pine")) || Tree.Contains(TEXT("Spruce"));
		return LoadObject<UStaticMesh>(nullptr, bConifer ? TEXT("/Game/NordicForest/Meshes/SM_Stump_A.SM_Stump_A") : TEXT("/Game/MWBroadleafForest/Meshes/Debris/SM_BF_DebrisStump_A.SM_BF_DebrisStump_A"));
	}
}

float AProceduralPlanet::GetStrain(const APawn* Vehicle) const
{
	const FContact* Contact = Contacts.Find(TWeakObjectPtr<APawn>(const_cast<APawn*>(Vehicle)));
	const APlanetCraft* Craft = Cast<APlanetCraft>(Vehicle);
	return Contact ? float(Contact->Strain.Taken / PlanetWood::Hull(Craft ? Craft->Kind : EPlanetCraftKind::Car).Hold) : 0.f;
}

void AProceduralPlanet::HideFelled(const FVector& Centre, TArray<FTransform>& Instances) const
{
	for (const FFelled& F : Felled)
	{
		if (F.World != WorldNumber) continue;
		const FVector Foot = F.Stood.GetLocation() - Centre;
		for (FTransform& T : Instances)
		{
			if (FVector::DistSquared(T.GetLocation(), Foot) < SameTree * SameTree) T = Buried(T, F.Stood.GetLocation().GetSafeNormal());
		}
	}
	for (const TPair<int32, FVector>& Gone : Burst)
	{
		if (Gone.Key != WorldNumber) continue;
		for (FTransform& T : Instances)
		{
			if (FVector::DistSquared(T.GetLocation(), Gone.Value - Centre) < SameTree * SameTree) T = Buried(T, Gone.Value.GetSafeNormal());
		}
	}
}

double AProceduralPlanet::SpentOn(const FVector& Foot) const
{
	const FWound* Known = Wounds.FindByPredicate([&](const FWound& W) { return W.World == WorldNumber && FVector::DistSquared(W.Foot, Foot) < SameTree * SameTree; });
	return Known ? Known->Spent : 0.0;
}

void AProceduralPlanet::Hurt(const FVector& Foot, double Energy)
{
	if (Energy <= 0.0) return;
	FWound* Known = Wounds.FindByPredicate([&](const FWound& W) { return W.World == WorldNumber && FVector::DistSquared(W.Foot, Foot) < SameTree * SameTree; });
	if (!Known)
	{
		constexpr int32 Most = 256;   // the oldest heal
		if (Wounds.Num() >= Most) Wounds.RemoveAt(0);
		Known = &Wounds.AddDefaulted_GetRef();
		Known->World = WorldNumber;
		Known->Foot = Foot;
	}
	Known->Spent += Energy;
}

double AProceduralPlanet::TouchDeadWood(APawn& Vehicle, const FVector& Lowest, const FVector& Heading, double Speed, double Look)
{
	using namespace PlanetWood;
	const APlanetCraft* Craft = Cast<APlanetCraft>(&Vehicle);
	const FHull& Shell = Hull(Craft ? Craft->Kind : EPlanetCraftKind::Car);
	const FVector World = Vehicle.GetActorLocation(), Local = GetActorTransform().InverseTransformPositionNoScale(World), Up = UpAt(World);
	const FVector Right = FVector::CrossProduct(Up, Heading);
	double Left = Speed;
	for (const TPair<FPlanetKey, FCell>& Pair : Cells)
	{
		const FCell& Cell = Pair.Value;
		if (!Cell.bBuilt || Cell.bFar || FVector::Dist(Cell.Center, Local) > Shape.Radius * UE_DOUBLE_HALF_PI / double(1 << Pair.Key.Level) + 3000.0) continue;
		for (int32 i = 0; i < Cell.Components.Num() && i < Cell.Kinds.Num(); ++i)
		{
			UHierarchicalInstancedStaticMeshComponent* C = Cell.Components[i].Get();
			if (!C || Cell.Kinds[i] != 2 || !C->GetStaticMesh() || !IsDeadWood(C->GetStaticMesh()->GetName())) continue;
			const FBox Box = C->GetStaticMesh()->GetBoundingBox();
			for (int32 Index = 0; Index < C->PerInstanceSMData.Num(); ++Index)
			{
				FTransform T;
				C->GetInstanceTransform(Index, T, true);
				const double Scale = T.GetScale3D().Z;
				if (Scale < 0.01 || FVector::DistSquared(T.GetLocation(), World) > FMath::Square(Box.GetSize().Size() * Scale + (Shell.Front + Look) * 100.0)) continue;
				// The part of it nearest to the nose: a trunk lies metres away from its pivot.
				const FVector Near = T.TransformPosition(Box.GetClosestPointTo(T.InverseTransformPosition(World + Heading * (Shell.Front * 100.0))));
				const double Side = FVector::DotProduct(Near - World, Right) / 100.0, Along = FVector::DotProduct(Near - World, Heading) / 100.0;
				if (FMath::Abs(Side) > Shell.Half + 0.1 || Along < -0.3 || Along > Shell.Front + Look) continue;
				if (FVector::DotProduct(T.GetLocation() - Lowest, Up) + Box.GetSize().Z * Scale < 0.0) continue;   // flown over
				const FVector Foot = GetActorTransform().InverseTransformPositionNoScale(T.GetLocation());
				const double Thickness = DeadThickness(Box.GetSize() * Scale / 100.0);
				const FStrike Blow = StrikeDead(Shell, Thickness, Left, SpentOn(Foot));
				if (!Blow.bBreaks)
				{
					Hurt(Foot, Wound(Shell, Left));
					return 0.0;
				}
				Left = Blow.Speed;
				BurstWood(*C, Index, T, Thickness, Vehicle.GetVelocity());
			}
		}
	}
	return Left;
}

void AProceduralPlanet::BurstWood(UHierarchicalInstancedStaticMeshComponent& C, int32 Index, const FTransform& World, double Thickness, const FVector& Velocity)
{
	const FVector Place = GetActorTransform().InverseTransformPositionNoScale(World.GetLocation()), Up = UpAt(World.GetLocation());
	const FBox Box = C.GetStaticMesh()->GetBoundingBox();
	C.UpdateInstanceTransform(Index, Buried(World, Up), true, true, true);
	Burst.Emplace(WorldNumber, Place);
	++BrokenCount;
	LastBreak = Place;

	// Lengths of trunk laid along what was there.
	const FVector Size = Box.GetSize() * World.GetScale3D();
	const int32 Axis = Size.X >= Size.Y && Size.X >= Size.Z ? 0 : Size.Y >= Size.Z ? 1 : 2;
	FVector Way = FVector::ZeroVector;
	Way[Axis] = 1.0;
	ScatterWood(World.TransformPosition(Box.GetCenter()), World.GetRotation().RotateVector(Way), Size[Axis], Thickness * 100.0, Velocity, PlanetRandom::Numbered(Index, int32(Size[Axis])));
}

void AProceduralPlanet::ScatterWood(const FVector& Middle, const FVector& Way, double Length, double Wide, const FVector& Velocity, int32 Number)
{
	UStaticMesh* Piece = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/MWBroadleafForest/Meshes/Debris/SM_BF_DebrisTrunk_A.SM_BF_DebrisTrunk_A"));
	if (!Piece) return;
	const FVector Up = UpAt(Middle), Cut = Piece->GetBoundingBox().GetSize();
	const int32 Grain = Cut.X >= Cut.Y && Cut.X >= Cut.Z ? 0 : Cut.Y >= Cut.Z ? 1 : 2;
	FVector Fibre = FVector::ZeroVector;
	Fibre[Grain] = 1.0;
	const int32 Count = FMath::Clamp(FMath::RoundToInt32(Length / 130.0), 2, 6);
	const double Long = FMath::Clamp(Length / Count * 0.85, 40.0, 180.0);
	FVector PieceScale(Wide / FMath::Max(1.0, FMath::Min3(Cut.X, Cut.Y, Cut.Z)));
	PieceScale[Grain] = Long / FMath::Max(1.0, Cut[Grain]);
	FRandomStream Rng(Number);
	for (int32 k = 0; k < Count; ++k)
	{
		AActor* Shard = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
		if (!Shard) continue;
		UCapsuleComponent* Body = NewObject<UCapsuleComponent>(Shard, TEXT("Body"));
		Shard->SetRootComponent(Body);
		Body->SetCapsuleSize(float(Wide * 0.45), float(FMath::Max(Long * 0.5, Wide * 0.45)));
		Body->SetCollisionProfileName(TEXT("PhysicsActor"));
		Body->RegisterComponent();
		UStaticMeshComponent* Look = NewObject<UStaticMeshComponent>(Shard, TEXT("Look"));
		Look->SetStaticMesh(Piece);
		Look->SetupAttachment(Body);
		const FQuat Upright = FQuat::FindBetweenNormals(Fibre, FVector::UpVector);
		Look->SetRelativeRotation(Upright);
		Look->SetRelativeScale3D(PieceScale);
		Look->SetRelativeLocation(-Upright.RotateVector(Piece->GetBoundingBox().GetCenter() * PieceScale));
		Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Look->RegisterComponent();
		FVector At = Middle + Way * ((k + 0.5) / Count - 0.5) * Length;
		// Clear of the ground: a body born under it falls for ever.
		At += Up * FMath::Max(0.0, GroundAt(At) + Wide * 0.6 - AltitudeAt(At));
		const FVector Out = Rng.GetUnitVector();
		Body->SetWorldLocationAndRotation(At, FQuat(Out, Rng.FRandRange(-0.3f, 0.3f)) * FQuat::FindBetweenNormals(FVector::UpVector, Way), false, nullptr, ETeleportType::TeleportPhysics);
		Body->SetLinearDamping(0.6f);
		Body->SetAngularDamping(2.0f);
		Body->SetSimulatePhysics(true);
		Body->SetPhysicsLinearVelocity(Velocity * 0.35 + Up * 180.0 + Out * 120.0);
		Body->SetPhysicsAngularVelocityInRadians(Out * 3.0);
		Shard->SetLifeSpan(40.f);
		AddRider(Shard);
	}
}

void AProceduralPlanet::ShowFelled(FFelled& Tree, bool bShow)
{
	if (bShow == Tree.Lying.IsValid()) return;
	if (!bShow)
	{
		if (Tree.Lying.IsValid()) Tree.Lying->DestroyComponent();
		if (Tree.Stump.IsValid()) Tree.Stump->DestroyComponent();
		return;
	}
	UStaticMesh* Mesh = Tree.Mesh.Get();
	if (!Mesh) return;
	auto Add = [this](UStaticMesh* What)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(What);
		C->SetupAttachment(GetRootComponent());
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	UStaticMeshComponent* Lying = Add(Mesh);
	if (Tree.Material.IsValid()) Lying->SetMaterial(0, Tree.Material.Get());
	Lying->SetRelativeTransform(Tree.Stood);
	Lying->SetVisibility(!Tree.bCut);
	Lying->RegisterComponent();
	Tree.Lying = Lying;
	if (UStaticMesh* Cut = StumpOf(Mesh->GetName()))
	{
		// As wide as the trunk was, its roots a little more.
		const FBoxSphereBounds Bounds = Cut->GetBounds();
		const double Wide = Tree.Height / 50.0 * 100.0 * 1.8;
		const double Scale = Wide / FMath::Max(1.0, 2.0 * FMath::Min(Bounds.BoxExtent.X, Bounds.BoxExtent.Y));
		UStaticMeshComponent* Stump = Add(Cut);
		FTransform Place = Tree.Stood;
		Place.SetScale3D(FVector(Scale));
		Stump->SetRelativeTransform(Place);
		Stump->RegisterComponent();
		Tree.Stump = Stump;
	}
}

void AProceduralPlanet::Fell(UHierarchicalInstancedStaticMeshComponent& C, int32 Index, const FTransform& Local, double Height, const FVector& Velocity, APawn& Pusher, double At, double Front)
{
	FFelled& Tree = Felled.AddDefaulted_GetRef();
	Tree.World = WorldNumber;
	Tree.Mesh = C.GetStaticMesh();
	Tree.Material = C.OverrideMaterials.Num() ? C.OverrideMaterials[0] : nullptr;
	Tree.Stood = Local;
	Tree.Stood.AddToTranslation(C.GetRelativeLocation());
	Tree.Height = Height;
	Tree.Pusher = &Pusher;
	Tree.At = At;
	Tree.Front = Front;
	Tree.Blow = Velocity.Size() / 100.0;
	const FVector Foot = Tree.Stood.GetLocation(), Up = Foot.GetSafeNormal();
	FVector Way = FVector::VectorPlaneProject(GetActorTransform().InverseTransformVectorNoScale(Velocity), Up).GetSafeNormal();
	if (Way.IsNearlyZero()) Way = FVector::VectorPlaneProject(FVector::ForwardVector, Up).GetSafeNormal();
	Tree.Axis = FVector::CrossProduct(Up, Way);
	// It comes to rest on the ground under its crown, held off it by the branches.
	const double Tip = Height * 100.0 * 0.8;
	const FTransform World = GetActorTransform();
	const double Rise = GroundAt(World.TransformPositionNoScale(Foot + Way * Tip)) - GroundAt(World.TransformPositionNoScale(Foot));
	Tree.End = FMath::Clamp(UE_DOUBLE_HALF_PI - 0.06 - FMath::Atan(Rise / Tip), 0.3, 2.4);
	Tree.Fall.Rate = FMath::Clamp(Velocity.Size() / 100.0 / FMath::Max(Height, 1.0) * 0.3, 0.2, 1.5);
	C.UpdateInstanceTransform(Index, Buried(Local, Up), false, true, true);
	ShowFelled(Tree, true);
	++FelledCount;
}

double AProceduralPlanet::WarmthAt(const FVector& World) const
{
	double Out = 0.0;
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(World);
	for (const FVector4& Fire : Hearths) Out = FMath::Max(Out, Fire.W * (1.0 - FMath::SmoothStep(150.0, 400.0, FVector::Dist(FVector(Fire), Local))));
	return Out;
}

AProceduralPlanet::FChop AProceduralPlanet::ChopAt(APawn& Who, const FVector& Ahead, bool bLookOnly)
{
	using namespace PlanetWood;
	constexpr double Reach = 135.0;   // from the middle of the body to the bark
	const FVector World = Who.GetActorLocation(), Up = UpAt(World), Way = FVector::VectorPlaneProject(Ahead, Up).GetSafeNormal();
	const FTransform Home = GetActorTransform();
	FChop Out;
	double Best = Reach;
	// How far the surface of a thing is, or nothing when it is not in front.
	auto Counts = [&](const FVector& Near, double Half)
	{
		const FVector Flat = FVector::VectorPlaneProject(Near - World, Up);
		const double Away = Flat.Size() - Half;
		if (Away >= Best || (Flat.Size() > 40.0 && FVector::DotProduct(Flat.GetSafeNormal(), Way) < 0.6)) return false;
		Best = Away;
		return true;
	};

	FStandingTree Tree;
	ForTrees(World, 300.0, [&](const FStandingTree& T)
	{
		if (T.Shape.Height > 1.5 && FMath::Abs(FVector::DotProduct(T.Foot - World, Up)) < 260.0 && Counts(T.Foot, Trunk(T.Shape, 1.0) * 50.0)) Tree = T;
	});

	// Those already down: along their trunk, up to where the crown starts to thin out.
	int32 Lying = INDEX_NONE;
	FVector LyingAt = FVector::ZeroVector;
	for (int32 i = 0; i < Felled.Num(); ++i)
	{
		const FFelled& F = Felled[i];
		if (F.World != WorldNumber || F.bCut || !F.Lying.IsValid() || F.Fall.Angle < F.End - 0.05) continue;
		const FTransform T = F.Lying->GetComponentTransform();
		const FVector Foot = T.GetLocation(), Tip = Foot + T.GetUnitAxis(EAxis::Z) * (F.Height * 70.0);
		const FVector Near = FMath::ClosestPointOnSegment(World - Up * 60.0, Foot, Tip);
		if (FMath::Abs(FVector::DotProduct(Near - World, Up)) < 220.0 && Counts(Near, F.Height)) Lying = i, LyingAt = Near;
	}

	// Dead wood the forest was made with.
	UHierarchicalInstancedStaticMeshComponent* Dead = nullptr;
	int32 DeadIndex = INDEX_NONE;
	FTransform DeadPlace;
	FVector DeadAt = FVector::ZeroVector;
	const FVector Local = Home.InverseTransformPositionNoScale(World);
	for (const TPair<FPlanetKey, FCell>& Pair : Cells)
	{
		const FCell& Cell = Pair.Value;
		if (!Cell.bBuilt || Cell.bFar || FVector::Dist(Cell.Center, Local) > Shape.Radius * UE_DOUBLE_HALF_PI / double(1 << Pair.Key.Level) + 3000.0) continue;
		for (int32 i = 0; i < Cell.Components.Num() && i < Cell.Kinds.Num(); ++i)
		{
			UHierarchicalInstancedStaticMeshComponent* C = Cell.Components[i].Get();
			if (!C || Cell.Kinds[i] != 2 || !C->GetStaticMesh() || !IsDeadWood(C->GetStaticMesh()->GetName())) continue;
			const FBox Box = C->GetStaticMesh()->GetBoundingBox();
			for (int32 Index = 0; Index < C->PerInstanceSMData.Num(); ++Index)
			{
				FTransform T;
				C->GetInstanceTransform(Index, T, true);
				if (T.GetScale3D().Z < 0.01 || FVector::Dist(T.GetLocation(), World) > Box.GetSize().Size() * T.GetScale3D().Z + 300.0) continue;
				const FVector Near = T.TransformPosition(Box.GetClosestPointTo(T.InverseTransformPosition(World - Up * 60.0)));
				if (FMath::Abs(FVector::DotProduct(Near - World, Up)) < 220.0 && Counts(Near, 0.0)) Dead = C, DeadIndex = Index, DeadPlace = T, DeadAt = Near;
			}
		}
	}

	if (Dead)
	{
		const FVector Size = Dead->GetStaticMesh()->GetBoundingBox().GetSize() * DeadPlace.GetScale3D() / 100.0;
		const double Thickness = DeadThickness(Size), Whole = BreakEnergy(Thickness);
		const FVector Foot = Home.InverseTransformPositionNoScale(DeadPlace.GetLocation());
		// Rotten: half the blows.
		const double Each = Whole / FMath::Max(2, PlanetGear::Blows(Thickness) / 2);
		Out.bHit = true;
		Out.Place = DeadAt;
		Out.Left = FMath::Max(0, FMath::CeilToInt32((Whole - SpentOn(Foot)) / Each - 0.01));
		if (bLookOnly) return Out;
		Hurt(Foot, Each);
		if (--Out.Left > 0) return Out;
		Out.Logs = PlanetGear::Logs(Size.GetMax());
		BurstWood(*Dead, DeadIndex, DeadPlace, Thickness, Way * 60.0);
		return Out;
	}
	if (Lying != INDEX_NONE)
	{
		FFelled& F = Felled[Lying];
		Out.bHit = true;
		Out.Place = LyingAt;
		const int32 Need = FMath::Max(2, PlanetGear::Blows(F.Height / 50.0) / 2);
		Out.Left = Need - F.Chopped;
		if (bLookOnly) return Out;
		--Out.Left;
		if (++F.Chopped < Need) return Out;
		F.bCut = true;
		Out.Logs = PlanetGear::Logs(F.Height);
		const FTransform T = F.Lying->GetComponentTransform();
		const FVector Along = T.GetUnitAxis(EAxis::Z);
		ScatterWood(T.GetLocation() + Along * (F.Height * 30.0), Along, F.Height * 60.0, F.Height * 2.0 * 0.8, Up * 40.0, PlanetRandom::Numbered(Lying, int32(F.Height * 10.0)));
		F.Lying->SetVisibility(false);
		return Out;
	}
	if (Tree.Component)
	{
		const double Thickness = Trunk(Tree.Shape, 1.0), Whole = BreakEnergy(Thickness), Each = Whole / PlanetGear::Blows(Thickness);
		const FVector Foot = Home.InverseTransformPositionNoScale(Tree.Foot);
		Out.bHit = true;
		Out.Place = Tree.Foot + Up * FMath::Clamp(FVector::DotProduct(World - Tree.Foot, Up), 30.0, 220.0)
			+ FVector::VectorPlaneProject(World - Tree.Foot, Up).GetSafeNormal() * (Thickness * 50.0);
		Out.Left = FMath::Max(0, FMath::CeilToInt32((Whole - SpentOn(Foot)) / Each - 0.01));
		if (bLookOnly) return Out;
		Hurt(Foot, Each);
		if (--Out.Left > 0) return Out;
		Out.bFell = true;
		// Away from who cuts it, by its own weight: nothing leans on it.
		Fell(*Tree.Component, Tree.Index, Tree.Local, Tree.Shape.Height, Way * 100.0, Who, 1.0, -1.0e4);
		Felled.Last().Pusher = nullptr;
	}
	return Out;
}

bool AProceduralPlanet::StruckTree(const FVector& Place, double Within, APawn& Who, FVector& OutFoot, FVector& OutTip)
{
	const FVector Up = UpAt(Place);
	FStandingTree Best;
	double Tall = 4.0;
	ForTrees(Place, Within, [&](const FStandingTree& T)
	{
		if (T.Shape.Height > Tall && FVector::VectorPlaneProject(T.Foot - Place, Up).SizeSquared() < Within * Within) Tall = T.Shape.Height, Best = T;
	});
	if (!Best.Component) return false;
	OutFoot = Best.Foot;
	OutTip = Best.Foot + Up * (Tall * 95.0);
	FVector Side, Other;
	Up.FindBestAxisVectors(Side, Other);
	const double Way = FMath::Frac(OutFoot.X * 0.013) * 2.0 * UE_DOUBLE_PI;
	Fell(*Best.Component, Best.Index, Best.Local, Tall, (Side * FMath::Cos(Way) + Other * FMath::Sin(Way)) * 100.0, Who, 1.0, -1.0e4);
	Felled.Last().Pusher = nullptr;
	return true;
}

void AProceduralPlanet::ForTrees(const FVector& World, double Reach, TFunctionRef<void(const FStandingTree&)> Visit, int32 Kind) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(World), Up = UpAt(World);
	for (const TPair<FPlanetKey, FCell>& Pair : Cells)
	{
		const FCell& Cell = Pair.Value;
		if (!Cell.bBuilt || FVector::Dist(Cell.Center, Local) > Shape.Radius * UE_DOUBLE_HALF_PI / double(1 << Pair.Key.Level) + Tallest + Reach) continue;
		for (int32 i = 0; i < Cell.Components.Num() && i < Cell.Kinds.Num(); ++i)
		{
			UHierarchicalInstancedStaticMeshComponent* C = Cell.Components[i].Get();
			if (!C || Cell.Kinds[i] != Kind || !C->GetStaticMesh()) continue;
			const FBoxSphereBounds Bounds = C->GetStaticMesh()->GetBounds();
			const double Top = Bounds.Origin.Z + Bounds.BoxExtent.Z, Crown = FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) * 0.8;
			const double Bare = PlanetWood::CrownShare(C->GetStaticMesh()->GetName());
			const FTransform Space = C->GetComponentTransform();
			const FVector Here = Space.InverseTransformPositionNoScale(World), Above = Space.InverseTransformVectorNoScale(Up);
			const double Far = Reach + Crown * 1.6;
			for (int32 Index = 0; Index < C->PerInstanceSMData.Num(); ++Index)
			{
				const FVector Off = FVector(C->PerInstanceSMData[Index].Transform.GetOrigin()) - Here;
				if ((Off - Above * FVector::DotProduct(Off, Above)).SizeSquared() > Far * Far) continue;
				FStandingTree Tree;
				C->GetInstanceTransform(Index, Tree.Local, false);
				const double Scale = Tree.Local.GetScale3D().Z;
				if (Scale < 0.01) continue;
				Tree.Component = C;
				Tree.Index = Index;
				Tree.Foot = Space.TransformPositionNoScale(Tree.Local.GetLocation());
				Tree.Shape.Height = Top * Scale / 100.0;
				Tree.Shape.Crown = Crown * Scale / 100.0;
				Tree.Shape.CrownBase = Tree.Shape.Height * Bare;
				Visit(Tree);
			}
		}
	}
}

TArray<FTransform> AProceduralPlanet::GetRocksInSea(FVector World, float Within) const
{
	TArray<FTransform> Out;
	ForTrees(World, Within, [&](const FStandingTree& Rock)
	{
		const double Foot = AltitudeAt(Rock.Foot), Wide = Rock.Shape.Crown * 100.0 / 0.8;
		// Cheap first: its foot under the sea, its top out of it.
		if (Foot > 0.0 || Foot + Rock.Shape.Height * 100.0 < 10.0 || Wide < 40.0 || FVector::Dist(Rock.Foot, World) > Within) return;
		const FVector Dir = DirectionAt(Rock.Foot);
		if (Shape.WaterLevel(Dir) > 1.0 || Shape.Height(Dir) > -8.0) return;
		Out.Emplace(FQuat::Identity, SurfacePoint(Dir, 0.f), FVector(Wide));
	}, 3);
	return Out;
}

TArray<FTransform> AProceduralPlanet::GetTreesNear(FVector World, float Within) const
{
	TArray<FTransform> Out;
	ForTrees(World, Within, [&](const FStandingTree& Tree)
	{
		if (FVector::Dist(Tree.Foot, World) < Within) Out.Emplace(FQuat::Identity, Tree.Foot, FVector(Tree.Shape.Height, Tree.Shape.Crown, Tree.Shape.CrownBase));
	});
	return Out;
}

FVector2D AProceduralPlanet::GetStrip(const APlanetCraft* Craft) const
{
	using namespace PlanetWood;
	if (!Craft) return FVector2D(-1.0, 0.0);
	const FHull& Shell = Hull(Craft->Kind);
	const FVector World = Craft->GetActorLocation(), Up = UpAt(World);
	const FVector Way = FVector::VectorPlaneProject(Craft->GetActorForwardVector(), Up).GetSafeNormal(), Right = FVector::CrossProduct(Up, Way);
	FStrip Strip;
	auto Add = [&](const FStandingTree& Tree)
	{
		if (Tree.Shape.Height < 0.6) return;   // stones it rolls over
		Count(Strip, Shell, Tree.Shape, FVector::DotProduct(Tree.Foot - World, Right) / 100.0, FVector::DotProduct(Tree.Foot - World, Way) / 100.0);
	};
	const double Far = Shell.Climb > 0.0 ? 16000.0 : (Shell.Reach() + 2.0) * 100.0;
	ForTrees(World, Far, Add);
	ForTrees(World, Far, Add, 2);   // lying trunks
	ForTrees(World, Far, Add, 3);
	// Water, or ground too steep to roll on.
	const double Here = GroundAt(World);
	double Last = Here;
	for (double At = 500.0; At <= Shell.Run * 100.0; At += 500.0)
	{
		const double Next = GroundAt(World + Way * At);
		if (FMath::Abs(Next - Last) > 500.0 * 0.3 || Next < WaterLevelAt(World + Way * At))
		{
			FTree Edge;
			Count(Strip, Shell, Edge, 0.0, At / 100.0);
			break;
		}
		Last = Next;
	}
	return Strip.Length > 1.0e6 ? FVector2D(-1.0, 0.0) : FVector2D(Strip.Length, Strip.Needed);
}

void AProceduralPlanet::TouchWood(APawn& Vehicle, float Dt)
{
	using namespace PlanetWood;
	APlanetCraft* Craft = Cast<APlanetCraft>(&Vehicle);
	if (Craft && (Craft->IsCosmic() || (Craft->IsWrecked() && !Craft->IsTumbling()))) return;
	const FVector Velocity = Vehicle.GetVelocity();
	const double Speed = Velocity.Size() / 100.0;
	FContact& Contact = Contacts.FindOrAdd(&Vehicle);
	for (TPair<FVector, double>& Bent : Contact.Bent) Bent.Value -= Dt;
	Contact.Bent.RemoveAll([](const TPair<FVector, double>& Bent) { return Bent.Value <= 0.0; });
	const FHull& Shell = Hull(Craft ? Craft->Kind : EPlanetCraftKind::Car);
	const FVector Place = GetActorTransform().InverseTransformPositionNoScale(Vehicle.GetActorLocation());
	const bool bMoved = FVector::Dist(Place, Contact.Place) > Contact.Last * 100.0 * Dt * 1.5 + 200.0;
	const double Before = bMoved ? 0.0 : Contact.Last;
	Contact.Place = Place;
	Contact.Last = Speed;
	const double Solid = &Vehicle != DrivenVehicle.Get() ? 0.0 : Craft ? Craft->TakeBlow() : Jolt(Before, Speed, Dt);
	if (Speed < 0.5 && Solid <= 0.0)
	{
		Contact.Strain.Take(0.0, Shell.Hold, Dt);
		return;
	}
	const FVector World = Vehicle.GetActorLocation(), Up = UpAt(World);
	if (Solid > 0.0)
	{
		// What it was, for the journal.
		TArray<FOverlapResult> Around;
		FCollisionQueryParams Query(NAME_None, false, &Vehicle);
		GetWorld()->OverlapMultiByObjectType(Around, World + Up * 80.0, Vehicle.GetActorQuat(), FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects),
			FCollisionShape::MakeBox(FVector(Shell.Front * 100.0 + 60.0, Shell.Half * 100.0 + 30.0, 60.0)), Query);
		FString Names;
		for (const FOverlapResult& Hit : Around)
		{
			const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Hit.GetComponent());
			Names += TEXT(" ") + (Mesh && Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetName() : GetNameSafe(Hit.GetComponent()));
		}
		UE_LOG(LogTemp, Log, TEXT("Blow: %s lost %.1f m/s against%s"), *Vehicle.GetName(), Solid, *Names);
	}
	const FVector Lowest = World - Up * (Craft ? Craft->GetKeel() : 0.0);
	if (AltitudeAt(Lowest) - GroundAt(Lowest) > Tallest && Solid <= 0.0)
	{
		Contact.Last = 0.0;
		Contact.Strain.Take(0.0, Shell.Hold, Dt);
		return;
	}
	FVector Heading = FVector::VectorPlaneProject(Velocity, Up);
	Heading = Heading.Size() > 50.0 ? Heading.GetSafeNormal() : FVector::VectorPlaneProject(Vehicle.GetActorForwardVector(), Up).GetSafeNormal();
	const FVector Right = FVector::CrossProduct(Up, Heading);
	// Two frames ahead: the solid trunk must be gone before the hull is on it.
	const double Look = 0.3 + Speed * 2.0 * FMath::Max(double(Dt), 1.0 / 60.0);

	struct FMet
	{
		FStandingTree Tree;
		double At, Along, Side;
	};
	TArray<FMet> Met;
	FBrush Crowns;
	const FTransform Planet = GetActorTransform();
	ForTrees(World, (Shell.Reach() + Shell.Front + Look) * 100.0, [&](const FStandingTree& Tree)
	{
		const FVector To = Tree.Foot - World;
		FMet One;
		One.Tree = Tree;
		One.Side = FVector::DotProduct(To, Right) / 100.0;
		One.Along = FVector::DotProduct(To, Heading) / 100.0;
		const double Foot = FVector::DotProduct(Lowest - Tree.Foot, Up) / 100.0;
		Crowns = Sum(Crowns, Brush(Shell, Tree.Shape, One.Side, One.Along, Foot));
		One.At = Meets(Shell, Tree.Shape, One.Side, Foot);
		if (One.At < 0.0 || One.Along < -0.3) return;
		// The hull touches with its nose, the wings beside the pivot.
		const bool bNose = FMath::Abs(One.Side) < Shell.Half + 0.2;
		if (One.Along < (bNose ? Shell.Front : 0.6) + Look) Met.Add(One);
	});

	UPlanetVehicleFx* Fx = Vehicle.FindComponentByClass<UPlanetVehicleFx>();
	double Left = Speed, Yaw = 0.0, Roll = 0.0;
	if (Crowns.Share > 0.0)
	{
		const FDrag Pull = Drag(Shell, Crowns, Speed);
		Left = FMath::Max(0.0, Left - Pull.Slow * Dt);
		Yaw = Pull.Yaw * Dt;
		Roll = Pull.Roll * Dt;
		if (Fx && Speed > 5.0) Fx->Shed(World + Up * Shell.Top * 50.0 + Right * Crowns.Arm * 100.0, Velocity, 150.0, FMath::CeilToInt32(Crowns.Share * 4.0));
	}
	Met.Sort([](const FMet& A, const FMet& B) { return A.Along < B.Along; });
	const FMet* Holds = nullptr;
	for (const FMet& One : Met)
	{
		const FVector Foot = Planet.InverseTransformPositionNoScale(One.Tree.Foot);
		if (Contact.Bent.ContainsByPredicate([&](const TPair<FVector, double>& B) { return FVector::DistSquared(B.Key, Foot) < SameTree * SameTree; })) continue;
		const FStrike Blow = Strike(Shell, One.Tree.Shape, One.At, Left, SpentOn(Foot));
		// Caught by a wing it swings round it.
		Yaw += (Left - Blow.Speed) * One.Side / FMath::Max(1.0, FMath::Square(Shell.Reach()));
		const double Struck = Left;
		Left = Blow.Speed;
		if (Fx) Fx->Shed(One.Tree.Foot + Up * One.At * 100.0, Velocity, 80.0, 14);
		if (Blow.bFalls) Fell(*One.Tree.Component, One.Tree.Index, One.Tree.Local, One.Tree.Shape.Height, Velocity, Vehicle,
			One.At + Shell.Top * 0.6, FMath::Abs(One.Side) < Shell.Half + 0.2 ? Shell.Front : 0.6);
		else if (Blow.bBreaks) Contact.Bent.Emplace(Foot, 1.5);
		else
		{
			// It holds, but the next blow starts from there: in the end any tree comes down.
			Hurt(Foot, Wound(Shell, Struck));
			Holds = &One;
			break;
		}
	}
	if (Left > 1.0)
	{
		const double After = TouchDeadWood(Vehicle, Lowest, Heading, Left, Look);
		if (Fx && After < Left) Fx->Shed(World + Heading * Shell.Front * 100.0, Velocity, 80.0, 14);
		Left = After;
	}
	const bool bBreaksUp = Contact.Strain.Take(Solid + Speed - Left, Shell.Hold, Dt);
	if (Left < Speed)
	{
		Contact.Last = Left;
		const double Kept = Left / Speed;
		if (Craft && !Craft->IsWrecked()) Craft->Hinder(Kept, Yaw, Roll);
		else if (UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Vehicle.GetRootComponent()); Body && Body->IsSimulatingPhysics())
		{
			Body->SetPhysicsLinearVelocity(Velocity * Kept);
			Body->AddTorqueInRadians((Up * Yaw - Heading * Roll) / Dt, NAME_None, true);
		}
	}
	if (!bBreaksUp || (Craft && Craft->IsWrecked()) || &Vehicle != DrivenVehicle.Get()) return;

	++WreckCount;
	UE_LOG(LogTemp, Log, TEXT("Wreck: %s at %.1f m/s, %.0f %% in the crowns, %s"), *Vehicle.GetName(), FMath::Max(Before, Speed), Crowns.Share * 100.0,
		Holds ? *FString::Printf(TEXT("stopped by a %.1f m tree"), Holds->Tree.Shape.Height) : Solid > 0.0 ? TEXT("against something solid") : TEXT("no trunk held"));
	Contact.Strain.Taken = 0.0;
	if (Craft) Craft->Wreck();
	if (Fx) Fx->Smoulder();
	TArray<AActor*> Aboard;
	Vehicle.GetAttachedActors(Aboard);
	for (AActor* Rider : Aboard)
	{
		if (UPlanetCharacterComponent* Driver = Rider ? Rider->FindComponentByClass<UPlanetCharacterComponent>() : nullptr)
		{
			Driver->ThrowOut(Shell.bOpen ? Velocity * 0.7 + Up * 250.0 : Velocity * (Left / FMath::Max(Speed, 0.1)) * 0.5 + Up * 100.0);
			break;
		}
	}
}

void AProceduralPlanet::UpdateWood(float Dt)
{
	if (Dt <= 0.f) return;
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.Wood);
	const double Began = FPlatformTime::Seconds();
	ON_SCOPE_EXIT { WoodMs = float((FPlatformTime::Seconds() - Began) * 1000.0); };
	const TArray<TWeakObjectPtr<APawn>> Now = Vehicles;   // a wreck changes what is driven
	for (const TWeakObjectPtr<APawn>& Vehicle : Now)
	{
		if (Vehicle.IsValid()) TouchWood(*Vehicle, Dt);
	}
	for (auto It = Contacts.CreateIterator(); It; ++It)
	{
		if (!It->Key.IsValid()) It.RemoveCurrent();
	}

	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Eye = PC && PC->PlayerCameraManager ? GetActorTransform().InverseTransformPositionNoScale(PC->PlayerCameraManager->GetCameraLocation()) : FVector::ZeroVector;
	const double Weight = 9.8 * GetGravityShare();
	for (FFelled& Tree : Felled)
	{
		const double Away = FVector::Dist(Tree.Stood.GetLocation(), Eye);
		if (Tree.World != WorldNumber || Away > ShownWithin * 1.2) ShowFelled(Tree, false);
		else if (Away < ShownWithin && !Tree.Lying.IsValid())
		{
			ShowFelled(Tree, true);
			Tree.Fall.Angle = Tree.End;
			Tree.Fall.bDown = false;   // laid down below, once
			Tree.Fall.Rate = 0.0;
			Tree.Since = 10.0;
			Tree.Pusher = nullptr;
		}
		if (!Tree.Lying.IsValid() || Tree.Fall.bDown) continue;
		Tree.Fall.Step(Tree.Height, FMath::Max(Weight, 0.5), Tree.End, Dt);
		const FVector Foot = Tree.Stood.GetLocation(), Up = Foot.GetSafeNormal(), Way = FVector::CrossProduct(Tree.Axis, Up);
		Tree.Since += Dt;
		Tree.Slid = PlanetWood::Dragged(Tree.Blow, Tree.Height, Tree.Since);
		if (const APawn* Pusher = Tree.Pusher.Get())
		{
			const FVector From = GetActorTransform().InverseTransformPositionNoScale(Pusher->GetActorLocation()) - Foot;
			const double Past = FVector::DotProduct(From, Way) / 100.0 + Tree.Front - Tree.Slid;
			if (Past > Tree.Height || Tree.Since > 2.0) Tree.Pusher = nullptr;
			else Tree.Fall.Push(Past, Tree.At, Tree.End, Dt);
		}
		FTransform T = Tree.Stood;
		const FVector Moved = Foot + Way * (Tree.Slid * 100.0);
		const FTransform Turn = GetActorTransform();
		T.SetLocation(Moved + Up * (GroundAt(Turn.TransformPositionNoScale(Moved)) - GroundAt(Turn.TransformPositionNoScale(Foot))));
		T.SetRotation(FQuat(Tree.Axis, Tree.Fall.Angle) * T.GetRotation());
		Tree.Lying->SetRelativeTransform(T);
	}
}
