#include "PlanetHighClouds.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	TAutoConsoleVariable<float> CVarMiddle(TEXT("planet.CloudsMiddle"), -1.f, TEXT("Share of the sky under the middle clouds, 0 to 1; -1 follows the weather."));
	TAutoConsoleVariable<float> CVarHigh(TEXT("planet.CloudsHigh"), -1.f, TEXT("Share of the sky under the cirrus, 0 to 1; -1 follows the weather."));

	TAutoConsoleVariable<int32> CVarShadow(TEXT("planet.CloudsShadow"), 1, TEXT("1: the middle and high clouds shade the ground."));

	TAutoConsoleVariable<int32> CVarVolume(TEXT("planet.CloudsVolume"), 1, TEXT("1: around the viewer the middle and high clouds have a body; 0: flat sheets."));

	/** Radius of the sphere in its own space, cm: the component is scaled to the planet. */
	constexpr double MeshRadius = 1.0e5;
	/** Quads along a side of the cube: 3 km each on a planet of 100 km, 13 m under the true sphere. */
	constexpr int32 Quads = 48;
	/** Seconds the sheets take to follow the weather. */
	constexpr float Slow = 12.f;
}

PlanetClouds::FStoreys PlanetClouds::StoreysUnder(double SpaceStartKm, double BaseKm, double TopKm)
{
	FStoreys Out;
	Out.High = FMath::Min(0.95 * SpaceStartKm, 9.0);
	Out.Middle = FMath::Min(0.79 * SpaceStartKm, 5.0);
	Out.LowTop = FMath::Min(TopKm, 0.7 * SpaceStartKm);
	Out.LowBase = FMath::Min(BaseKm, 0.5 * Out.LowTop);
	return Out;
}

PlanetClouds::FLayer PlanetClouds::LayerFor(const FStoreys& S)
{
	// A cell of the middle storey is a tenth as thick as the air under space is deep, the cirrus thinner; both around the height of
	// their sheet, clear of the low clouds and of one another.
	const double Room = S.Middle - S.LowTop, Gap = S.High - S.Middle;
	const double MiddleBase = S.Middle - FMath::Min(0.4 * Room, 0.35), MiddleTop = S.Middle + FMath::Min(0.35 * Gap, 0.35);
	const double Thin = FMath::Min(0.2 * Gap, 0.25), HighBase = S.High - Thin, HighTop = S.High + Thin;
	FLayer Out;
	Out.Height = HighTop + 0.02 * Gap - S.LowBase;
	Out.Low = (S.LowTop - S.LowBase) / Out.Height;
	Out.Middle = FVector2D(MiddleBase - S.LowBase, MiddleTop - MiddleBase) / Out.Height;
	Out.High = FVector2D(HighBase - S.LowBase, HighTop - HighBase) / Out.Height;
	return Out;
}

double PlanetClouds::VolumeShare(double EyeKm, const FStoreys& Storeys)
{
	return 1.0 - FMath::SmoothStep(1.6 * Storeys.High, 3.0 * Storeys.High, EyeKm);
}

PlanetClouds::FSheets PlanetClouds::SheetsFor(const PlanetWeather::FState& Weather)
{
	FSheets Out;
	const float Cloud = FMath::Clamp(Weather.Cloud, 0.f, 1.f);
	Out.High = 0.45f + 0.3f * FMath::SmoothStep(0.05f, 0.6f, Cloud);
	Out.Middle = FMath::Min(0.95f, 0.3f + 0.5f * FMath::SmoothStep(0.2f, 0.85f, Cloud) + 0.2f * FMath::Clamp(FMath::Max(Weather.Rain, Weather.Snow), 0.f, 1.f));
	return Out;
}

double PlanetClouds::LocalShare(double EyeKm, const FStoreys& Storeys)
{
	return 1.0 - FMath::SmoothStep(1.2 * Storeys.High, 4.0 * Storeys.High, EyeKm);
}

