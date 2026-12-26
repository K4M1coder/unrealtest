#pragma once

#include "CoreMinimal.h"

class APlayerController;
class SBorder;
class SBox;
class SEditableTextBox;
class SWidget;

namespace PlanetSettings { enum class ETab : uint8; struct FSetting; }

/** Main and Pause are where the menu opens; the others are the tabs of the options, in the order of their band (R160, R164). */
enum class EPlanetPage : uint8 { Main, Pause, World, Picture, Display, Sound, Controls, Keys, Count };

/** The pages gone through, so that going back leads where one came from. */
class UNREALMCPTEST_API FPlanetMenuWay
{
public:
	void Begin(EPlanetPage Home) { Pages = { Home }; }
	/** From one tab to another there is nothing to come back to: the first is left behind. */
	void Go(EPlanetPage Page);
	static bool IsTab(EPlanetPage Page) { return Page >= EPlanetPage::World && Page < EPlanetPage::Count; }
	/** The tab By places further along the band, which comes round. */
	static EPlanetPage Beside(EPlanetPage Page, int32 By);
	/** False on the page the menu opened with: there is nothing behind it. */
	bool Back();
	EPlanetPage Now() const { return Pages.Num() > 0 ? Pages.Last() : EPlanetPage::Main; }
	EPlanetPage Home() const { return Pages.Num() > 0 ? Pages[0] : EPlanetPage::Main; }

private:
	TArray<EPlanetPage> Pages;
};

/** Main menu, pause and options. */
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

	/** Home: Main at the start, Pause in the middle of a game, which then stands still. OnPlay receives the chosen seed and radius (km)
	 *  once the menu has closed. */
	void Open(APlayerController* PC, EPlanetPage Home, int32 Seed, int32 RadiusKm, TFunction<void(int32, int32)> OnPlay);
	void Close();
	bool IsOpen() const { return Root.IsValid(); }
	/** Shows a page by its name: main, pause, world, picture (or options), display, sound, controls, keys (console: planet.MenuPage). */
	void Show(EPlanetPage Page);
	static EPlanetPage PageNamed(const FString& Name);
	/** Back a page; from the pause, back to the game. Leaving the options with a setting that waits for a new start asks about it first. */
	void Back();
	/** To the tab beside, from a tab only. */
	void Beside(int32 By);
	/** Plays with Seed, for runs without a mouse (console: planet.MenuPlay 42). */
	void Submit(const FString& Seed);

private:
	void Play(int32 Seed, int32 Km);
	void Fill();
	TSharedRef<SWidget> HomePage(bool bPause);
	/** The rows of a tab on the left, what the one in hand does on the right. */
	TSharedRef<SWidget> SettingsPage(EPlanetPage Page);
	TSharedRef<SWidget> KeysPage();
	TSharedRef<SWidget> NewWorld();
	TSharedRef<SWidget> Header();
	TSharedRef<SWidget> Footer();
	/** Asks whether to start the game again now, and does it. */
	void AskRestart();
	void Restart();
	/** What waits for a new start, as one line; empty when nothing does. */
	static FString Awaited();
	FString Postponed;
	bool bLeaving = false;
	/** Told of the first thing the cross and the arrows should start from. */
	TSharedRef<SWidget> First(TSharedRef<SWidget> Widget) { if (!Focus) Focus = Widget; return Widget; }

	TWeakObjectPtr<APlayerController> Player;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SBox> Body;
	TSharedPtr<SBox> Asking;
	const PlanetSettings::FSetting* InHand = nullptr;
	TSharedPtr<SWidget> Focus;
	FPlanetMenuWay Way;
	bool bPaused = false;
	TSharedPtr<SEditableTextBox> SeedBox;
	TSharedPtr<SEditableTextBox> RadiusBox;
	TFunction<void(int32, int32)> Start;
	int32 Current = 0;
	int32 CurrentKm = 100;
};
