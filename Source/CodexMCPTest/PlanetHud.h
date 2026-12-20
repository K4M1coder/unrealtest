#pragma once

#include "CoreMinimal.h"
#include "PlanetActions.h"

class UWorld;
class STextBlock;
class SWidget;

/** Minimal HUD: speed and altitude, one contextual line, a key reminder and an information panel on demand. */
class FPlanetHud
{
public:
	void Create(UWorld* World);
	void Destroy(UWorld* World);
	void Update(const FString& Status, const FString& Prompt);
	/** The panel shows while Info is not empty. */
	void SetInfo(const FString& Info);
	/** Frames per second, at the top; empty hides them. */
	void SetRate(const FString& Rate);
	void ToggleHelp();
	/** The help of the place the player is in, with the buttons of the device in hand. */
	void ShowHelp(PlanetActions::EPlace Place);

private:
	TOptional<uint64> Shown;
	TSharedPtr<SWidget> Root;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<STextBlock> PromptText;
	TSharedPtr<STextBlock> HelpText;
	TSharedPtr<STextBlock> InfoText;
	TSharedPtr<STextBlock> RateText;
};
