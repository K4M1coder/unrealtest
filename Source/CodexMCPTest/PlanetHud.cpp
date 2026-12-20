#include "PlanetHud.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void FPlanetHud::Create(UWorld* World)
{
	if (!World || !World->GetGameViewport()) return;
	const FSlateColor White(FLinearColor(1.f, 1.f, 1.f, 0.9f));
	const FLinearColor Shadow(0.f, 0.f, 0.f, 0.7f);
	auto Line = [&](const char* Style, int32 Size)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(Style, Size)).ColorAndOpacity(White)
			.ShadowOffset(FVector2D(1.0, 1.0)).ShadowColorAndOpacity(Shadow);
	};
	StatusText = Line("Light", 16);
	PromptText = Line("Regular", 13);
	HelpText = Line("Regular", 11);
	InfoText = Line("Regular", 12);
	HelpText->SetText(FText::FromString(TEXT("Maj  courir     Espace  sauter / grimper     C  s’accroupir / glisser / plonger\n")
		TEXT("E  monter ou descendre     F  décoller (hybride)     G  cap sur l’astre visé     V  vue du conducteur     R  ragdoll     T  tenue\n")
		TEXT("O  orbite     N  nouvelle planète     Retour  départ     I  informations     H  masquer")));

	Root = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(32.f)[InfoText.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(32.f)[StatusText.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 96.f)[PromptText.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(32.f)[HelpText.ToSharedRef()];
	Root->SetVisibility(EVisibility::HitTestInvisible);
	World->GetGameViewport()->AddViewportWidgetContent(Root.ToSharedRef(), 10);
}

void FPlanetHud::Destroy(UWorld* World)
{
	if (Root.IsValid() && World && World->GetGameViewport())
	{
		World->GetGameViewport()->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	Root.Reset();
	StatusText.Reset();
	PromptText.Reset();
	HelpText.Reset();
	InfoText.Reset();
}

void FPlanetHud::SetInfo(const FString& Info)
{
	if (InfoText.IsValid()) InfoText->SetText(FText::FromString(Info));
}

void FPlanetHud::Update(const FString& Status, const FString& Prompt)
{
	if (!StatusText.IsValid()) return;
	StatusText->SetText(FText::FromString(Status));
	PromptText->SetText(FText::FromString(Prompt));
}

void FPlanetHud::ToggleHelp()
{
	if (HelpText.IsValid())
	{
		HelpText->SetVisibility(HelpText->GetVisibility() == EVisibility::Collapsed ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}
}
