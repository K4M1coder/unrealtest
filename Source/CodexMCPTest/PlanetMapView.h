#pragma once

#include "CoreMinimal.h"
#include "PlanetMap.h"

class APlayerController;
class AProceduralPlanet;
class SPlanetMap;

/** The map on the screen (R144, docs/specs/carte.md): moved, brought closer, and a click on it leaves a mark that shows in the world. */
class FPlanetMapView
{
public:
	/** Here and Way: the player and where they look, planet space. OnMark: the place chosen, unset when it is taken off. */
	void Open(APlayerController* PC, AProceduralPlanet& Planet, const FVector& Here, const FVector& Way, const TArray<PlanetMap::FPoint>& Points,
		const TOptional<PlanetMap::FPoint>& Mark, TFunction<void(const TOptional<PlanetMap::FPoint>&)> OnMark);
	void Close();
	bool IsOpen() const { return Root.IsValid(); }
	/** Width shown, km; the view is kept from one opening to the next. For scripts too. */
	void Show(double WidthKm);

private:
	TWeakObjectPtr<APlayerController> Player;
	TSharedPtr<SPlanetMap> Root;
	double Width = 600000.0;
};
