#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetWeather.h"
#include "PlanetSky.generated.h"

/**
 * Shows the weather in the sky: the clouds close over, the sun dims, the picture greys and a height fog
 * settles on the ground around the viewer.
 */
UCLASS()
class CODEXMCPTEST_API UPlanetSky : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * Moves the sky towards Target over a few seconds. FloorZ is the world height of the ground below the
	 * viewer; bNearGround is false high up, where a flat fog would cut through the round planet.
	 */
	void Apply(const PlanetWeather::FState& Target, double FloorZ, bool bNearGround, float Dt);

	const PlanetWeather::FState& Shown() const { return Current; }

private:
	void FindSky();

	PlanetWeather::FState Current;
	float SunIntensity = 0.f;
	float ClearCoverage = 0.f;
	/** 1 near the ground, 0 high up: the local weather must not repaint the whole planet seen from orbit. */
	float Ground = 0.f;
	bool bSearched = false;

	UPROPERTY()
	TObjectPtr<class UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<class UExponentialHeightFogComponent> Fog;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Clouds;

	UPROPERTY()
	TObjectPtr<class UPostProcessComponent> Grade;
};
