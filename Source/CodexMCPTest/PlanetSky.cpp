#include "PlanetSky.h"
#include "Components/SkyAtmosphereComponent.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"

namespace
{
	TAutoConsoleVariable<float> CVarWater(TEXT("planet.Water"), -1.f,
		TEXT("Water on the ground and leaves, 0 parched to 1 waterlogged; -1 follows the weather."));
	TAutoConsoleVariable<float> CVarSnowExposure(TEXT("planet.SnowExposure"), 0.4f, TEXT("How far the exposure opens over a snowy country, in stops."));
	TAutoConsoleVariable<float> CVarSnowMeter(TEXT("planet.SnowMeter"), 0.9f, TEXT("Brightest the meter goes by over a snowy country (the map: 2.5)."));
	TAutoConsoleVariable<float> CVarShadeMeter(TEXT("planet.ShadeMeter"), -3.5f, TEXT("Darkest the meter goes by near the ground by day (the map, for space: -2)."));
	TAutoConsoleVariable<float> CVarNightMeter(TEXT("planet.NightMeter"), -3.5f, TEXT("Darkest the meter goes by near the ground at night: the eye gets used to the dark under the trees."));
	TAutoConsoleVariable<float> CVarNightCloud(TEXT("planet.NightCloud"), 1.2f, TEXT("How much less far the eye opens at night under a closed sky, in stops: wet grass turned white under the rain."));
	TAutoConsoleVariable<float> CVarNightSky(TEXT("planet.NightSky"), 0.22f, TEXT("Light the sky keeps in the dead of night, under the moon (1: a blue sky with stars in it)."));
	TAutoConsoleVariable<float> CVarSnowShade(TEXT("planet.SnowShade"), -1.f, TEXT("Darkest the meter goes by near the ground by day where snow lies: it lights the undergrowth from below."));
	TAutoConsoleVariable<float> CVarSnowCover(TEXT("planet.SnowCover"), -1.f, TEXT("Settled snow, 0 to 1; -1 follows the weather."));
	TAutoConsoleVariable<float> CVarRelief(TEXT("planet.Relief"), 1.f, TEXT("Relief traced in the ground texture near the camera, 0 none to 1 full."), ECVF_Scalability);
	// The cloud material of the map was tuned for a 180 m layer; these fit a planet of 100 km or more.
	TAutoConsoleVariable<float> CVarCloudScale(TEXT("planet.CloudScale"), 128.f, TEXT("Size of the cloud pattern (Layout_CloudGlobalScale; the engine's Earth: 256)."));
	TAutoConsoleVariable<float> CVarCloudDensity(TEXT("planet.CloudDensity"), 0.02f, TEXT("Density of the clouds (Cloud_GlobalDensity; the engine's Earth: 0.008)."));
	TAutoConsoleVariable<FString> CVarCloudType(TEXT("planet.CloudType"), TEXT("0.3,0.7,1,2"),
		TEXT("Cloud type of each channel of the cloud pattern, then the alpha (Layout_CloudType)."));

	/** Share of the sunlight an overcast sky takes away. */
	constexpr float Overcast = 0.55f;
	/** Fog density when it is at its thickest, and its colour in full daylight. */
	constexpr float ThickFog = 0.35f;
	const FLinearColor FogColour(0.3f, 0.34f, 0.4f);
	/** Cloud_GlobalCoverage of the cloud material under a fully overcast sky. */
	constexpr float ClosedCoverage = 0.45f;
}

FTransform PlanetClouds::Carry(const FTransform& Frame, const FTransform& Motion)
{
	return Motion.Inverse() * Frame;
}

FTransform PlanetClouds::Settle(const FTransform& Frame, const FVector& View, double Dt)
{
	constexpr double Seconds = 6.0;
	const FQuat Level = FQuat::FindBetweenNormals(Frame.GetRotation().GetUpVector(), FVector::UpVector);
	const FQuat Turned = FQuat::Slerp(FQuat::Identity, Level, 1.0 - FMath::Exp(-Dt / Seconds)) * Frame.GetRotation();
	return FTransform(Turned, Frame.TransformPosition(View) - Turned.RotateVector(View));
}

double PlanetFog::Reach(const FStand& Stand)
{
	// The layer halves every 17 m: from 50 m up little of it is left around the eye, at 90 m nothing to speak of.
	const double Out = FMath::SmoothStep(5000.0, 9000.0, Stand.Height);
	if (Out <= 0.0) return 0.0;
	const double Horizon = FMath::Sqrt(2.0 * Stand.Radius * Stand.Height);
	// From the farthest clouds inwards, so that nothing blinks on the way up.
	const double Far = FMath::Max(6.0e6, 2.0 * Horizon);
	return Far * FMath::Pow(1.2 * Horizon / Far, Out);
}

