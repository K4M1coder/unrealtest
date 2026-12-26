#pragma once

#include "CoreMinimal.h"
#include "PlanetActions.h"
#include "PlanetHudModel.h"

class UWorld;
class SBox;
class STextBlock;
class SWidget;

/** Minimal HUD: speed and height, gauges while they matter, one contextual action, help that goes away by itself. */
class FPlanetHud
{
public:
	/** The line at the bottom: what it is about, then the button to press and what it does. */
	struct FHint
	{
		FString Lead;
		TOptional<PlanetActions::EAct> Act;
		FString What;
	};

	void Create(UWorld* World);
	void Destroy(UWorld* World);
	/** Nothing shows while this holds: the menu is read alone. */
	void HideWhile(TFunction<bool()> Holds);
	/** Number and unit in large; Detail under them. */
	void Update(const FString& Number, const FString& Unit, const FString& Detail, const FHint& Hint);
	void SetGauges(const PlanetHudModel::FGauge& Air, const PlanetHudModel::FGauge& Thrust);
	/** The panel shows while Info is not empty. */
	void SetInfo(const FString& Info);
	/** Frames per second, at the top; empty hides them. */
	void SetRate(const FString& Rate);
	/** The ring around what one looks at in the sky, At in shares of the picture, and what it is beside it. Empty texts keep the last ones. */
	void SetMark(const FVector2D& At, const PlanetHudModel::FMark& Mark, const FString& Name, const FString& Detail);
	void ToggleHelp() { Help.Toggle(); }
	/** The help of the place the player is in, with the buttons of the device in hand. */
	void ShowHelp(PlanetActions::EPlace Place, float Dt);

private:
	struct FBar
	{
		TSharedPtr<SWidget> Whole;
		TSharedPtr<SBox> Fill;
		TSharedPtr<class SBorder> Paint;
	};
	FBar MakeBar(const TCHAR* Name);
	static void Set(const FBar& Bar, const PlanetHudModel::FGauge& Gauge);

	PlanetHudModel::FHelp Help;
	TOptional<uint64> Shown;
	TSharedPtr<SWidget> Root, KeyCap, MarkRoot;
	TSharedPtr<SBox> MarkRing;
	TSharedPtr<STextBlock> MarkName, MarkDetail, NumberText, UnitText, DetailText, LeadText, KeyText, PromptText, HelpText, InfoText, RateText;
	FBar AirBar, ThrustBar;
};
