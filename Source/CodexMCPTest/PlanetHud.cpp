#include "PlanetHud.h"
#include "PlanetKeys.h"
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
	RateText = Line("Regular", 12);
	RateText->SetJustification(ETextJustify::Center);
	HelpText->SetJustification(ETextJustify::Right);
	Shown.Reset();

	Root = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(32.f)[InfoText.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(12.f)[RateText.ToSharedRef()]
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
	RateText.Reset();
}

void FPlanetHud::SetInfo(const FString& Info)
{
	if (InfoText.IsValid()) InfoText->SetText(FText::FromString(Info));
}

void FPlanetHud::SetRate(const FString& Rate)
{
	if (RateText.IsValid()) RateText->SetText(FText::FromString(Rate));
}

void FPlanetHud::Update(const FString& Status, const FString& Prompt)
{
	if (!StatusText.IsValid()) return;
	StatusText->SetText(FText::FromString(Status));
	PromptText->SetText(FText::FromString(Prompt));
}

void FPlanetHud::ShowHelp(PlanetActions::EPlace Place)
{
	if (!HelpText.IsValid()) return;
	// Written again only when the place, the device or the keys change.
	const uint64 Key = PlanetKeys::LayoutId() * 31 + uint64(Place) * 2 + (PlanetActions::UsesPad() ? 1 : 0);
	if (Shown.IsSet() && Shown.GetValue() == Key) return;
	Shown = Key;
	HelpText->SetText(FText::FromString(PlanetActions::HelpText(Place)));
}

void FPlanetHud::ToggleHelp()
{
	if (HelpText.IsValid())
	{
		HelpText->SetVisibility(HelpText->GetVisibility() == EVisibility::Collapsed ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	}
}
