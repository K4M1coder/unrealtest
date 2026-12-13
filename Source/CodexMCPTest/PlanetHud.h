#pragma once

#include "CoreMinimal.h"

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
	void ToggleHelp();

private:
	TSharedPtr<SWidget> Root;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<STextBlock> PromptText;
	TSharedPtr<STextBlock> HelpText;
	TSharedPtr<STextBlock> InfoText;
};
