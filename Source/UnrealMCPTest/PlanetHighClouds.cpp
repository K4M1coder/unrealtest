#include "PlanetHighClouds.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	TAutoConsoleVariable<float> CVarMiddle(TEXT("planet.CloudsMiddle"), -1.f, TEXT("Share of the sky under the middle clouds, 0 to 1; -1 follows the weather."));
	TAutoConsoleVariable<float> CVarHigh(TEXT("planet.CloudsHigh"), -1.f, TEXT("Share of the sky under the cirrus, 0 to 1; -1 follows the weather."));

	TAutoConsoleVariable<int32> CVarShadow(TEXT("planet.CloudsShadow"), 1, TEXT("1: the middle and high clouds shade the ground."));

	/** Seconds the clouds take to follow the weather. */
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

double PlanetClouds::SeenAngle(double EyeKm, double RadiusKm, const FStoreys& Storeys)
{
	const double Eye = FMath::Max(EyeKm, 0.0);
	return FMath::Acos(RadiusKm / (RadiusKm + Eye)) + FMath::Acos(RadiusKm / (RadiusKm + 1.03 * Storeys.High));
}

int32 PlanetClouds::SamplesAt(double EyeKm, const FStoreys& Storeys)
{
	return FMath::RoundToInt32(FMath::Lerp(32.0, 96.0, FMath::SmoothStep(0.25 * Storeys.LowBase, Storeys.LowBase, EyeKm)));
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

void UPlanetHighClouds::Chart(const FVector& Zenith, const PlanetClouds::FSheets& Cover, const PlanetClouds::FSheets& Usual)
{
	UMaterialInstanceDynamic* Body = Layer.IsValid() ? Cast<UMaterialInstanceDynamic>(Layer->GetMaterial()) : nullptr;
	if (!Body) return;
	if (!Map)
	{
		UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCloudMap.M_PlanetCloudMap"));
		Drawn[0] = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/RT_PlanetCloudMap.RT_PlanetCloudMap"));
		Drawn[1] = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/RT_PlanetCloudGlobe.RT_PlanetCloudGlobe"));
		if (!Look || !Drawn[0] || !Drawn[1]) return;
		Map = UMaterialInstanceDynamic::Create(Look, this);
	}
	// The wind carries what was drawn; the weather and the way of the viewer do not wait. One map a frame at most.
	const double Time = GetWorld()->GetTimeSeconds();
	const double Half = 2.0e6 / SeaRadius;
	const double Drift[2] = { 0.2 * Half, PlanetClouds::MapDrift };
	const float Step[2] = { 0.02f, 0.05f };
	for (int32 k = 0; k < 2; ++k)
	{
		if (Time - ChartedAt[k] < 60.0 * (k + 1) && FVector::Dist(Zenith, Anchor[k]) < Drift[k]
			&& FMath::Abs(Cover.Middle - Charted[k].Middle) < Step[k] && FMath::Abs(Cover.High - Charted[k].High) < Step[k]) continue;
		ChartedAt[k] = Time;
		Anchor[k] = Zenith;
		Charted[k] = Cover;
		FVector East, North;
		Zenith.FindBestAxisVectors(East, North);
		const double Span = 2.0 * FMath::Sin(0.5 * PlanetClouds::GlobeAngle);
		const auto Place = [&](UMaterialInstanceDynamic* Look, const TCHAR* A, const TCHAR* E, const TCHAR* N, const TCHAR* T)
		{
			Look->SetVectorParameterValue(A, FLinearColor(FVector3f(Zenith)));
			Look->SetVectorParameterValue(E, FLinearColor(FVector3f(East)));
			Look->SetVectorParameterValue(N, FLinearColor(FVector3f(North)));
			Look->SetScalarParameterValue(T, float(Time));
		};
		for (UMaterialInstanceDynamic* Look : { Map.Get(), k == 0 ? Shadow.Get() : nullptr, k == 0 ? Body : nullptr })
		{
			if (!Look) continue;
			Place(Look, TEXT("Anchor"), TEXT("East"), TEXT("North"), TEXT("BakeTime"));
			Look->SetScalarParameterValue(TEXT("HalfAngle"), float(Half));
			Look->SetScalarParameterValue(TEXT("RadiusMiddle"), float(SeaRadius + 1.0e5 * Storeys.Middle));
			Look->SetScalarParameterValue(TEXT("RadiusHigh"), float(SeaRadius + 1.0e5 * Storeys.High));
		}
		if (k)
		{
			Place(Body, TEXT("GlobeAnchor"), TEXT("GlobeEast"), TEXT("GlobeNorth"), TEXT("GlobeTime"));
			Body->SetScalarParameterValue(TEXT("GlobeSpan"), float(Span));
		}
		Map->SetScalarParameterValue(TEXT("Span"), k ? float(Span) : 0.f);
		Map->SetVectorParameterValue(TEXT("Viewer"), FLinearColor(FVector3f(Zenith)));
		Map->SetScalarParameterValue(TEXT("CoverMiddle"), Cover.Middle);
		Map->SetScalarParameterValue(TEXT("CoverHigh"), Cover.High);
		Map->SetScalarParameterValue(TEXT("UsualMiddle"), Usual.Middle);
		Map->SetScalarParameterValue(TEXT("UsualHigh"), Usual.High);
		UKismetRenderingLibrary::DrawMaterialToRenderTarget(this, Drawn[k], Map);
	}
}

void UPlanetHighClouds::Fill(const FVector& Eye)
{
	if (!Layer.IsValid())
	{
		for (TActorIterator<AVolumetricCloud> It(GetWorld()); It; ++It) Layer = It->FindComponentByClass<UVolumetricCloudComponent>();
		ChartedAt[0] = ChartedAt[1] = -1.0e9;
	}
	UMaterialInstanceDynamic* Body = Layer.IsValid() ? Cast<UMaterialInstanceDynamic>(Layer->GetMaterial()) : nullptr;
	if (!Body) return;
	const PlanetClouds::FLayer In = PlanetClouds::LayerFor(Storeys);
	if (!FMath::IsNearlyEqual(In.Height, LayerKm))
	{
		LayerKm = In.Height;
		Layer->SetLayerHeight(float(In.Height));
		Body->SetScalarParameterValue(TEXT("LowStretch"), float(In.Height / (Storeys.LowTop - Storeys.LowBase)));
		Body->SetVectorParameterValue(TEXT("Middle"), FLinearColor(float(In.Middle.X), float(In.Middle.Y), float(In.Middle.Y * In.Height * 1000.0)));
		Body->SetVectorParameterValue(TEXT("High"), FLinearColor(float(In.High.X), float(In.High.Y), float(In.High.Y * In.Height * 1000.0)));
	}
	static IConsoleVariable* Samples = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricCloud.SampleMinCount"));
	const int32 Wanted = PlanetClouds::SamplesAt((Eye.Size() - SeaRadius) / 1.0e5, Storeys);
	if (Samples && Samples->GetInt() != Wanted) Samples->Set(Wanted, ECVF_SetByCode);
	const FTransform& Planet = GetComponentTransform();
	Body->SetDoubleVectorParameterValue(TEXT("Centre"), FVector4(Planet.GetLocation(), 0.0));
	const TCHAR* Names[3] = { TEXT("AxisX"), TEXT("AxisY"), TEXT("AxisZ") };
	for (int32 k = 0; k < 3; ++k) Body->SetVectorParameterValue(Names[k], FLinearColor(FVector3f(Planet.GetUnitAxis(EAxis::Type(k + 1)))));
	Body->SetVectorParameterValue(TEXT("Eye"), FLinearColor(FVector3f(Eye)));
}

void UPlanetHighClouds::Fit(double Radius, const PlanetClouds::FStoreys& InStoreys, bool bShown)
{
	Storeys = InStoreys;
	SeaRadius = Radius;
	bSettled = false;
	bCast = bShown;
	ChartedAt[0] = ChartedAt[1] = -1.0e9;
	LayerKm = 0.0;
	if (!bShown && Sun.IsValid()) Shade(0.f);
}

void UPlanetHighClouds::Follow(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt)
{
	if (!bCast) return;
	const PlanetClouds::FSheets Target = PlanetClouds::SheetsFor(Weather);
	const float Step = bSettled ? 1.f - FMath::Exp(-Dt / Slow) : 1.f;
	bSettled = true;
	Now.Middle = FMath::Lerp(Now.Middle, Target.Middle, Step);
	Now.High = FMath::Lerp(Now.High, Target.High, Step);
	const double EyeKm = (Eye.Size() - SeaRadius) / 1.0e5;
	// Around the viewer the weather of the place, farther away and from space the everyday share.
	const float Local = float(PlanetClouds::LocalShare(EyeKm, Storeys));
	PlanetClouds::FSheets Usual, Cover;
	const float Middle = CVarMiddle.GetValueOnGameThread(), High = CVarHigh.GetValueOnGameThread();
	if (Middle >= 0.f) Usual.Middle = Middle;
	if (High >= 0.f) Usual.High = High;
	Cover.Middle = Middle >= 0.f ? Middle : FMath::Lerp(Usual.Middle, Now.Middle, Local);
	Cover.High = High >= 0.f ? High : FMath::Lerp(Usual.High, Now.High, Local);
	Shade(PlanetClouds::ShadowShare(Weather.Cloud, EyeKm));
	Fill(Eye);
	Chart(Eye.GetSafeNormal(), Cover, Usual);
}
