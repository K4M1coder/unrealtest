#include "PlanetKeys.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	/** PC/AT scan codes of the letters on a QWERTY board, A to Z. */
	const uint32 ScanOfLetter[26] = {
		0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
		0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C };
}

FKey PlanetKeys::Localize(const FKey& Qwerty, TFunctionRef<TCHAR(uint32)> CharAt)
{
	const FString Name = Qwerty.GetFName().ToString();
	if (Name.Len() != 1 || Name[0] < 'A' || Name[0] > 'Z') return Qwerty;
	const TCHAR Printed = CharAt(ScanOfLetter[Name[0] - 'A']);
	// Punctuation at that place (M on AZERTY): keep the letter itself.
	return Printed >= 'A' && Printed <= 'Z' ? FKey(*FString::Chr(Printed)) : Qwerty;
}

FKey PlanetKeys::Localize(const FKey& Qwerty)
{
#if PLATFORM_WINDOWS
	return Localize(Qwerty, [](uint32 Scan) { return TCHAR(::MapVirtualKeyW(Scan, MAPVK_VSC_TO_VK)); });
#else
	return Qwerty;
#endif
}

uint64 PlanetKeys::LayoutId()
{
#if PLATFORM_WINDOWS
	return reinterpret_cast<uint64>(::GetKeyboardLayout(0));
#else
	return 0;
#endif
}
