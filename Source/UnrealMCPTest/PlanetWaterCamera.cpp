#include "PlanetWaterCamera.h"

#include "Camera/CameraTypes.h"
#include "EngineUtils.h"
#include "ProceduralPlanet.h"

double PlanetWaterCamera::Hold(double Height, bool& bUnder)
{
	if (Height > Through) bUnder = false;
	else if (Height < -Through) bUnder = true;
	return bUnder ? FMath::Min(Height, -Clear) : FMath::Max(Height, Clear);
}

bool UPlanetWaterCamera::ModifyCamera(float Dt, FMinimalViewInfo& View)
{
	Super::ModifyCamera(Dt, View);
	if (!Planet.IsValid())
	{
		TActorIterator<AProceduralPlanet> It(GetWorld());
		if (!It) return false;
		Planet = *It;
	}
	const AProceduralPlanet& P = *Planet;
	// Only over water deep enough to hold the eye on either side.
	const double Level = P.WaterLevelAt(View.Location);
	const double Altitude = P.AltitudeAt(View.Location);
	double Wanted = 0.0;
	if (FMath::Abs(Altitude - Level) < 1500.0 && P.GroundAt(View.Location) < Level - 60.0)
	{
		const double Height = Altitude - P.SeaHeightAt(View.Location);
		Wanted = PlanetWaterCamera::Hold(Height, bUnder) - Height;
	}
	else
	{
		bUnder = false;
	}
	Push = Wanted == 0.0 ? FMath::FInterpTo(Push, 0.0, double(Dt), 12.0) : Wanted;
	if (FMath::Abs(Push) > 0.1) View.Location += P.UpAt(View.Location) * Push;
	return false;
}
