#include "PlanetOutfitView.h"
#include "PlanetOutfit.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<int32> CVarOutfit(TEXT("planet.Outfit"), 1, TEXT("What the character wears (key T): 0 clothes as made, then each outfit."));
static TAutoConsoleVariable<int32> CVarCloth(TEXT("planet.Cloth"), 1, TEXT("0 freezes capes and scarves."));

UPlanetOutfitComponent::UPlanetOutfitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// The bones must have their place of this frame.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FindGarment(TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetGarment"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FindFabric(TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCloth"));
	Garment = FindGarment.Object;
	Fabric = FindFabric.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FindVisor(TEXT("/Game/ProceduralPlanet/Explorer/MI_Visor"));
	Glass = FindVisor.Object;
}

FString UPlanetOutfitComponent::GetOutfitName() const
{
	return PlanetOutfit::All().IsValidIndex(Worn) ? PlanetOutfit::All()[Worn].Name : TEXT("");
}

bool UPlanetOutfitComponent::IsSuit() const
{
	return bSuited || Worn == PlanetOutfit::Suit();
}

void UPlanetOutfitComponent::Next()
{
	CVarOutfit->Set((FMath::Max(CVarOutfit.GetValueOnGameThread(), 0) + 1) % PlanetOutfit::All().Num(), ECVF_SetByConsole);
}

TArray<FVector> UPlanetOutfitComponent::GetHangs() const
{
	TArray<FVector> Out;
	for (const FLoose& L : Loose)
	{
		const PlanetCloth::FSheet& S = L.Sheet;
		FVector Sum = FVector::ZeroVector;
		for (int32 c = 0; c < S.Columns; ++c) Sum += (S.Points[(S.Rows - 1) * S.Columns + c] - S.Points[c]) / S.Columns;
		Out.Add(Sum);
	}
	return Out;
}

bool UPlanetOutfitComponent::FindBody()
{
	if (Body.IsValid()) return true;
	// The visible character (a MetaHuman) is a child actor spawned after play starts.
	TArray<AActor*> Visuals;
	GetOwner()->GetAttachedActors(Visuals, true, true);
	for (AActor* Visual : Visuals)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Meshes(Visual);
		for (USkeletalMeshComponent* Mesh : Meshes)
		{
			if (Mesh->GetName() == TEXT("Body") && Mesh->GetSkeletalMeshAsset() && Mesh->DoesSocketExist(TEXT("spine_05"))) Body = Mesh;
		}
		if (!Body.IsValid()) continue;
		Made.Reset();
		for (USkeletalMeshComponent* Mesh : Meshes)
		{
			if (Mesh->GetName() == TEXT("Torso") || Mesh->GetName() == TEXT("Legs") || Mesh->GetName() == TEXT("Feet")) Made.Add(Mesh, Mesh->GetMaterial(0));
		}
		Worn = -1;
		Skin.Reset();
		return true;
	}
	return false;
}

void UPlanetOutfitComponent::Dye(int32 Outfit)
{
	const PlanetOutfit::FOutfit& O = PlanetOutfit::All()[Outfit];
	for (const auto& [Mesh, Original] : Made)
	{
		if (!Mesh || !Original) continue;
		if (!O.bDyed || !Garment)
		{
			Mesh->SetMaterial(0, Original);
			continue;
		}
		UMaterialInstanceDynamic* Dyed = UMaterialInstanceDynamic::Create(Garment, this);
		for (const TCHAR* Name : { TEXT("BaseColor"), TEXT("Normal"), TEXT("Specular") })
		{
			UTexture* Texture = nullptr;
			if (Original->GetTextureParameterValue(FMaterialParameterInfo(Name), Texture) && Texture) Dyed->SetTextureParameterValue(Name, Texture);
		}
		const bool bTorso = Mesh->GetName() == TEXT("Torso"), bLegs = Mesh->GetName() == TEXT("Legs");
		Dyed->SetVectorParameterValue(TEXT("Vivid"), bTorso ? O.Vest : bLegs ? O.Trousers : O.Shoes);
		Dyed->SetVectorParameterValue(TEXT("Plain"), bTorso ? O.Sleeves : bLegs ? O.Trousers : O.Shoes);
		// The trousers were made nearly black: what is left of their texture is the folds.
		Dyed->SetScalarParameterValue(TEXT("Gain"), !bLegs ? 1.f : Outfit == PlanetOutfit::Suit() ? 18.f : 6.f);
		// A suit holds its air: it stands off the body.
		if (Outfit == PlanetOutfit::Suit()) Dyed->SetScalarParameterValue(TEXT("Puff"), bTorso || bLegs ? 2.f : 1.2f);
		Mesh->SetMaterial(0, Dyed);
	}
	// No bare skin where there is no air: the gloves and the collar of the suit.
	const bool bSuit = Outfit == PlanetOutfit::Suit() && Garment;
	if (bSuit == (Skin.Num() > 0)) return;
	if (!bSuit)
	{
		for (int32 i = 0; i < Skin.Num(); ++i) Body->SetMaterial(i, Skin[i]);
		Skin.Reset();
		return;
	}
	UMaterialInstanceDynamic* Glove = UMaterialInstanceDynamic::Create(Garment, this);
	for (const TCHAR* Name : { TEXT("Vivid"), TEXT("Plain") }) Glove->SetVectorParameterValue(Name, O.Shoes * 1.6f);
	Glove->SetScalarParameterValue(TEXT("Puff"), 0.5f);
	for (int32 i = 0; i < Body->GetNumMaterials(); ++i)
	{
		Skin.Add(Body->GetMaterial(i));
		Body->SetMaterial(i, Glove);
	}
}

