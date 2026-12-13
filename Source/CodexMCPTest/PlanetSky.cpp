#include "PlanetSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Share of the sunlight an overcast sky takes away. */
	constexpr float Overcast = 0.65f;
	/** Fog density when it is at its thickest, and its colour in full daylight. */
	constexpr float ThickFog = 0.35f;
	const FLinearColor FogColour(0.3f, 0.34f, 0.4f);
	/** Cloud_GlobalCoverage of the cloud material under a fully overcast sky. */
	constexpr float ClosedCoverage = 0.45f;
}

void UPlanetSky::FindSky()
{
	bSearched = true;
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
		if (Light && Light->IsUsedAsAtmosphereSunLight())
		{
			Sun = Light;
			SunIntensity = Light->Intensity;
			break;
		}
	}
	for (TActorIterator<AVolumetricCloud> It(GetWorld()); It; ++It)
	{
		UVolumetricCloudComponent* Layer = It->FindComponentByClass<UVolumetricCloudComponent>();
		if (Layer && Layer->GetMaterial())
		{
			Clouds = UMaterialInstanceDynamic::Create(Layer->GetMaterial(), this);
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
	Grade->Settings.AutoExposureBias = -0.7f; // or the eye adapts and the dull day looks sunny again
	Grade->Settings.bOverride_ColorSaturation = true;
	Grade->Settings.ColorSaturation = FVector4(0.7, 0.7, 0.72, 1.0);
	Grade->RegisterComponent();
}

void UPlanetSky::Apply(const PlanetWeather::FState& Target, double FloorZ, bool bNearGround, float Dt)
{
	const float Blend = FMath::Clamp(Dt / 3.f, 0.f, 1.f);
	Current.Cloud = FMath::Lerp(Current.Cloud, Target.Cloud, Blend);
	Current.Rain = FMath::Lerp(Current.Rain, Target.Rain, Blend);
	Current.Snow = FMath::Lerp(Current.Snow, Target.Snow, Blend);
	Current.Fog = FMath::Lerp(Current.Fog, Target.Fog, Blend);

	Ground = FMath::Lerp(Ground, bNearGround ? 1.f : 0.f, Blend);

	if (!bSearched) FindSky();
	const float Closed = FMath::SmoothStep(0.45f, 1.f, Current.Cloud) * Ground;
	Grade->BlendWeight = Closed;
	if (Clouds)
	{
		Clouds->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"), FMath::Lerp(ClearCoverage, ClosedCoverage, Closed));
		Clouds->SetScalarParameterValue(TEXT("StormClouds"), Current.Rain * Ground);
	}
	float Daylight = 1.f;
	if (Sun)
	{
		Sun->SetIntensity(SunIntensity * (1.f - Overcast * Closed));
		Daylight = FMath::Clamp(0.2f - 4.f * float(Sun->GetForwardVector().Z), 0.03f, 1.f);
	}

	const float Density = bNearGround ? Current.Fog * ThickFog : 0.f;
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
	Fog->SetFogInscatteringColor(FogColour * (Daylight * (1.f - 0.4f * Closed)));
	Fog->SetWorldLocation(FVector(0.0, 0.0, FloorZ));
}