float PlanetClouds::ShadowShare(float Cloud, double EyeKm)
{
	return FMath::Lerp(1.f, 0.3f, FMath::SmoothStep(0.4f, 0.9f, Cloud)) * float(1.0 - FMath::SmoothStep(15.0, 30.0, EyeKm));
}

void UPlanetHighClouds::Shade(float Share)
{
	if (!Sun.IsValid())
	{
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
			if (Light && Light->IsUsedAsAtmosphereSunLight() && Light->GetAtmosphereSunLightIndex() == 0) Sun = Light;
		}
		if (!Sun.IsValid()) return;
	}
	if (!Shadow)
	{
		UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCloudShadow.M_PlanetCloudShadow"));
		if (!Look) return;
		Shadow = UMaterialInstanceDynamic::Create(Look, this);
	}
	UMaterialInterface* Wanted = Share > 0.f && CVarShadow.GetValueOnGameThread() != 0 ? Shadow.Get() : nullptr;
	if (Sun->LightFunctionMaterial != Wanted)
	{
		// Beyond, a cloud is a pixel wide: what a scattered sky takes on average.
		Sun->SetLightFunctionFadeDistance(4.0e6f);
		Sun->SetLightFunctionDisabledBrightness(0.9f);
		Sun->SetLightFunctionMaterial(Wanted);
	}
	if (!Wanted) return;
	const FTransform& Planet = GetComponentTransform();
	Shadow->SetDoubleVectorParameterValue(TEXT("Centre"), FVector4(Planet.GetLocation(), 0.0));
	const TCHAR* Names[3] = { TEXT("AxisX"), TEXT("AxisY"), TEXT("AxisZ") };
	for (int32 k = 0; k < 3; ++k) Shadow->SetVectorParameterValue(Names[k], FLinearColor(FVector3f(Planet.GetUnitAxis(EAxis::Type(k + 1)))));
	Shadow->SetScalarParameterValue(TEXT("Strength"), Share);
}

void UPlanetHighClouds::Chart(const FVector& Zenith, const PlanetClouds::FSheets& Cover)
{
	if (!Shadow && !Layer.IsValid()) return;
	// The wind carries what was drawn; the weather and the way of the viewer do not wait.
	const double Time = GetWorld()->GetTimeSeconds();
	const double Half = 2.0e6 / SeaRadius;
	if (Time - ChartedAt < 60.0 && FVector::Dist(Zenith, Anchor) < 0.2 * Half
		&& FMath::Abs(Cover.Middle - Charted.Middle) < 0.02f && FMath::Abs(Cover.High - Charted.High) < 0.02f) return;
	if (!Map)
	{
		UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCloudMap.M_PlanetCloudMap"));
		Drawn = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/RT_PlanetCloudMap.RT_PlanetCloudMap"));
		if (!Look || !Drawn) return;
		Map = UMaterialInstanceDynamic::Create(Look, this);
	}
	ChartedAt = Time;
	Anchor = Zenith;
	Charted = Cover;
	FVector East, North;
	Anchor.FindBestAxisVectors(East, North);
	UMaterialInstanceDynamic* Body = Layer.IsValid() ? Cast<UMaterialInstanceDynamic>(Layer->GetMaterial()) : nullptr;
	for (UMaterialInstanceDynamic* Look : { Map.Get(), Shadow.Get(), Body })
	{
		if (!Look) continue;
		Look->SetVectorParameterValue(TEXT("Anchor"), FLinearColor(FVector3f(Anchor)));
		Look->SetVectorParameterValue(TEXT("East"), FLinearColor(FVector3f(East)));
		Look->SetVectorParameterValue(TEXT("North"), FLinearColor(FVector3f(North)));
		Look->SetScalarParameterValue(TEXT("HalfAngle"), float(Half));
		Look->SetScalarParameterValue(TEXT("BakeTime"), float(Time));
		Look->SetScalarParameterValue(TEXT("RadiusMiddle"), float(SeaRadius + 1.0e5 * Storeys.Middle));
		Look->SetScalarParameterValue(TEXT("RadiusHigh"), float(SeaRadius + 1.0e5 * Storeys.High));
	}
	Map->SetScalarParameterValue(TEXT("CoverMiddle"), Cover.Middle);
	Map->SetScalarParameterValue(TEXT("CoverHigh"), Cover.High);
	UKismetRenderingLibrary::DrawMaterialToRenderTarget(this, Drawn, Map);
}