void UPlanetOutfitComponent::Wear(int32 Outfit)
{
	if (!FindBody()) return;
	Outfit = FMath::Clamp(Outfit, 0, PlanetOutfit::All().Num() - 1);
	if (Outfit == Worn) return;
	Worn = Outfit;
	for (UProceduralMeshComponent* C : Solid) if (C) C->DestroyComponent();
	for (FLoose& L : Loose) if (L.Look.IsValid()) L.Look->DestroyComponent();
	Solid.Reset();
	Loose.Reset();
	Dye(Outfit);
	const PlanetOutfit::FOutfit& O = PlanetOutfit::All()[Outfit];
	AActor* Visual = Body->GetOwner();
	auto Lay = [&]()
	{
		UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(Visual, NAME_None, RF_Transient);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	for (const PlanetOutfit::EAccessory Kind : O.Wears)
	{
		const FName Bone = PlanetOutfit::Bone(Kind);
		// From the body in its reference pose to the bone.
		const FTransform ToBone = FTransform(Body->GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Bone)).Inverse();
		FPlanetSection M;
		PlanetOutfit::Build(Kind, O.Main, O.Trim, M);
		UProceduralMeshComponent* C = Lay();
		C->SetupAttachment(Body.Get(), Bone);
		C->SetRelativeTransform(ToBone);
		C->RegisterComponent();
		C->CreateMeshSection_LinearColor(0, M.Vertices, M.Triangles, M.Normals, M.TintRG, M.Colors, TArray<FProcMeshTangent>(), false);
		C->SetMaterial(0, Kind == PlanetOutfit::EAccessory::Visor && Glass ? Glass : Fabric);
		Solid.Add(C);

		const PlanetOutfit::FHanging H = PlanetOutfit::Hanging(Kind);
		if (H.Top.Num() < 2) continue;
		FLoose& L = Loose.AddDefaulted_GetRef();
		L.Bone = Bone;
		for (const FVector& P : H.Top) L.Top.Add(ToBone.TransformPosition(P));
		const FTransform Place = Body->GetSocketTransform(Bone);
		TArray<FVector> Top;
		for (const FVector& P : L.Top) Top.Add(Place.TransformPosition(P));
		L.Sheet.Cut(Top, H.Length, H.Rows, H.Flare);
		const int32 W = L.Sheet.Columns;
		for (int32 r = 0; r < L.Sheet.Rows; ++r)
		{
			for (int32 c = 0; c < W; ++c)
			{
				L.Uv.Add(FVector2D(4.0 * c, H.Length * r / (L.Sheet.Rows - 1)));
				// A border along the free edges, bands across a scarf.
				const bool bBorder = Kind == PlanetOutfit::EAccessory::Scarf ? r % 5 >= 3 : r >= L.Sheet.Rows - 2;
				L.Colors.Add(bBorder ? O.Trim : O.Main);
				if (r + 1 < L.Sheet.Rows && c + 1 < W)
				{
					const int32 A = r * W + c;
					L.Triangles.Append({ A, A + 1, A + W, A + 1, A + W + 1, A + W });
				}
			}
		}
		UProceduralMeshComponent* Look = Lay();
		Look->SetupAttachment(Visual->GetRootComponent());
		Look->SetUsingAbsoluteLocation(true);
		Look->SetUsingAbsoluteRotation(true);
		Look->SetUsingAbsoluteScale(true);
		Look->RegisterComponent();
		L.Look = Look;
		DrawLoose(L, true);
		Look->SetMaterial(0, Fabric);
	}
}

