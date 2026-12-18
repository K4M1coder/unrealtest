#include "PlanetMenu.h"
#include "PlanetShape.h"
#include "PlanetKeys.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

bool FPlanetMenu::ShouldShow(const TCHAR* CommandLine, const TCHAR* LevelSeed, bool bUnattended)
{
	if (FParse::Param(CommandLine, TEXT("PlanetMenu"))) return true;
	int32 Named = 0;
	return !bUnattended && !LevelSeed && !FParse::Value(CommandLine, TEXT("PlanetSeed="), Named);
}

int32 FPlanetMenu::ReadSeed(const FString& Text, int32 Fallback)
{
	const FString Typed = Text.TrimStartAndEnd();
	if (Typed.IsEmpty() || Typed.Len() > 9) return Fallback;
	for (const TCHAR Char : Typed)
	{
		if (!FChar::IsDigit(Char)) return Fallback;
	}
	const int32 Seed = FCString::Atoi(*Typed);
	return Seed > 0 ? Seed : Fallback;
}

int32 FPlanetMenu::ReadRadiusKm(const FString& Text, int32 Fallback)
{
	const FString Typed = Text.TrimStartAndEnd();
	if (Typed.IsEmpty() || Typed.Len() > 7) return Fallback;
	for (const TCHAR Char : Typed)
	{
		if (!FChar::IsDigit(Char)) return Fallback;
	}
	return FMath::Clamp(FCString::Atoi(*Typed), int32(FPlanetShape::MinRadiusKm), int32(FPlanetShape::MaxRadiusKm));
}

void FPlanetMenu::Open(APlayerController* PC, int32 Seed, int32 RadiusKm, TFunction<void(int32, int32)> OnPlay)
{
	UGameViewportClient* Viewport = PC && PC->GetWorld() ? PC->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || IsOpen()) return;
	Player = PC;
	Current = Seed;
	CurrentKm = RadiusKm;
	Start = MoveTemp(OnPlay);

	auto Text = [](const FString& Line, int32 Size, const char* Style = "Regular")
	{
		return SNew(STextBlock).Text(FText::FromString(Line)).Font(FCoreStyle::GetDefaultFontStyle(Style, Size))
			.ColorAndOpacity(FSlateColor(FLinearColor::White));
	};
	auto Button = [&Text](const FString& Label, TFunction<void()> Clicked)
	{
		return SNew(SButton).OnClicked_Lambda([Clicked]() { Clicked(); return FReply::Handled(); })
			[Text(Label, 14)->AsShared()];
	};
	auto Layout = [&Button](const FString& Label, int32 Choice)
	{
		return Button(Label, [Choice]()
		{
			PlanetKeys::Force(Choice);
			GConfig->SetInt(TEXT("Planet"), TEXT("Keyboard"), Choice, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		});
	};

	SeedBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(Seed))).MinDesiredWidth(220.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) Play(); });

	RadiusBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(RadiusKm))).MinDesiredWidth(120.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) Play(); });

	Root = SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.75f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Planète"), 32, "Light")]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Graine : la même donne la même planète"), 12)]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[SeedBox.ToSharedRef()]
				+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)
				[
					Button(TEXT("Au hasard"), [this]()
					{
						if (SeedBox) SeedBox->SetText(FText::AsCultureInvariant(FString::FromInt(FMath::RandRange(1, 999999))));
					})
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Rayon en km : de 100 à 10 000"), 12)]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[RadiusBox.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
			[
				Text(TEXT("Souris  regarder          Z Q S D / W A S D  avancer\n")
					TEXT("Maj  courir          Espace  sauter / grimper\n")
					TEXT("C  s’accroupir / glisser / plonger          R  ragdoll\n")
					TEXT("E  monter ou descendre          F  décoller (hybride)\n")
					TEXT("O  orbite     N  nouvelle planète     Retour  départ\n")
					TEXT("I  informations     H  masquer l’aide     F10  ce menu"), 12)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Disposition du clavier"), 12)]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Layout(TEXT("Système"), 0)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[Layout(TEXT("AZERTY"), 1)]
				+ SHorizontalBox::Slot().AutoWidth()[Layout(TEXT("QWERTY"), 2)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 24.f)[Button(TEXT("Jouer"), [this]() { Play(); })]
		];

	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 100);
	PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(SeedBox));
	PC->SetShowMouseCursor(true);
}

void FPlanetMenu::Close()
{
	if (!Root) return;
	if (APlayerController* PC = Player.Get())
	{
		if (UGameViewportClient* Viewport = PC->GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(Root.ToSharedRef());
		}
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	Root.Reset();
	SeedBox.Reset();
	RadiusBox.Reset();
}

void FPlanetMenu::Submit(const FString& Seed)
{
	if (!IsOpen()) return;
	if (SeedBox) SeedBox->SetText(FText::AsCultureInvariant(Seed));
	Play();
}

void FPlanetMenu::Play()
{
	const int32 Seed = ReadSeed(SeedBox ? SeedBox->GetText().ToString() : FString(), Current);
	const int32 Km = ReadRadiusKm(RadiusBox ? RadiusBox->GetText().ToString() : FString(), CurrentKm);
	const TFunction<void(int32, int32)> Then = Start;
	Close();
	if (Then) Then(Seed, Km);
}