double PlanetFog::Share(const FStand& Stand)
{
	return 1.0 - FMath::SmoothStep(0.5 * Ceiling, Ceiling, Stand.Altitude);
}

FVector UPlanetSky::ToSun() const
{
	return Sun ? -Sun->GetForwardVector() : FVector::UpVector;
}

void UPlanetSky::FindSky()
{
	bSearched = true;
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
		if (!Light) continue;
		if (Light->IsUsedAsAtmosphereSunLight() && Light->GetAtmosphereSunLightIndex() == 0)
		{
			Sun = Light;
			SunIntensity = Light->Intensity;
		}
		else if (!Light->IsUsedAsAtmosphereSunLight() && !Light->CastShadows)
		{
			// Scatter the existing opposing light through the atmosphere. The live
			// skylight then captures moonlight for surfaces facing away from it.
			Light->SetAtmosphereSunLightIndex(1);
			Light->SetAtmosphereSunDiskColorScale(FLinearColor::Black);
			Light->SetAtmosphereSunLight(true);
			Moon = Light;
		}
	}
	for (TActorIterator<ASkyAtmosphere> It(GetWorld()); It; ++It) Vault = It->GetComponent();
	for (TActorIterator<AVolumetricCloud> It(GetWorld()); It; ++It)
	{
		UVolumetricCloudComponent* Layer = It->FindComponentByClass<UVolumetricCloudComponent>();
		if (Layer && Layer->GetMaterial())
		{
			// The same clouds, whose pattern stays with the planet when the world is brought back around the player.
			UMaterialInterface* Tied = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MI_PlanetClouds.MI_PlanetClouds"));
			Clouds = UMaterialInstanceDynamic::Create(Tied ? Tied : Layer->GetMaterial(), this);
			Clouds->GetScalarParameterValue(FName(TEXT("Cloud_GlobalCoverage")), ClearCoverage);
			Layer->SetMaterial(Clouds);
			break;
		}
	}
	Grade = NewObject<UPostProcessComponent>(GetOwner());
	Grade->SetupAttachment(GetOwner()->GetRootComponent());
	Grade->bUnbound = true;
	Grade->Priority = 5.f; // over the map's volume, under the underwater look
	Grade->BlendWeight = 0.f;
	Grade->Settings.bOverride_AutoExposureBias = true;
	Grade->Settings.AutoExposureBias = 0.3f; // the meter reads the pale sky: open up, or the undergrowth goes black
	Grade->Settings.bOverride_ColorSaturation = true;
	Grade->Settings.ColorSaturation = FVector4(0.82, 0.82, 0.85, 1.0);
	Grade->RegisterComponent();
	Meter = NewObject<UPostProcessComponent>(GetOwner());
	Meter->SetupAttachment(GetOwner()->GetRootComponent());
	Meter->bUnbound = true;
	Meter->Priority = 6.f; // over the grade: a bias replaces the one below, it does not add to it
	Meter->BlendWeight = 0.f;
	Meter->Settings.bOverride_AutoExposureBias = true;
	Meter->Settings.bOverride_AutoExposureMaxBrightness = true;
	Meter->Settings.bOverride_AutoExposureMinBrightness = true;
	Meter->RegisterComponent();
}

void UPlanetSky::CarryClouds(const FTransform& Motion)
{
	CloudFrame = PlanetClouds::Carry(CloudFrame, Motion);
	SendClouds();
}

void UPlanetSky::SendClouds()
{
	if (!Clouds) return;
	const FVector Home = CloudFrame.GetTranslation();
	const FQuat Back = CloudFrame.GetRotation().Inverse();
	Clouds->SetVectorParameterValue(TEXT("PlanetCloudsX"), FVector4(Back.GetAxisX(), Home.X));
	Clouds->SetVectorParameterValue(TEXT("PlanetCloudsY"), FVector4(Back.GetAxisY(), Home.Y));
	Clouds->SetVectorParameterValue(TEXT("PlanetCloudsZ"), FVector4(Back.GetAxisZ(), Home.Z));
}

