#include "PlanetFalling.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "RenderUtils.h"

FVector PlanetFalling::Fold(const FVector& Way, const FVector& Box, int32 Times)
{
	const FVector Whole = Box * Times;
	return FVector(Way.X - Whole.X * FMath::FloorToDouble(Way.X / Whole.X), Way.Y - Whole.Y * FMath::FloorToDouble(Way.Y / Whole.Y), Way.Z - Whole.Z * FMath::FloorToDouble(Way.Z / Whole.Z));
}

FVector PlanetFalling::Place(const FVector& Start, int32 Own, const FVector& Drift, const FVector& Eye, const FVector& Box)
{
	const FVector At = Start * Box + Drift * (double(Own) / Eighths) - Eye;
	return Fold(At, Box, 1) - Box * 0.5;
}

FVector PlanetFalling::Streak(EKind Kind, const FVector& Going, const FVector& Eye)
{
	const FVector Past = (Going - Eye) * (Kind == EKind::Rain ? Blink : 1.0 / 120.0);   // as in the material
	const double Least = Kind == EKind::Rain ? 14.0 : 0.0, Most = Kind == EKind::Rain ? 260.0 : 120.0;
	return Past.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector) * FMath::Clamp(Past.Size(), Least, Most);
}

float PlanetFalling::LeavesIn(EPlanetBiome Biome, double Wind)
{
	float Trees = 0.f;
	switch (Biome)
	{
	case EPlanetBiome::Forest: Trees = 1.f; break;
	case EPlanetBiome::TropicalForest: Trees = 0.7f; break;
	case EPlanetBiome::MountainForest: Trees = 0.35f; break;   // needles, few broad leaves
	case EPlanetBiome::Marsh: Trees = 0.2f; break;
	case EPlanetBiome::Grassland: Trees = 0.12f; break;
	default: return 0.f;
	}
	// One now and then in still air; a gust shakes the trees.
	return Trees * float(0.06 + 0.94 * FMath::SmoothStep(180.0, 1100.0, Wind));
}

UProceduralMeshComponent* UPlanetFalling::Make(int32 Few, int32 Many, const TCHAR* Material, TObjectPtr<UMaterialInstanceDynamic>& Skin)
{
	UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, Material);
	if (!Look) return nullptr;
	const int32 Count = Few + Many;
	TArray<FVector> Points, Normals;
	TArray<FVector2D> Corner, Own, Layer;
	TArray<int32> Faces;
	TArray<FLinearColor> NoColour;
	TArray<FProcMeshTangent> NoTangent;
	Points.Reserve(Count * 4);
	FRandomStream Rng(302);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Start = FVector(Rng.FRand(), Rng.FRand(), Rng.FRand()) * 100.0;
		const FVector2D Mine((6 + Rng.RandHelper(5)) / double(PlanetFalling::Eighths), Rng.FRand());
		for (int32 c = 0; c < 4; ++c)
		{
			Points.Add(Start);
			Normals.Add(FVector::UpVector);
			Corner.Emplace(c == 1 || c == 2 ? 1.0 : 0.0, c >= 2 ? 1.0 : 0.0);
			Own.Add(Mine);
			Layer.Emplace(i < Few ? 0.0 : 1.0, 0.0);
		}
		const int32 V = i * 4;
		Faces.Append({ V, V + 1, V + 2, V, V + 2, V + 3 });
	}
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Mesh->SetUsingAbsoluteLocation(true);
	Mesh->SetUsingAbsoluteRotation(true);
	Mesh->SetUsingAbsoluteScale(true);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	Mesh->SetVisibleInRayTracing(false);
	Mesh->bAffectDynamicIndirectLighting = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->SetBoundsScale(120.f);   // the points are a metre wide, the card spreads them over the boxes
	Mesh->CreateMeshSection_LinearColor(0, Points, Faces, Normals, Corner, Own, Layer, TArray<FVector2D>(), NoColour, NoTangent, false);
	Skin = UMaterialInstanceDynamic::Create(Look, Mesh);
	Mesh->SetMaterial(0, Skin);
	Mesh->RegisterComponent();
	return Mesh;
}

