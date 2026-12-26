#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetWeather.h"
#include "PlanetWetness.h"
#include "PlanetSky.generated.h"

/**
 * The frame of the clouds: world place to place in their pattern. The world is turned and brought back around the player; the
 * clouds are carried along without a jump, then set level again little by little about the viewer.
 */
namespace PlanetClouds
{
	/** Motion: what the world has just done. */
	UNREALMCPTEST_API FTransform Carry(const FTransform& Frame, const FTransform& Motion);
	UNREALMCPTEST_API FTransform Settle(const FTransform& Frame, const FVector& View, double Dt);
}

/** The fog of the engine lies on a flat world: these fit it to a round one. */
namespace PlanetFog
{
	/** Where the viewer stands, cm: height above the ground below, altitude above the sea, radius of the planet. */
	struct FStand
	{
		double Height = 0.0, Altitude = 0.0, Radius = 1.0e7;
	};
	/**
	 * Distance past which nothing is fogged, 0 for none. Above the layer the flat fog fills the sky from the true horizon
	 * up to the level of the eye, a grey band with a straight edge: it has to stop where the ground curves away.
	 */
	UNREALMCPTEST_API double Reach(const FStand& Stand);
	/** What is left of the fog, 1 to 0, before the altitude where it is given up. */
	UNREALMCPTEST_API double Share(const FStand& Stand);
	/** Altitude above which a flat fog would cut through the round planet, cm. */
	inline constexpr double Ceiling = 30000.0;
}

/**
 * Shows the weather in the sky: the clouds close over, the sun dims, the picture greys and a height fog
 * settles on the ground around the viewer.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetSky : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * Moves the sky towards Target over a few seconds. FloorZ is the world height of the ground below the
	 * viewer; bNearGround is false high up, where a flat fog would cut through the round planet.
	 */
	void Apply(const PlanetWeather::FState& Target, double FloorZ, const PlanetFog::FStand& Stand, bool bNearGround, float Dt);

	/**
	 * Lets the rain, the snow and the drying act on the ground and the leaves around the viewer, and sends
	 * the result to the materials. Call after Apply.
	 */
	void Weather(double TemperatureC, float WindCmS, float Dt);

	/** Sun light reaching the ground now, in the sun's own unit: what lights anything that has no shading. */
	float Illuminance() const { return SunIntensity * Daylight; }
	/** Towards the sun. */
	FVector ToSun() const;

	/** The world has just been turned or brought back: the clouds go with it, in this very frame. */
	void CarryClouds(const FTransform& Motion);

	/** Light of the star here over that of home (PlanetSystemView), and whether there is any air to fog. */
	float SunShare = 1.f;
	/** How much of the ground around is white, 0 to 1 (the snow the weather laid is added to it). */
	float WhiteGround = 0.f;
	/** Snow in the ground material where the viewer stands, 0 to 1: a snowy wood is no snowy country, yet it is no dark undergrowth (T262). */
	float SnowInGround = 0.f;
	/** How white that ground looks: it stays bare below a third of snow (FPlanetShape::GroundLook), and a wood without a flake holds 0.2. */
	static float SnowShown(float Weight) { return FMath::SmoothStep(0.35f, 0.65f, Weight); }
	/** Direct light of the moon, 0 to 1, by the sine of its height: it comes up from nothing, so that its shadows start with it (T264).
	 *  Under the horizon the map uses it as a weak light from below, which goes out on its way there. */
	static float MoonShare(float SinUp) { return FMath::SmoothStep(0.f, 0.17f, FMath::Abs(SinUp)); }
	/** Direct light of the sun, 0 to 1: gone two degrees under the horizon of an eye Height cm over a world of this Radius. */
	static float SunShareAt(float SinUp, double Height, double Radius)
	{
		const float Dip = float(FMath::Sqrt(2.0 * FMath::Max(0.0, Height) / FMath::Max(1.0, Radius)));
		return FMath::SmoothStep(-0.035f, -0.01f, SinUp + FMath::Min(1.f, Dip));
	}
	/** Share of the sky's light kept at night: lit by the moon it is the blue of day, which the eye does not see in the dark (T264). */
	static FLinearColor NightSky(float Kept, float Night) { return FMath::Lerp(FLinearColor::White, FLinearColor(Kept, Kept * 0.85f, Kept * 0.65f), FMath::Clamp(Night, 0.f, 1.f)); }
	/** What the ambient light is multiplied by when the sky was dimmed so (NightSky): the eye wants a dark sky, but the ground under
	 *  the trees has no other light than the sky's (T264). */
	static float AmbientGain(const FLinearColor& Kept) { return 1.f / FMath::Clamp(Kept.GetLuminance(), 0.1f, 1.f); }
	float GetAmbientGain() const { return AmbientGain(NightPart); }
	/** Darkest the meter goes by near the ground by day: Shade under bare trees, Snow where the ground is white. A tenth of snow already
	 *  whitens half the ground. */
	static float DarkestMeter(float Shade, float Snow, float Whiteness) { return FMath::Lerp(Shade, FMath::Max(Shade, Snow), FMath::SmoothStep(0.f, 0.12f, Whiteness)); }
	/** 1 with the ground at hand and the eye in the air, whatever the altitude; 0 high above it or under water. */
	float AtGround = 0.f;
	/** Where the mist begins, cm from the viewer: none of it in a cave (PlanetUnderground). */
	float FogStart = 0.f;
	/** Share of the mist left where the viewer is: wet rock reflects it with no regard for the walls, so it goes out in the depths. */
	float FogShare = 1.f;

	const PlanetWetness::FSurface& GroundSurface() const { return Soil; }
	/** What the last Weather call put the surfaces through. */
	const PlanetWetness::FExposure& Air() const { return Last; }
	/** Console overrides (planet.Water, planet.SnowCover); negative when off. */
	static float ForcedWater();
	static float ForcedSnow();
	/** Sine of the sun's elevation above the horizon of Up. */
	double SunUp(const FVector& Up) const;

	const PlanetWeather::FState& Shown() const { return Current; }