void UPlanetSky::Apply(const PlanetWeather::FState& Target, double FloorZ, const PlanetFog::FStand& Stand, bool bNearGround, float Dt)
{
	const float Blend = FMath::Clamp(Dt / 3.f, 0.f, 1.f);
	Current.Cloud = FMath::Lerp(Current.Cloud, Target.Cloud, Blend);
	Current.Rain = FMath::Lerp(Current.Rain, Target.Rain, Blend);
	Current.Snow = FMath::Lerp(Current.Snow, Target.Snow, Blend);
	Current.Fog = FMath::Lerp(Current.Fog, Target.Fog, Blend);
	Current.Storm = FMath::Lerp(Current.Storm, Target.Storm, Blend);

	Ground = FMath::Lerp(Ground, bNearGround ? 1.f : 0.f, Blend);

	if (!bSearched) FindSky();
	const float Closed = FMath::SmoothStep(0.45f, 1.f, Current.Cloud) * Ground;
	const float Night = Sun ? FMath::SmoothStep(0.0f, 0.18f, float(Sun->GetForwardVector().Z)) * Ground : 0.f;
	// Under a storm cloud the day turns grey and dark: ten kilometres of water stand between the land and the blue.
	const float Gloom = Current.Storm * Closed;
	NightPart = NightSky(CVarNightSky.GetValueOnGameThread(), Night);
	if (const FLinearColor Dim = NightPart * FMath::Lerp(FLinearColor::White, FLinearColor(0.40f, 0.36f, 0.32f), Gloom * (1.f - Night)); Vault && !Dim.Equals(Dimmed, 0.01f))
	{
		Dimmed = Dim;
		Vault->SetSkyLuminanceFactor(Dim);
	}
	Grade->BlendWeight = FMath::Max(Closed, Night);
	Grade->Settings.AutoExposureBias = FMath::Lerp(0.3f, 0.65f, Night);
	White = FMath::Lerp(White, FMath::Clamp(FMath::Max(WhiteGround, FMath::SmoothStep(0.4f, 0.8f, Soil.Snow)), 0.f, 1.f), Blend);
	SnowSeen = FMath::Lerp(SnowSeen, FMath::Clamp(FMath::Max3(WhiteGround, SnowShown(SnowInGround), Soil.Snow), 0.f, 1.f), Blend);
	// Not Ground, which goes by the altitude above the sea: a mountain wood would be left in the dark.
	Close = FMath::Lerp(Close, AtGround, Blend);
	const float Day = Close * (Sun ? 1.f - FMath::SmoothStep(0.0f, 0.18f, float(Sun->GetForwardVector().Z)) : 1.f);
	Meter->BlendWeight = Close > 0.01f ? 1.f : 0.f;
	// The undergrowth lies below the limit that keeps the night dark: by day, let the eye open further.
	Meter->Settings.AutoExposureMinBrightness = FMath::Lerp(FMath::Lerp(-2.f, CVarNightMeter.GetValueOnGameThread() + CVarNightCloud.GetValueOnGameThread() * Closed, Close), DarkestMeter(CVarShadeMeter.GetValueOnGameThread(),
		CVarSnowShade.GetValueOnGameThread(), SnowSeen), Day);
	// The eye opens in the gloom, but not all the way: a storm must look dark.
	Meter->Settings.AutoExposureBias = -0.8f * Gloom * Day + Grade->BlendWeight * Grade->Settings.AutoExposureBias + CVarSnowExposure.GetValueOnGameThread() * White * Day;
	// Snow that fills the picture would close the meter down: there is a limit to what it goes by.
	Meter->Settings.AutoExposureMaxBrightness = FMath::Lerp(2.5f, CVarSnowMeter.GetValueOnGameThread(), White * Day);
	// Preserve the map's exposure in daylight, even under cloud cover.
	Grade->Settings.bOverride_LocalExposureShadowContrastScale = Night > 0.f;
	Grade->Settings.LocalExposureShadowContrastScale = FMath::Lerp(0.65f, 0.53f, Night);
	if (Clouds)
	{
		FVector Eye = FVector::ZeroVector;
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) Eye = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Eye;
		CloudFrame = PlanetClouds::Settle(CloudFrame, Eye, Dt);
		SendClouds();
		const FString Look = FString::Printf(TEXT("%g|%g|%s"), CVarCloudScale.GetValueOnGameThread(), CVarCloudDensity.GetValueOnGameThread(),
			*CVarCloudType.GetValueOnGameThread());
		if (Look != CloudLook)
		{
			CloudLook = Look;
			Clouds->SetScalarParameterValue(TEXT("Layout_CloudGlobalScale"), CVarCloudScale.GetValueOnGameThread());
			Clouds->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"), CVarCloudDensity.GetValueOnGameThread());
			TArray<FString> Parts;
			CVarCloudType.GetValueOnGameThread().ParseIntoArray(Parts, TEXT(","));
			if (Parts.Num() == 4)
			{
				Clouds->SetVectorParameterValue(TEXT("Layout_CloudType"), FLinearColor(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]),
					FCString::Atof(*Parts[2]), FCString::Atof(*Parts[3])));
			}
		}
		Clouds->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"), FMath::Lerp(ClearCoverage, ClosedCoverage, Closed) + 0.25f * Gloom);
		Clouds->SetScalarParameterValue(TEXT("StormClouds"), Current.Rain * Ground);
	}
	Daylight = 1.f;
	if (Sun)
	{
		Sun->SetIntensity(SunIntensity * SunShare * (1.f - Overcast * Closed) * (1.f - 0.6f * Gloom));
		// Seen through the world a set sun still reddened the slopes that face it. The sky goes on being lit by it.
		const float Direct = SunShareAt(-float(Sun->GetForwardVector().Z), Stand.Height, Stand.Radius);
		if (!FMath::IsNearlyEqual(Direct, Sun->DiffuseScale, 0.01f))
		{
			Sun->SetDiffuseScale(Direct);
			Sun->SetSpecularScale(Direct);
		}
		// One light at a time casts shadows. Without any, the moon shone through heads and set the hair aglow.
		if (Moon)
		{
			const float Up = -float(Moon->GetForwardVector().Z);
			// Its intensity belongs to the caves and to the worlds without air (PlanetSitesView, PlanetSystemView).
			// The clouds that dim the sun dim it as well: a full moon frosted the wet grass under the rain.
			if (const float Part = MoonShare(Up) * (1.f - 0.92f * Closed); !FMath::IsNearlyEqual(Part, Moon->DiffuseScale, 0.01f))
			{
				Moon->SetDiffuseScale(Part);
				Moon->SetSpecularScale(Part);
			}
			if (const bool bCasts = Up > 0.f && Direct < 0.02f; bCasts != bool(Moon->CastShadows)) Moon->SetCastShadows(bCasts);
		}
		Daylight = FMath::Clamp(0.2f - 4.f * float(Sun->GetForwardVector().Z), 0.03f, 1.f);
	}

	const float Density = bNearGround ? Current.Fog * ThickFog * float(PlanetFog::Share(Stand)) * FogShare : 0.f;
	if (!Fog)
	{
		if (Density < 0.002f) return;
		Fog = NewObject<UExponentialHeightFogComponent>(GetOwner());
		Fog->SetUsingAbsoluteLocation(true);
		Fog->SetFogHeightFalloff(0.6f);
		Fog->RegisterComponent();
	}
	Fog->SetVisibility(Density >= 0.002f);
	Fog->SetFogDensity(Density);
	// The engine's default is black, which leaves the fog all but invisible under this atmosphere.
	Fog->SetFogInscatteringColor(FogColour * (Daylight * (1.f - 0.4f * Closed) * (1.f - 0.45f * Gloom)));
	Fog->SetFogCutoffDistance(float(PlanetFog::Reach(Stand)));
	Fog->SetWorldLocation(FVector(0.0, 0.0, FloorZ));
	Fog->SetStartDistance(FogStart);
}

