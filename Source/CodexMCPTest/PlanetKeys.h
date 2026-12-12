#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Keys are bound by their place on a QWERTY board; these give the key printed there on the player's board. */
namespace PlanetKeys
{
	/** CharAt(scan code) is the character of the current layout at that physical key, or 0. */
	CODEXMCPTEST_API FKey Localize(const FKey& Qwerty, TFunctionRef<TCHAR(uint32)> CharAt);

	/** Same, asking the operating system for the active keyboard layout. */
	CODEXMCPTEST_API FKey Localize(const FKey& Qwerty);

	/** Changes when the player switches layout. */
	CODEXMCPTEST_API uint64 LayoutId();
}
