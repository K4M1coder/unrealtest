#pragma once

#include "CoreMinimal.h"

class APlayerController;
class SBorder;
class SEditableTextBox;
class SWidget;

/** Main and Pause are where the menu opens; the options hold one page for the keys, one for the world, one for the picture (R160). */
enum class EPlanetPage : uint8 { Main, Pause, Options, Controls, World, Picture, Count };

/** The pages gone through, so that going back leads where one came from. */
class UNREALMCPTEST_API FPlanetMenuWay
{
public:
	void Begin(EPlanetPage Home) { Pages = { Home }; }
	void Go(EPlanetPage Page) { if (Pages.Num() > 0 && Pages.Last() != Page) Pages.Add(Page); }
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
	/** Shows a page by its name: main, pause, options, controls, world, picture (console: planet.MenuPage). */
	void Show(EPlanetPage Page);
	static EPlanetPage PageNamed(const FString& Name);
	/** Back a page; from the pause, back to the game. */
	void Back();
	/** Plays with Seed, for runs without a mouse (console: planet.MenuPlay 42). */
	void Submit(const FString& Seed);

private:
	void Play(int32 Seed, int32 Km);
	void Fill();
	TSharedRef<SWidget> MainPage(bool bPause);
	TSharedRef<SWidget> OptionsPage();
	TSharedRef<SWidget> ControlsPage();
	TSharedRef<SWidget> WorldPage();
	TSharedRef<SWidget> PicturePage();
	/** Told of the first thing the cross and the arrows should start from. */
	TSharedRef<SWidget> First(TSharedRef<SWidget> Widget) { if (!Focus) Focus = Widget; return Widget; }

	TWeakObjectPtr<APlayerController> Player;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SBorder> Body;
	TSharedPtr<SWidget> Focus;
	FPlanetMenuWay Way;
	bool bPaused = false;
	TSharedPtr<SEditableTextBox> SeedBox;
	TSharedPtr<SEditableTextBox> RadiusBox;
	TFunction<void(int32, int32)> Start;
	int32 Current = 0;
	int32 CurrentKm = 100;
};
