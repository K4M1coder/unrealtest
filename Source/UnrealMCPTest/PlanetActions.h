#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;

/** Every action that has a button: its key and its pad button (both the player's own), and the help drawn from them. */
namespace PlanetActions
{
	enum class EAct : uint8
	{
		Jump, Crouch, Run, Use, Mode, Course, View, Ragdoll, Outfit, Orbit, NewPlanet, Home, Info, Help, Menu, Rate, Sync, RollLeft, RollRight,
		/** Buttons of the cockpit of the ship. */
		Lights, Holo, Range,
		/** On foot: what one holds (PlanetGear). Lights is the torch there, Mode the fire. */
		Gear,
		/** The map of the world, on foot or aboard. */
		Map, Count
	};

	/** Air: helicopter and submarine. */
	enum class EPlace : uint8 { Foot, Water, Road, Air, Space, Vtol, Ship, Boat, Plane, Fall, Count };
	enum class EHand : uint8 { Board, Pad, Stick };

	/** Where the action sits by default: QWERTY place on the keyboard, button on the pad (invalid: none). */
	UNREALMCPTEST_API FKey Default(EAct Act, bool bPad);
	/** The same after the player's bindings and the keyboard's layout. */
	UNREALMCPTEST_API FKey Key(EAct Act, bool bPad);
	/** Its button on the first joystick (PlanetSticks). */
	UNREALMCPTEST_API FKey DefaultStick(EAct Act);
	UNREALMCPTEST_API FKey StickKey(EAct Act);
	/** The pad has fewer buttons than there are actions: some only count aboard the ship, others only out of it. */
	/** The torch: the key of the lights, and a pad button that only turns the ship elsewhere. */
	bool LampPressed(const APlayerController* PC);
	UNREALMCPTEST_API bool Applies(EAct Act, bool bShip);
	bool Pressed(const APlayerController* PC, EAct Act, bool bShip = false);

	/** Watches which device was touched last: the help and the prompts name its buttons. */
	void Watch(const APlayerController* PC);
	UNREALMCPTEST_API void UsePad(bool bPad);
	UNREALMCPTEST_API bool UsesPad();
	UNREALMCPTEST_API void Use(EHand Hand);
	UNREALMCPTEST_API EHand InHand();

	/** "E", "Espace", "A", "Croix droite"... for the device in hand; empty when it has no button for that. */
	UNREALMCPTEST_API FString Label(EAct Act);
	UNREALMCPTEST_API FString NameOf(const FKey& Key);
	/** "E  monter", the way prompts are written. */
	UNREALMCPTEST_API FString Prompt(EAct Act, const TCHAR* What);
	/** The help of a place, one action per line. */
	UNREALMCPTEST_API FString HelpText(EPlace Place);
}
