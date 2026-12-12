#pragma once

#include "CoreMinimal.h"

class UWorld;
class STextBlock;
class SWidget;

/** Minimal HUD: speed and altitude, one contextual line, and a key reminder. */
class FPlanetHud
{
public:
	void Create(UWorld* World);
	void Destroy(UWorld* World);
	void Update(const FString& Status, const FString& Prompt);
	void ToggleHelp();

private:
	TSharedPtr<SWidget> Root;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<STextBlock> PromptText;
	TSharedPtr<STextBlock> HelpText;
};
