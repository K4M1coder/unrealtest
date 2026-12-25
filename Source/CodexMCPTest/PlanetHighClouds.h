#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PlanetWeather.h"
#include "PlanetHighClouds.generated.h"

/** The three storeys of clouds (docs/specs/nuages.md): heights and amounts. Pure. */
namespace PlanetClouds
{
	/** Heights above the sea, km. The low clouds have a thickness, the two sheets above have none to speak of. */
	struct FStoreys
	{
		double LowBase = 0.6, LowTop = 1.3, Middle = 1.5, High = 1.8;
	};
	/** All of them lie under the place where space begins, so that one flies through each on the way up. */
	CODEXMCPTEST_API FStoreys StoreysUnder(double SpaceStartKm, double BaseKm, double TopKm);

	/** The layer the engine draws holds the three: where each stands in it, 0 its bottom, 1 its top (T287). */
	struct FLayer
	{
		/** Thickness of the whole, km, and share of it that is the low clouds'. */
		double Height = 1.0, Low = 1.0;
		/** Bottom and thickness, as shares of the layer. */
		FVector2D Middle = FVector2D::ZeroVector, High = FVector2D::ZeroVector;
	};
	CODEXMCPTEST_API FLayer LayerFor(const FStoreys& Storeys);
	/** Around the viewer the clouds above have a body, farther on they are sheets; from high up, sheets alone. cm, and share. */
	constexpr double VolumeReach = 1.5e6;
	CODEXMCPTEST_API double VolumeShare(double EyeKm, const FStoreys& Storeys);

	/** Share of the sky each sheet covers, 0 to 1. */
	struct FSheets
	{
		float Middle = 0.45f, High = 0.5f;
	};
	/** A clear sky keeps some cirrus; the middle sheet thickens ahead of the rain. */
	CODEXMCPTEST_API FSheets SheetsFor(const PlanetWeather::FState& Weather);
	/** How much of their shadow the sheets lay on the ground: the sky already dims the sun when it closes, from orbit none is left. */
	CODEXMCPTEST_API float ShadowShare(float Cloud, double EyeKm);
	/** How much of the local weather shows, from the height of the eye: from space the planet wears its everyday clouds. */
	CODEXMCPTEST_API double LocalShare(double EyeKm, const FStoreys& Storeys);
}

/**
 * The middle and high clouds: two spheres around the planet drawn by M_PlanetHighClouds. They turn with the planet, so nothing
 * has to be done when the world is brought back around the player.
 */
UCLASS()
class CODEXMCPTEST_API UPlanetHighClouds : public USceneComponent
{
	GENERATED_BODY()

public:
	/** New world, or new heights. bShown: this world has clouds. */
	void Fit(double Radius, const PlanetClouds::FStoreys& InStoreys, bool bShown);
	/** Eye: planet space, cm. */
	void Follow(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt);

private:
	void Lay();
	/** Lays the shadow of the sheets on the sun, or takes it away. */
	void Shade(float Share);
	/** Draws the sheets as seen from the ground around Zenith, when what was drawn no longer serves. */
	void Chart(const FVector& Zenith, const PlanetClouds::FSheets& Cover);

	/** Tells the engine's cloud layer where the clouds above are. */
	void Fill(const FVector& Zenith, double EyeKm);

	PlanetClouds::FStoreys Storeys;
	PlanetClouds::FSheets Now;
	double SeaRadius = 1.0e7;
	int32 Above = -1;   // whether the eye is over the middle sheet, -1: not known yet
	bool bSettled = false;
	bool bCast = false;

	/** 0 the middle sheet, 1 the high one. */
	UPROPERTY(Transient) TArray<TObjectPtr<class UProceduralMeshComponent>> Sheets;
	UPROPERTY(Transient) TArray<TObjectPtr<class UMaterialInstanceDynamic>> Looks;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Shadow;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Map;
	UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> Drawn;
	FVector Anchor = FVector::ZeroVector;
	PlanetClouds::FSheets Charted;
	double ChartedAt = -1.0e9;
	TWeakObjectPtr<class UDirectionalLightComponent> Sun;
	TWeakObjectPtr<class UVolumetricCloudComponent> Layer;
	/** Height last asked of the layer, km. */
	double LayerKm = 0.0;
	float Volume = 0.f;
};
