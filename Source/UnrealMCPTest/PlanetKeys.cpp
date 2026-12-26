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

	int32 Forced = 0;
	/** The player's keys: default (QWERTY place) to chosen. */
	TMap<FName, FName> PlayerBindings;
	float LookScales[2] = { 1.f, 1.f };
	bool LookTurned[2] = { false, false };
	/** Bumped by every change of the above, so the input copies are made again. */
	uint64 Revision = 0;
}

int32 PlanetKeys::ForcedLayout() { return Forced; }

void PlanetKeys::Force(int32 Layout)
{
	Forced = Layout == 1 || Layout == 2 ? Layout : 0;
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
	if (const FName* Chosen = PlayerBindings.Find(Qwerty.GetFName())) return FKey(*Chosen);
	if (Forced == 2) return Qwerty;
	if (Forced == 1)
	{
		// The letters AZERTY moves: A and Q trade places, so do Z and W; the M place prints a comma.
		return Localize(Qwerty, [](uint32 Scan) -> TCHAR
		{
			switch (Scan)
			{
			case 0x10: return 'A';
			case 0x1E: return 'Q';
			case 0x11: return 'Z';
			case 0x2C: return 'W';
			default: return 0;
			}
		});
	}
#if PLATFORM_WINDOWS
	return Localize(Qwerty, [](uint32 Scan) { return TCHAR(::MapVirtualKeyW(Scan, MAPVK_VSC_TO_VK)); });
#else
	return Qwerty;
#endif
}

void PlanetKeys::Rebind(const FKey& Default, const FKey& Chosen)
{
	if (!Default.IsValid() || !Chosen.IsValid()) return;
	if (Chosen == Default) PlayerBindings.Remove(Default.GetFName());
	else PlayerBindings.Add(Default.GetFName(), Chosen.GetFName());
	++Revision;
}

void PlanetKeys::ClearBindings()
{
	PlayerBindings.Reset();
	++Revision;
}

FString PlanetKeys::SaveBindings()
{
	TArray<FString> Parts;
	for (const auto& Pair : PlayerBindings) Parts.Add(Pair.Key.ToString() + TEXT("=") + Pair.Value.ToString());
	Parts.Sort();
	return FString::Join(Parts, TEXT(";"));
}

void PlanetKeys::LoadBindings(const FString& Text)
{
	PlayerBindings.Reset();
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT(";"));
	for (const FString& Part : Parts)
	{
		FString From, To;
		if (!Part.Split(TEXT("="), &From, &To)) continue;
		const FKey Default(*From.TrimStartAndEnd()), Chosen(*To.TrimStartAndEnd());
		if (Default.IsValid() && Chosen.IsValid() && Default != Chosen) PlayerBindings.Add(Default.GetFName(), Chosen.GetFName());
	}
	++Revision;
}

void PlanetKeys::SetLookScale(bool bPad, float Scale)
{
	LookScales[bPad ? 1 : 0] = FMath::Clamp(Scale, MinLookScale, MaxLookScale);
	++Revision;
}

float PlanetKeys::LookScale(bool bPad)
{
	return LookScales[bPad ? 1 : 0];
}

void PlanetKeys::InvertLook(bool bPad, bool bOn)
{
	LookTurned[bPad ? 1 : 0] = bOn;
	++Revision;
}

bool PlanetKeys::LookInverted(bool bPad)
{
	return LookTurned[bPad ? 1 : 0];
}

uint64 PlanetKeys::LayoutId()
{
#if PLATFORM_WINDOWS
	return (Forced ? uint64(Forced) : reinterpret_cast<uint64>(::GetKeyboardLayout(0))) ^ (Revision << 48);
#else
	return uint64(Forced) ^ (Revision << 48);
#endif
}
