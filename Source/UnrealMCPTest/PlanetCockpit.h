#pragma once

#include "CoreMinimal.h"

/** Rules of the ship's cockpit: buttons, hologram, map (docs/specs/cockpit.md). Pure; cm in the cabin, metres outside. */
namespace PlanetCockpit
{
	enum class EButton : uint8 { Flight, Course, Lights, Holo, Range, Exit, Count };
	constexpr int32 Buttons = int32(EButton::Count);

	struct FButton
	{
		const TCHAR* Label = nullptr;
		/** Middle of its face, from the pivot of the ship. */
		FVector Place = FVector::ZeroVector;
	};
	UNREALMCPTEST_API const FButton& Button(int32 Index);
	/** Tilt of the panel, degrees, and the way its face looks. */
	constexpr double Slope = 25.0;
	UNREALMCPTEST_API FVector Face();

	/** The button under the eye, within so many degrees; INDEX_NONE: none. Eye and Look in the frame of the ship. */
	UNREALMCPTEST_API int32 Aimed(const FVector& Eye, const FVector& Look, double Degrees = 4.0);

	/** Seconds a press lasts, the hand's way there and back included. */
	constexpr double PressTime = 0.55;
	/** How far the button is in, 0..1, so long after the press. */
	UNREALMCPTEST_API double Pushed(double Seconds);
	/** How far the hand is on its way to it, 0..1. */
	UNREALMCPTEST_API double Reached(double Seconds);
	/** 0 left, 1 right: the hand on that side. */
	UNREALMCPTEST_API int32 HandFor(int32 Index);

	/** Middle of the hologram, from the pivot of the ship, and the radius of its disc. */
	const FVector Centre(82.0, 0.0, 114.0);
	constexpr double Disc = 14.0;

	/** The smallest of 1, 2, 5 x 10^k that is no less. */
	UNREALMCPTEST_API double Nice(double Value);
	/** Metres from the middle of the map to its edge: what is under and what is coming. Now: the one shown, kept while it fits. */
	UNREALMCPTEST_API double Range(double Now, double HeightM, double SpeedMs, int32 Step);
	/** How much taller the relief is drawn than it is: 1, 2 or 5. Span: metres from its lowest to its highest. */
	UNREALMCPTEST_API double Relief(double RangeM, double SpanM);
	/** Share of the disc for something this far, in logarithm; Near is at a tenth. */
	UNREALMCPTEST_API double LogDisc(double Distance, double Near, double Far);
	/** Where it will be after Seconds at this speed and this turn, metres, X ahead, Y to the right. */
	UNREALMCPTEST_API FVector Ahead(const FVector& VelocityMs, double YawRate, double Seconds);
	/** "350 m", "12 km", "384 000 km", "1,2 M km". */
	UNREALMCPTEST_API FString Distance(double Metres);
}
