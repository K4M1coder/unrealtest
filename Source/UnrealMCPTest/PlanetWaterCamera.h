#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "PlanetWaterCamera.generated.h"

/**
 * Keeps the eye clear of the surface of the water. Within a hand of it the picture is neither one nor the other: the
 * near plane cuts the swell open and the bed shows as if the sea were dry.
 */
namespace PlanetWaterCamera
{
	/** The closest the eye comes to the surface, cm, and how far it must go past before it changes side. */
	inline constexpr double Clear = 35.0;
	inline constexpr double Through = 45.0;

	/** Height the eye takes above the surface for the height it would have; remembers the side it is on. */
	UNREALMCPTEST_API double Hold(double Height, bool& bUnder);
}

UCLASS()
class UNREALMCPTEST_API UPlanetWaterCamera : public UCameraModifier
{
	GENERATED_BODY()

public:
	virtual bool ModifyCamera(float Dt, struct FMinimalViewInfo& View) override;

private:
	TWeakObjectPtr<class AProceduralPlanet> Planet;
	bool bUnder = false;
	/** Last push, cm: the change of side is eased over a few frames. */
	double Push = 0.0;
};
