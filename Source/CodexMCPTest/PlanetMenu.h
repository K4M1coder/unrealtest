#pragma once

#include "CoreMinimal.h"

class APlayerController;
class SEditableTextBox;
class SWidget;

/** Launch menu: the seed of the planet, the keys, and the keyboard layout. */
class FPlanetMenu
{
public:
	/** Automated runs and launches that already name their seed go straight to the game. */
	static bool ShouldShow(const TCHAR* CommandLine, const TCHAR* LevelSeed, bool bUnattended);

	/** The seed typed, or Fallback when the text is not a positive whole number that fits. */
	static int32 ReadSeed(const FString& Text, int32 Fallback);

	/** The radius typed, km, kept between 100 and 10 000; Fallback when the text is not a number. */
	static int32 ReadRadiusKm(const FString& Text, int32 Fallback);

	/** The player's keys and look sensitivities, kept in GameUserSettings.ini ([Planet]). */
	static void LoadSettings();
	static void SaveSettings();
	/** Whether the frames per second show (planet.Fps, F7 or the menu); kept with the settings. */
	static bool ShowsRate();
	static void ShowRate(bool bShow);
	static void ToggleVSync();

	/** OnPlay receives the chosen seed and radius (km) once the menu has closed. */
	void Open(APlayerController* PC, int32 Seed, int32 RadiusKm, TFunction<void(int32, int32)> OnPlay);
	void Close();
	bool IsOpen() const { return Root.IsValid(); }
	/** Types Seed in the box and presses "Jouer", for runs without a mouse (console: planet.MenuPlay 42). */
	void Submit(const FString& Seed);

private:
	void Play();

	TWeakObjectPtr<APlayerController> Player;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SEditableTextBox> SeedBox;
	TSharedPtr<SEditableTextBox> RadiusBox;
	TFunction<void(int32, int32)> Start;
	int32 Current = 0;
	int32 CurrentKm = 100;
};
