#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PlanetWeather.h"
#include "PlanetHighClouds.generated.h"

/** The three storeys of clouds (docs/specs/nuages.md): heights and amounts. Pure. */
namespace PlanetClouds
{
	/** Heights above the sea, km. The two storeys above the low clouds are given by their middle. */
	struct FStoreys
	{
		double LowBase = 0.6, LowTop = 1.3, Middle = 1.5, High = 1.8;
	};
	/** All of them lie under the place where space begins, so that one flies through each on the way up. */
	UNREALMCPTEST_API FStoreys StoreysUnder(double SpaceStartKm, double BaseKm, double TopKm);

	/** The layer the engine draws holds the three: where each stands in it, 0 its bottom, 1 its top (T287). */
	struct FLayer
	{
		/** Thickness of the whole, km, and share of it that is the low clouds'. */
		double Height = 1.0, Low = 1.0;
		/** Bottom and thickness, as shares of the layer. */
		FVector2D Middle = FVector2D::ZeroVector, High = FVector2D::ZeroVector;
	};
	UNREALMCPTEST_API FLayer LayerFor(const FStoreys& Storeys);
	/** The map of the whole face covers this angle from its middle, radians, and is drawn anew when the viewer has gone MapDrift from there. */
	constexpr double GlobeAngle = 2.18, MapDrift = 0.1;
	/** How far from the point under the viewer a cloud can still be seen over the edge of the planet, radians. */
	UNREALMCPTEST_API double SeenAngle(double EyeKm, double RadiusKm, const FStoreys& Storeys);

	/** Samples along a ray of the cloud layer, at least: near them and over them the grain would show; on the ground, among the trees, it does not. */
	UNREALMCPTEST_API int32 SamplesAt(double EyeKm, const FStoreys& Storeys);

	/** Share of the sky each of the two covers, 0 to 1. */
	struct FSheets
	{
		float Middle = 0.45f, High = 0.5f;
	};
	/** A clear sky keeps some cirrus; the middle storey thickens ahead of the rain. */
	UNREALMCPTEST_API FSheets SheetsFor(const PlanetWeather::FState& Weather);
	/** How much of their shadow they lay on the ground: the sky already dims the sun when it closes, from orbit none is left. */
	UNREALMCPTEST_API float ShadowShare(float Cloud, double EyeKm);
	/** How much of the local weather shows, from the height of the eye: from space the planet wears its everyday clouds. */
	UNREALMCPTEST_API double LocalShare(double EyeKm, const FStoreys& Storeys);
}

/**
 * The middle and high clouds: volumes in the engine's cloud layer, at every distance and from every height (R156: no flat cloud).
 * This draws the maps that say where they are, and their shadow. All in the frame of the planet: nothing has to be done when the
 * world is brought back around the player.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetHighClouds : public USceneComponent
{
	GENERATED_BODY()

public:
	/** New world, or new heights. bShown: this world has clouds. */
	void Fit(double Radius, const PlanetClouds::FStoreys& InStoreys, bool bShown);
	/** Eye: planet space, cm. */
	void Follow(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt);

private:
	/** Lays their shadow on the sun, or takes it away. */
	void Shade(float Share);
	/** Draws where they are around Zenith and over the whole face of the planet, when what was drawn no longer serves. */
	void Chart(const FVector& Zenith, const PlanetClouds::FSheets& Cover, const PlanetClouds::FSheets& Usual);

	/** Tells the engine's cloud layer where they stand in it. */
	void Fill(const FVector& Eye);

	PlanetClouds::FStoreys Storeys;
	PlanetClouds::FSheets Now;
	double SeaRadius = 1.0e7;
	bool bSettled = false;
	bool bCast = false;

	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Shadow;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Map;
	/** 0 around the viewer, 1 the whole face. */
	UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> Drawn[2];
	FVector Anchor[2] = { FVector::ZeroVector, FVector::ZeroVector };
	PlanetClouds::FSheets Charted[2];
	double ChartedAt[2] = { -1.0e9, -1.0e9 };
	TWeakObjectPtr<class UDirectionalLightComponent> Sun;
	TWeakObjectPtr<class UVolumetricCloudComponent> Layer;
	/** Height last asked of the layer, km. */
	double LayerKm = 0.0;
};
