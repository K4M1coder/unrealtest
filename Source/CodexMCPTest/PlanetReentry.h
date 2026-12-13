#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Components/ActorComponent.h"
#include "PlanetReentry.generated.h"

/** The trail of fire behind whatever dives fast through thick enough air: a person as well as a craft. */
UCLASS()
class CODEXMCPTEST_API UPlanetReentry : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetReentry();

	/** Friction heating shown, 0 none to 1 ablaze, from the speed (cm/s) and the altitude above the sea (cm). */
	static float Glow(double Speed, double Altitude);

	/** Adds the component to Actor if it does not carry it yet. */
	static void Watch(AActor* Actor, class AProceduralPlanet* Planet);

	virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

private:
	UPROPERTY()
	TObjectPtr<class AProceduralPlanet> Planet;

	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Flames;
};

/** Keeps a falling person in the picture: the camera's lag, fine on foot, loses them in a dive. */
UCLASS()
class CODEXMCPTEST_API UPlanetDiveCamera : public UCameraModifier
{
	GENERATED_BODY()

public:
	virtual bool ModifyCamera(float Dt, struct FMinimalViewInfo& View) override;
};
