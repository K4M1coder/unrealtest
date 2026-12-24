#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;

/** Every action that has a button: its key and its pad button (both the player's own), and the help drawn from them. */
namespace PlanetActions
{
	enum class EAct : uint8
	{
		Jump, Crouch, Run, Use, Mode, Course, View, Ragdoll, Outfit, Orbit, NewPlanet, Home, Info, Help, Menu, Rate, Sync, RollLeft, RollRight, Count
	};

	enum class EPlace : uint8 { Foot, Water, Road, Air, Space, Vtol, Ship };

	/** Where the action sits by default: QWERTY place on the keyboard, button on the pad (invalid: none). */
	CODEXMCPTEST_API FKey Default(EAct Act, bool bPad);
	/** The same after the player's bindings and the keyboard's layout. */
	CODEXMCPTEST_API FKey Key(EAct Act, bool bPad);
	bool Pressed(const APlayerController* PC, EAct Act);

	/** Watches which device was touched last: the help and the prompts name its buttons. */
	void Watch(const APlayerController* PC);
	CODEXMCPTEST_API void UsePad(bool bPad);
	CODEXMCPTEST_API bool UsesPad();

	/** "E", "Espace", "A", "Croix droite"... for the device in hand; empty when it has no button for that. */
	CODEXMCPTEST_API FString Label(EAct Act);
	CODEXMCPTEST_API FString NameOf(const FKey& Key);
	/** "E  monter", the way prompts are written. */
	CODEXMCPTEST_API FString Prompt(EAct Act, const TCHAR* What);
	/** The help of a place, one action per line. */
	CODEXMCPTEST_API FString HelpText(EPlace Place);
}