float UPlanetSky::ForcedWater() { return CVarWater.GetValueOnGameThread(); }
float UPlanetSky::ForcedSnow() { return CVarSnowCover.GetValueOnGameThread(); }

double UPlanetSky::SunUp(const FVector& Up) const
{
	return Sun ? -FVector::DotProduct(Sun->GetForwardVector(), Up) : 0.0;
}

void UPlanetSky::Weather(double TemperatureC, float WindCmS, float Dt)
{
	PlanetWetness::FExposure Out;
	Out.Rain = Current.Rain;
	Out.Snow = Current.Snow;
	Out.TemperatureC = TemperatureC;
	Out.Sun = Daylight * (1.f - Current.Cloud);
	Out.WindCmS = WindCmS;
	Last = Out;
	Soil = PlanetWetness::Step(Soil, PlanetWetness::EMatter::Ground, Out, Dt);
	Leaves = PlanetWetness::Step(Leaves, PlanetWetness::EMatter::Foliage, Out, Dt);

	if (!Surfaces)
	{
		Surfaces = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MPC_PlanetWind.MPC_PlanetWind"));
		if (!Surfaces) return;
	}
	// The materials add the weather to what each place holds by itself: only the surplus over plain dry is sent.
	auto Added = [](float Water) { return FMath::Max(0.f, Water - 0.1f); };
	const float Snow = CVarSnowCover.GetValueOnGameThread();
	auto Send = [this](const TCHAR* Name, float Value) { UKismetMaterialLibrary::SetScalarParameterValue(this, Surfaces, Name, Value); };
	Send(TEXT("GroundSoak"), Added(Soil.Water));
	Send(TEXT("FoliageSoak"), Added(Leaves.Water));
	Send(TEXT("SnowCover"), Snow >= 0.f ? Snow : Soil.Snow);
	Send(TEXT("WaterForced"), CVarWater.GetValueOnGameThread());
	Send(TEXT("GroundRelief"), FMath::Clamp(CVarRelief.GetValueOnGameThread(), 0.f, 1.f));
}
