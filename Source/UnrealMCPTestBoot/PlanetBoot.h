#pragma once

#include "CoreMinimal.h"

/** What must be settled before the engine opens the graphics card, and the way to start again with other choices (R164).
 *  Its own module: it loads before the renderer, when the module of the game cannot yet. */
namespace PlanetBoot
{
	/** Index is the engine's own (r.GraphicsAdapter); Name tells two equal cards apart ("… (2)"). */
	struct FAdapter { FString Name; int32 Index = 0; int32 MemoryMb = 0; };

	/** The cards that can draw the game, the software one left out. */
	UNREALMCPTESTBOOT_API TArray<FAdapter> Adapters();

	/** The engine's index of the card of that name, or INDEX_NONE to let the engine choose: no name, or a card that was taken out. */
	UNREALMCPTESTBOOT_API int32 Find(const TArray<FAdapter>& All, const FString& Name);

	/** The card the player asked for ([Planet] Adapter of the user's settings), and the one asked for when this run started. Empty: the engine's choice. */
	UNREALMCPTESTBOOT_API FString Wanted();
	UNREALMCPTESTBOOT_API void Want(const FString& Name);
	UNREALMCPTESTBOOT_API const FString& AtStart();

	/** The command line of the next run: this one's, on the world being played, once process After is gone. What a script asked for is left out. */
	UNREALMCPTESTBOOT_API FString NextCommand(const FString& Command, int32 Seed, int32 RadiusKm, uint32 After);

	/** Starts the game again; the caller then quits this one. False when the system refused: nothing has changed. */
	UNREALMCPTESTBOOT_API bool Relaunch(int32 Seed, int32 RadiusKm);
}
