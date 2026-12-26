#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Keys are bound by their place on a QWERTY board; these give the key printed there on the player's board. */
namespace PlanetKeys
{
	/** CharAt(scan code) is the character of the current layout at that physical key, or 0. */
	UNREALMCPTEST_API FKey Localize(const FKey& Qwerty, TFunctionRef<TCHAR(uint32)> CharAt);

	/** Same, asking the operating system for the active keyboard layout. */
	UNREALMCPTEST_API FKey Localize(const FKey& Qwerty);

	/** The player's own choice over the system's: 0 the system, 1 AZERTY, 2 QWERTY. */
	UNREALMCPTEST_API void Force(int32 Layout);
	UNREALMCPTEST_API int32 ForcedLayout();

	/** Changes when the player switches layout, rebinds a key or changes a look sensitivity. */
	UNREALMCPTEST_API uint64 LayoutId();

	/** The player's own key for the action bound by default to Default (its QWERTY place). Chosen == Default undoes it. */
	UNREALMCPTEST_API void Rebind(const FKey& Default, const FKey& Chosen);
	UNREALMCPTEST_API void ClearBindings();
	/** "Default=Chosen;..." for the settings file; unknown keys are skipped when read back. */
	UNREALMCPTEST_API FString SaveBindings();
	UNREALMCPTEST_API void LoadBindings(const FString& Text);

	/** Multiplies the look input of the mouse or of the pad's right stick. */
	constexpr float MinLookScale = 0.1f;
	constexpr float MaxLookScale = 5.f;
	UNREALMCPTEST_API void SetLookScale(bool bPad, float Scale);
	UNREALMCPTEST_API float LookScale(bool bPad);
	/** Up and down the other way round, on foot and around the cars. */
	UNREALMCPTEST_API void InvertLook(bool bPad, bool bOn);
	UNREALMCPTEST_API bool LookInverted(bool bPad);
}