void UPlanetFalling::Tell(UMaterialInstanceDynamic& Skin, PlanetFalling::EKind Kind, const FAir& Air, const FVector& Way)
{
	using namespace PlanetFalling;
	using PlanetMotes::FSkyline;
	const FVector Going = Air.Wind * PlanetMotes::WindDrag - FVector(0.0, 0.0, PlanetMotes::FallSpeed(Kind == EKind::Rain ? PlanetMotes::EKind::Rain : Kind == EKind::Snow ? PlanetMotes::EKind::Snow : PlanetMotes::EKind::Leaves));
	auto Set = [&Skin](const TCHAR* Name, const FVector& V, double W = 0.0) { Skin.SetVectorParameterValue(Name, FLinearColor(float(V.X), float(V.Y), float(V.Z), float(W))); };
	Set(TEXT("NearDrift"), Fold(Way, NearBox, Eighths));
	Set(TEXT("FarDrift"), Fold(Way, FarBox, Eighths));
	Set(TEXT("NearEye"), Fold(Air.Eye, NearBox, 1));
	Set(TEXT("FarEye"), Fold(Air.Eye, FarBox, 1));
	Set(TEXT("Going"), Going);
	Set(TEXT("EyeSpeed"), Air.EyeSpeed);
	Set(TEXT("Shelter"), Air.Shelter - Air.Eye, Air.ShelterSize);
	const double Whole = FSkyline::Side * FSkyline::Column;
	Set(TEXT("Columns"), FVector(Fold(Air.Eye, FVector(Whole), 1).X, Fold(Air.Eye, FVector(Whole), 1).Y, Air.Eye.Z), Air.bHigh ? 1.0 : 0.0);
	Skin.SetTextureParameterValue(TEXT("SkyMap"), SkyMap);
	Skin.SetScalarParameterValue(TEXT("Kind"), Kind == EKind::Rain ? 0.f : 1.f);
	if (Kind != EKind::Leaves) Long = float(Streak(Kind, Going, Air.EyeSpeed).Size());
}

void UPlanetFalling::Show(const FAir& Air, const PlanetMotes::FSkyline& Sky)
{
	using namespace PlanetFalling;
	using PlanetMotes::FSkyline;
	const float Dt = GetWorld()->GetDeltaSeconds();
	const bool bDrops = Air.Kind != EKind::None && Air.Amount > 0.01f, bLeaves = Air.Leaves > 0.005f && !Air.bHigh;
	Shown = bDrops ? Air.Amount : 0.f;
	if (bDrops && !Drops) Drops = Make(Near, Far, TEXT("/Game/ProceduralPlanet/Explorer/M_Falling.M_Falling"), DropSkin);
	if (bLeaves && !Blown) Blown = Make(LeavesNear, Leaves, TEXT("/Game/ProceduralPlanet/Explorer/M_FallingLeaf.M_FallingLeaf"), LeafSkin);
	if (Drops) Drops->SetVisibility(bDrops);
	if (Blown) Blown->SetVisibility(bLeaves);
	if (!bDrops && !bLeaves) return;

	if (!SkyMap)
	{
		SkyMap = UTexture2D::CreateTransient(FSkyline::Side, FSkyline::Side, PF_R32_FLOAT);
		SkyMap->SRGB = false;
		SkyMap->Filter = TF_Nearest;
		SkyMap->UpdateResource();
	}
	if (!Air.bHigh)
	{
		// The card reads the open sky column by column, under the number the column has in Skyline.
		constexpr int32 Count = FSkyline::Side * FSkyline::Side;
		float* Tops = new float[Count];
		Sky.Tops(MakeArrayView(Tops, Count));
		FUpdateTextureRegion2D* Whole = new FUpdateTextureRegion2D(0, 0, 0, 0, FSkyline::Side, FSkyline::Side);
		SkyMap->UpdateTextureRegions(0, 1, Whole, FSkyline::Side * sizeof(float), sizeof(float), reinterpret_cast<uint8*>(Tops),
			[](uint8* Data, const FUpdateTextureRegion2D* Regions) { delete[] reinterpret_cast<float*>(Data); delete Regions; });
	}
	// Added up frame after frame: the wind of now times the hours played would throw them all sideways at each gust (T272).
	const FVector Blow = Air.Wind * PlanetMotes::WindDrag * Dt;
	if (bDrops && Drops && DropSkin)
	{
		DropWay += Blow - FVector(0.0, 0.0, PlanetMotes::FallSpeed(Air.Kind == EKind::Rain ? PlanetMotes::EKind::Rain : PlanetMotes::EKind::Snow) * Dt);
		Drops->SetWorldLocation(Air.Eye);
		DropSkin->SetScalarParameterValue(TEXT("Amount"), Air.Amount);
		Tell(*DropSkin, Air.Kind, Air, DropWay);
	}
	if (bLeaves && Blown && LeafSkin)
	{
		LeafWay += Blow - FVector(0.0, 0.0, PlanetMotes::FallSpeed(PlanetMotes::EKind::Leaves) * Dt);
		Blown->SetWorldLocation(Air.Eye);
		LeafSkin->SetScalarParameterValue(TEXT("Amount"), Air.Leaves);
		Tell(*LeafSkin, EKind::Leaves, Air, LeafWay);
	}
}
