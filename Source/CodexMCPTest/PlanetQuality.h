#pragma once

#include "CoreMinimal.h"

/** The picture against the frame rate, chosen in the menu. Measured in forest at 1080p on the Arc Pro B60 (docs/PERF.md). */
namespace PlanetQuality
{
	enum class ELevel : uint8 { Fluid, Balanced, Best, Count };

	struct FSetting { const TCHAR* Name; const TCHAR* Values[int32(ELevel::Count)]; };
	CODEXMCPTEST_API TConstArrayView<FSetting> Settings();

	CODEXMCPTEST_API ELevel Clamped(int32 Level);
	CODEXMCPTEST_API const TCHAR* Name(ELevel Level);

	/** Sets the engine's switches; kept until the next call. -PlanetQuality=0..2 wins over the menu. */
	CODEXMCPTEST_API void Apply(ELevel Level);
	CODEXMCPTEST_API ELevel Current();

	/** Waits for the screen before each picture (no tearing, never more frames than it shows), or draws as many as the machine can. */
	CODEXMCPTEST_API void SetVSync(bool bOn);
	/** The chosen level's screen percentage times Share (the governor's), applied when it changes. */
	CODEXMCPTEST_API void ScaleResolution(double Share);
	CODEXMCPTEST_API bool HasVSync();

	/** Cards instead of strands for the hair: 3 ms, the single dearest thing in the picture. */
	CODEXMCPTEST_API bool HairCards();

	/** Beyond this the needles of the conifers are drawn as whole cards (cm), 0 never. On broad leaves it shows, even at 120 m. */
	CODEXMCPTEST_API float WholeNeedles();
	/** Plants sway up to this distance (cm); still ones keep their cached shadow. */
	CODEXMCPTEST_API float WindReach(bool bTree);
}