private:
	void FindSky();
	void SendClouds();

	/** World place to place in the cloud pattern (PlanetClouds). */
	FTransform CloudFrame = FTransform::Identity;

	PlanetWeather::FState Current;
	PlanetWetness::FSurface Soil, Leaves;
	PlanetWetness::FExposure Last;
	float Daylight = 1.f;
	float SunIntensity = 0.f;
	float ClearCoverage = 0.f;
	/** 1 near the ground, 0 high up: the local weather must not repaint the whole planet seen from orbit. */
	float Ground = 0.f;
	bool bSearched = false;

	UPROPERTY()
	TObjectPtr<class UDirectionalLightComponent> Sun;

	/** Shines across from the sun: the full moon of every night. */
	UPROPERTY()
	TObjectPtr<class UDirectionalLightComponent> Moon;

	UPROPERTY()
	TObjectPtr<class USkyAtmosphereComponent> Vault;

	UPROPERTY()
	TObjectPtr<class UExponentialHeightFogComponent> Fog;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Clouds;
	/** The cloud settings last sent to the material (planet.Cloud* variables). */
	FString CloudLook;

	UPROPERTY()
	TObjectPtr<class UPostProcessComponent> Grade;
	/** Limits of the light meter near the ground, by day: open up on snow, which it turns grey, and under the trees. */
	UPROPERTY()
	TObjectPtr<class UPostProcessComponent> Meter;
	float White = 0.f;
	float SnowSeen = 0.f;
	/** The night's share of it, the only one the ambient light makes up for: under a storm the land darkens too. */
	FLinearColor NightPart = FLinearColor::White;
	/** What the sky was last multiplied by (NightSky): sent again only when it changes. */
	FLinearColor Dimmed = FLinearColor::White;
	float Close = 0.f;

	UPROPERTY()
	TObjectPtr<class UMaterialParameterCollection> Surfaces;
};