void UPlanetHighClouds::Fill(const FVector& Zenith, double EyeKm)
{
	if (!Layer.IsValid())
	{
		for (TActorIterator<AVolumetricCloud> It(GetWorld()); It; ++It) Layer = It->FindComponentByClass<UVolumetricCloudComponent>();
		ChartedAt = -1.0e9;
	}
	UMaterialInstanceDynamic* Body = Layer.IsValid() ? Cast<UMaterialInstanceDynamic>(Layer->GetMaterial()) : nullptr;
	Volume = Body && bCast && CVarVolume.GetValueOnGameThread() != 0 ? float(PlanetClouds::VolumeShare(EyeKm, Storeys)) : 0.f;
	for (UMaterialInstanceDynamic* Look : Looks)
	{
		Look->SetScalarParameterValue(TEXT("Volume"), Volume);
		Look->SetScalarParameterValue(TEXT("Reach"), float(PlanetClouds::VolumeReach));
	}
	if (!Body) return;
	const PlanetClouds::FLayer In = PlanetClouds::LayerFor(Storeys);
	// Without them the layer is the low clouds' alone, as finely sampled as before.
	const double Height = Volume > 0.f ? In.Height : Storeys.LowTop - Storeys.LowBase;
	if (!FMath::IsNearlyEqual(Height, LayerKm))
	{
		LayerKm = Height;
		Layer->SetLayerHeight(float(Height));
		Body->SetScalarParameterValue(TEXT("LowStretch"), float(Height / (Storeys.LowTop - Storeys.LowBase)));
		Body->SetVectorParameterValue(TEXT("Middle"), FLinearColor(float(In.Middle.X), float(In.Middle.Y), float(In.Middle.Y * In.Height * 1000.0)));
		Body->SetVectorParameterValue(TEXT("High"), FLinearColor(float(In.High.X), float(In.High.Y), float(In.High.Y * In.Height * 1000.0)));
		Body->SetScalarParameterValue(TEXT("Reach"), float(PlanetClouds::VolumeReach));
	}
	Body->SetScalarParameterValue(TEXT("Volume"), Volume);
	if (Volume <= 0.f) return;
	const FTransform& Planet = GetComponentTransform();
	Body->SetDoubleVectorParameterValue(TEXT("Centre"), FVector4(Planet.GetLocation(), 0.0));
	const TCHAR* Names[3] = { TEXT("AxisX"), TEXT("AxisY"), TEXT("AxisZ") };
	for (int32 k = 0; k < 3; ++k) Body->SetVectorParameterValue(Names[k], FLinearColor(FVector3f(Planet.GetUnitAxis(EAxis::Type(k + 1)))));
	Body->SetVectorParameterValue(TEXT("Viewer"), FLinearColor(FVector3f(Zenith)));
}

void UPlanetHighClouds::Lay()
{
	UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetHighClouds.M_PlanetHighClouds"));
	if (!Look) return;
	TArray<FVector> Places, Normals;
	TArray<int32> Triangles;
	constexpr int32 N = Quads + 1;
	for (int32 Face = 0; Face < 6; ++Face)
	{
		const int32 First = Places.Num(), Axis = Face / 2;
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				// Equal angles rather than equal lengths: the quads keep about the same size.
				FVector P;
				P[Axis] = Face % 2 ? -1.0 : 1.0;
				P[(Axis + 1) % 3] = FMath::Tan((double(i) / Quads - 0.5) * UE_DOUBLE_HALF_PI);
				P[(Axis + 2) % 3] = FMath::Tan((double(j) / Quads - 0.5) * UE_DOUBLE_HALF_PI);
				P.Normalize();
				Places.Add(P * MeshRadius);
				Normals.Add(P);
			}
		}
		for (int32 j = 0; j < Quads; ++j)
		{
			for (int32 i = 0; i < Quads; ++i)
			{
				const int32 A = First + j * N + i;
				Triangles.Append({ A, A + N, A + 1, A + 1, A + N, A + N + 1 });
			}
		}
	}
	for (int32 k = 0; k < 2; ++k)
	{
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(this);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->SetVisibleInRayTracing(false);
		Mesh->RegisterComponent();
		Mesh->CreateMeshSection_LinearColor(0, Places, Triangles, Normals, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false, false);
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Look, this);
		Own->SetScalarParameterValue(TEXT("High"), float(k));
		Mesh->SetMaterial(0, Own);
		Sheets.Add(Mesh);
		Looks.Add(Own);
	}
}

