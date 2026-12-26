#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/** The map of the world (R144): what is drawn, where, and what is shown on it. Pure: no engine object, safe on worker threads. */
namespace PlanetMap
{
	/** Seen from above, north up, distances from the middle true: Width across the picture, cm on the ground. */
	struct UNREALMCPTEST_API FView
	{
		FVector Centre = FVector::ForwardVector;   // planet-space direction
		double Width = 400000.0, Radius = 1.0e7;
		/** X to the right, Y down, shares of the width from the middle of the picture. False beyond the far side of the planet. */
		bool Place(const FVector2D& At, FVector& Dir) const;
		FVector2D Find(const FVector& Dir) const;
		/** Moves by a share of the picture. */
		void Pan(const FVector2D& By);
		/** Closer (below 1) or further, the place under At staying there. */
		void Zoom(double By, const FVector2D& At);
		/** The whole planet at most, 200 m at least. */
		double Most() const { return Radius * UE_DOUBLE_TWO_PI; }
		static constexpr double Least = 20000.0;
	private:
		void Axes(FVector& East, FVector& South) const;
	};

	/** The picture, Side x Side, row by row: water by its depth, land by what grows there, lit from the north-west, contour lines. */
	UNREALMCPTEST_API TArray<FColor> Paint(const FPlanetShape& Shape, const FView& View, int32 Side, const TFunctionRef<bool()>& Stopped);
	/** Metres between two contour lines, for a picture this wide, cm. */
	UNREALMCPTEST_API double Contour(double Width);
	/** A round length for the scale bar, at most a quarter of the width, m. */
	UNREALMCPTEST_API double Bar(double Width);
	UNREALMCPTEST_API FString Distance(double Metres);
	/** Angle to turn right from north to look along Way, degrees, planet space. */
	UNREALMCPTEST_API double Heading(const FVector& Dir, const FVector& Way);

	enum class EPoint : uint8 { Start, Vehicle, Fire, Camp, Dock, Strip, Ruins, Cave, Fall, Volcano, Count };
	struct FPoint
	{
		EPoint Kind = EPoint::Camp;
		FVector Dir = FVector::ForwardVector;
		FString Name;
	};
	UNREALMCPTEST_API const TCHAR* NameOf(EPoint Kind);
	/** Which points are worth a sign at this width: all of them close by, only the great ones from afar. */
	UNREALMCPTEST_API bool Shows(EPoint Kind, double Width);
}
