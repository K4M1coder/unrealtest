#pragma once

#include "CoreMinimal.h"

/** Every setting of the game, once: the menu draws this list, the settings file keeps it, the tests go through it (R164).
 *  A setting that is not here does not exist for the player. */
namespace PlanetSettings
{
	enum class ETab : uint8 { World, Picture, Display, Sound, Controls, Count };

	/** What the player reads, and the value kept in the file. */
	struct FChoice { FString Label; FString Value; };

	struct FSetting
	{
		const TCHAR* Key = nullptr;
		ETab Tab = ETab::Picture;
		const TCHAR* Label = nullptr;
		/** What it does and what it costs, in a sentence or two. */
		const TCHAR* Help = nullptr;
		/** Asked for each time: screens and cards come and go. */
		TFunction<TArray<FChoice>()> Choices;
		TFunction<FString()> Get;
		TFunction<void(const FString&)> Set;
		FString Default;
		/** False: only for the world being played. */
		bool bKept = true;
		/** Taken up when the game starts: changing it asks to start again. */
		bool bRestart = false;
		/** When the choice can matter at all; unset: always. */
		TFunction<bool()> Live;
	};

	UNREALMCPTEST_API const TArray<FSetting>& All();
	UNREALMCPTEST_API const FSetting* Find(const TCHAR* Key);

	/** Which choice a value is, numbers told by their size ("1" is "1.000000"); INDEX_NONE for a value that is none of them. */
	UNREALMCPTEST_API int32 IndexOf(const TArray<FChoice>& Choices, const FString& Value);
	/** The choice By steps further; stops at both ends, or comes round. */
	UNREALMCPTEST_API int32 Step(int32 From, int32 By, int32 Count, bool bRound);

	/** Sets it and keeps it. */
	UNREALMCPTEST_API void Choose(const FSetting& Setting, const FString& Value);
	/** From and to [Planet] of GameUserSettings.ini. A value that is no longer a choice (a screen unplugged) leaves the default. */
	UNREALMCPTEST_API void Load();
	UNREALMCPTEST_API void Save();
	UNREALMCPTEST_API void Reset(ETab Tab);

	/** The settings that wait for the next start. */
	UNREALMCPTEST_API TArray<const FSetting*> Waiting();
	/** Puts them back to what this run uses. */
	UNREALMCPTEST_API void Forget();

	/** The field of view of the player over the 90 degrees the cameras are made for. */
	UNREALMCPTEST_API float WidenView(float Fov);
}
