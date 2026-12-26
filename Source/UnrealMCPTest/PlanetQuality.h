#pragma once

#include "CoreMinimal.h"

/** The picture against the frame rate, chosen in the menu. Measured in forest at 1080p on the Arc Pro B60 (docs/PERF.md). */
namespace PlanetQuality
{
	enum class ELevel : uint8 { Fluid, Balanced, Best, Count };

	struct FSetting { const TCHAR* Name; const TCHAR* Values[int32(ELevel::Count)]; };
	UNREALMCPTEST_API TConstArrayView<FSetting> Settings();

	UNREALMCPTEST_API ELevel Clamped(int32 Level);
	UNREALMCPTEST_API const TCHAR* Name(ELevel Level);

	/** Sets the engine's switches; kept until the next call. -PlanetQuality=0..2 wins over the menu. */
	UNREALMCPTEST_API void Apply(ELevel Level);
	UNREALMCPTEST_API ELevel Current();

	/** Each line of Settings() may be picked apart from the others; Leaves is the line of what is decided plant by plant and hair by hair. */
	constexpr int32 Leaves = 100;
	UNREALMCPTEST_API void Pick(int32 Row, ELevel Level);
	UNREALMCPTEST_API ELevel Picked(int32 Row);
	/** The lowest level that asks the same of the engine on that line. */
	UNREALMCPTEST_API int32 Same(int32 Row, ELevel Level);
	/** Whether some line was picked away from the level. */
	UNREALMCPTEST_API bool IsMixed();
	/** Percent of the screen that is drawn, before the governor's share. */
	UNREALMCPTEST_API void SetResolution(double Percent);
	UNREALMCPTEST_API double Resolution();

	/** Waits for the screen before each picture (no tearing, never more frames than it shows), or draws as many as the machine can. */
	UNREALMCPTEST_API void SetVSync(bool bOn);
	/** The chosen level's screen percentage times Share (the governor's), applied when it changes. */
	UNREALMCPTEST_API void ScaleResolution(double Share);
	UNREALMCPTEST_API bool HasVSync();

	/** Cards instead of strands for the hair: 3 ms, the single dearest thing in the picture. */
	UNREALMCPTEST_API bool HairCards();

	/** Beyond this the cards of the leaves are drawn whole (cm), 0 never: the holes cut in them are the dearest thing of a wood (2.6 ms).
	 *  It shows on a lone tree against the sky, even at 120 m, not deep in the woods; on needles, less. */
	UNREALMCPTEST_API float WholeLeaves(bool bDeepInWoods, bool bNeedles);
	/** Seen from above the crowns the whole cards hang like rags: the eye must be under them (cm over the ground). Two bounds, or a jump would swap the wood. */
	UNREALMCPTEST_API bool IsUnderCrowns(bool bWas, double Height);
	/** Plants sway up to this distance (cm); still ones keep their cached shadow. */
	UNREALMCPTEST_API float WindReach(bool bTree);
}