void UPlanetOutfitComponent::DrawLoose(FLoose& L, bool bNew)
{
	const PlanetCloth::FSheet& S = L.Sheet;
	const FVector Origin = S.Points[S.Columns / 2];
	TArray<FVector> At, Normals;
	At.Reserve(S.Points.Num());
	Normals.Reserve(S.Points.Num());
	for (int32 r = 0; r < S.Rows; ++r)
	{
		for (int32 c = 0; c < S.Columns; ++c)
		{
			At.Add(S.Points[r * S.Columns + c] - Origin);
			const FVector Across = S.Points[r * S.Columns + FMath::Min(c + 1, S.Columns - 1)] - S.Points[r * S.Columns + FMath::Max(c - 1, 0)];
			const FVector Along = S.Points[FMath::Min(r + 1, S.Rows - 1) * S.Columns + c] - S.Points[FMath::Max(r - 1, 0) * S.Columns + c];
			Normals.Add(FVector::CrossProduct(Along, Across).GetSafeNormal());
		}
	}
	L.Look->SetWorldLocation(Origin);
	if (bNew) L.Look->CreateMeshSection_LinearColor(0, At, L.Triangles, Normals, L.Uv, L.Colors, TArray<FProcMeshTangent>(), false);
	else L.Look->UpdateMeshSection_LinearColor(0, At, Normals, L.Uv, L.Colors, TArray<FProcMeshTangent>(), false);
}

TArray<PlanetCloth::FCapsule> UPlanetOutfitComponent::BodyShape() const
{
	struct FLimb { const TCHAR* From; const TCHAR* To; double Radius; };
	static const FLimb Limbs[] = {
		{ TEXT("pelvis"), TEXT("spine_05"), 17.5 }, { TEXT("spine_05"), TEXT("neck_02"), 8.0 }, { TEXT("neck_02"), TEXT("head"), 8.0 },
		{ TEXT("thigh_l"), TEXT("calf_l"), 10.5 }, { TEXT("thigh_r"), TEXT("calf_r"), 10.5 }, { TEXT("calf_l"), TEXT("foot_l"), 8.0 }, { TEXT("calf_r"), TEXT("foot_r"), 8.0 },
		{ TEXT("upperarm_l"), TEXT("lowerarm_l"), 7.5 }, { TEXT("upperarm_r"), TEXT("lowerarm_r"), 7.5 }, { TEXT("lowerarm_l"), TEXT("hand_l"), 6.0 }, { TEXT("lowerarm_r"), TEXT("hand_r"), 6.0 } };
	TArray<PlanetCloth::FCapsule> Out;
	for (const FLimb& L : Limbs) Out.Add({ Body->GetSocketLocation(L.From), Body->GetSocketLocation(L.To), L.Radius });
	// A chest is wider than it is deep, and the clothes have their own thickness; a hood hangs at the nape.
	const FVector Hips = Body->GetSocketLocation(TEXT("pelvis")), Chest = Body->GetSocketLocation(TEXT("spine_05")), Nape = Body->GetSocketLocation(TEXT("neck_01"));
	const FVector Left = Body->GetSocketLocation(TEXT("upperarm_l")), Right = Body->GetSocketLocation(TEXT("upperarm_r"));
	Out.Add({ Body->GetSocketLocation(TEXT("thigh_l")), FMath::Lerp(Chest, Left, 0.5), 15.0 });
	Out.Add({ Body->GetSocketLocation(TEXT("thigh_r")), FMath::Lerp(Chest, Right, 0.5), 15.0 });
	const FVector Up = (Nape - Hips).GetSafeNormal(), Back = FVector::CrossProduct(Left - Right, Up).GetSafeNormal();
	Out.Add({ Nape + Back * 7.0 - Up * 3.0, Nape + Back * 7.0 - Up * 14.0, 10.0 });
	return Out;
}

void UPlanetOutfitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!FindBody()) return;
	Wear(bSuited ? PlanetOutfit::Suit() : CVarOutfit.GetValueOnGameThread());
	for (UProceduralMeshComponent* C : Solid)
	{
		if (C && C->GetAttachSocketName() == TEXT("head") && C->IsVisible() == (bEyes || bBareHead)) C->SetVisibility(!(bEyes || bBareHead));
	}
	if (Loose.Num() == 0 || CVarCloth.GetValueOnGameThread() == 0 || Body->GetOwner()->IsHidden()) return;
	const TArray<PlanetCloth::FCapsule> Shape = BodyShape();
	for (FLoose& L : Loose)
	{
		if (!L.Look.IsValid()) continue;
		const FTransform Place = Body->GetSocketTransform(L.Bone);
		TArray<FVector> Top;
		Top.Reserve(L.Top.Num());
		for (const FVector& P : L.Top) Top.Add(Place.TransformPosition(P));
		L.Sheet.Step(DeltaTime, Top, Air, Shape);
		DrawLoose(L, false);
	}
}