void UPlanetHighClouds::Fit(double Radius, const PlanetClouds::FStoreys& InStoreys, bool bShown)
{
	Storeys = InStoreys;
	SeaRadius = Radius;
	bSettled = false;
	Above = -1;
	bCast = bShown;
	ChartedAt = -1.0e9;
	LayerKm = 0.0;
	if (!bShown && Sun.IsValid()) Shade(0.f);
	if (bShown && Sheets.Num() == 0) Lay();
	for (int32 k = 0; k < Sheets.Num(); ++k)
	{
		const double Own = Radius + 1.0e5 * (k ? Storeys.High : Storeys.Middle);
		Sheets[k]->SetRelativeScale3D(FVector(Own / MeshRadius));
		Sheets[k]->SetVisibility(bShown);
		Looks[k]->SetScalarParameterValue(TEXT("SheetRadius"), float(Own));
	}
}

void UPlanetHighClouds::Follow(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt)
{
	if (Sheets.Num() < 2) return;
	const PlanetClouds::FSheets Target = PlanetClouds::SheetsFor(Weather), Everyday;
	const float Step = bSettled ? 1.f - FMath::Exp(-Dt / Slow) : 1.f;
	bSettled = true;
	Now.Middle = FMath::Lerp(Now.Middle, Target.Middle, Step);
	Now.High = FMath::Lerp(Now.High, Target.High, Step);
	const double EyeKm = (Eye.Size() - SeaRadius) / 1.0e5;
	const float Local = float(PlanetClouds::LocalShare(EyeKm, Storeys));
	const FVector Zenith = Eye.GetSafeNormal();
	const float Forced[2] = { CVarMiddle.GetValueOnGameThread(), CVarHigh.GetValueOnGameThread() };
	const float Here[2] = { Now.Middle, Now.High }, Usual[2] = { Everyday.Middle, Everyday.High };
	PlanetClouds::FSheets Cover;
	for (int32 k = 0; k < 2; ++k)
	{
		// Around the viewer the weather of the place, further away the everyday share.
		const float Near = Forced[k] >= 0.f ? Forced[k] : FMath::Lerp(Usual[k], Here[k], Local), Far = Forced[k] >= 0.f ? Forced[k] : Usual[k];
		Looks[k]->SetScalarParameterValue(TEXT("CoverHere"), Near);
		Looks[k]->SetScalarParameterValue(TEXT("CoverUsual"), Far);
		(k ? Cover.High : Cover.Middle) = Near;
		Looks[k]->SetVectorParameterValue(TEXT("Viewer"), FLinearColor(float(Zenith.X), float(Zenith.Y), float(Zenith.Z), 0.f));
	}
	const float Share = bCast ? PlanetClouds::ShadowShare(Weather.Cloud, EyeKm) : 0.f;
	Shade(Share);
	Fill(Zenith, EyeKm);
	if (Share > 0.f || Volume > 0.f) Chart(Zenith, Cover);
	// Both have the same centre: the engine cannot tell which one is behind. Under all the other see-through things.
	const int32 Over = EyeKm > 0.5 * (Storeys.Middle + Storeys.High);
	if (Over != Above)
	{
		Above = Over;
		Sheets[0]->SetTranslucentSortPriority(Over ? -20 : -19);
		Sheets[1]->SetTranslucentSortPriority(Over ? -19 : -20);
	}
}
