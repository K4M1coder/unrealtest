#include "PlanetMenu.h"
#include "PlanetShape.h"
#include "PlanetKeys.h"
#include "PlanetActions.h"
#include "PlanetQuality.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SCompoundWidget.h"

namespace
{
	/** Shows the key of one action; a click, then a key press, binds it (Escape gives up). */
	class SPlanetKeyField : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPlanetKeyField) {}
			SLATE_ARGUMENT(FKey, Default)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Default = Args._Default;
			ChildSlot
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(10.f, 3.f))
					.BorderBackgroundColor_Lambda([this]() { return bListening ? FLinearColor(0.25f, 0.45f, 0.9f, 0.9f) : FLinearColor(0.2f, 0.2f, 0.2f, 0.9f); })
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White)).MinDesiredWidth(110.f)
						.Text_Lambda([this]() { return bListening ? FText::FromString(TEXT("appuyer…")) : FText::FromString(PlanetActions::NameOf(PlanetKeys::Localize(Default))); })
				]
			];
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }

		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override
		{
			bListening = true;
			return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
		}

		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
		{
			if (!bListening) return FReply::Unhandled();
			bListening = false;
			// A pad button for a pad action, a key for a keyboard one.
			if (Event.GetKey() != EKeys::Escape && Event.GetKey().IsGamepadKey() == Default.IsGamepadKey())
			{
				PlanetKeys::Rebind(Default, Event.GetKey());
				FPlanetMenu::SaveSettings();
			}
			return FReply::Handled();
		}

		virtual void OnFocusLost(const FFocusEvent&) override { bListening = false; }

	private:
		FKey Default;
		bool bListening = false;
	};
}

static TAutoConsoleVariable<int32> CVarFps(TEXT("planet.Fps"), 1, TEXT("1 shows the frames per second (key F7)."));

bool FPlanetMenu::ShowsRate() { return CVarFps.GetValueOnGameThread() != 0; }

void FPlanetMenu::ShowRate(bool bShow)
{
	CVarFps->Set(bShow ? 1 : 0, ECVF_SetByConsole);
	if (!FApp::IsUnattended()) SaveSettings();
}

void FPlanetMenu::ToggleVSync()
{
	PlanetQuality::SetVSync(!PlanetQuality::HasVSync());
	if (!FApp::IsUnattended()) SaveSettings();
}

void FPlanetMenu::LoadSettings()
{
	int32 Rate = 1;
	if (GConfig->GetInt(TEXT("Planet"), TEXT("Fps"), Rate, GGameUserSettingsIni)) CVarFps->Set(Rate, ECVF_SetByConsole);
	int32 Sync = 1;
	GConfig->GetInt(TEXT("Planet"), TEXT("VSync"), Sync, GGameUserSettingsIni);
	PlanetQuality::SetVSync(Sync != 0);
	FString Bindings;
	GConfig->GetString(TEXT("Planet"), TEXT("Bindings"), Bindings, GGameUserSettingsIni);
	PlanetKeys::LoadBindings(Bindings);
	float Mouse = 1.f, Pad = 1.f;
	GConfig->GetFloat(TEXT("Planet"), TEXT("MouseLook"), Mouse, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("Planet"), TEXT("PadLook"), Pad, GGameUserSettingsIni);
	PlanetKeys::SetLookScale(false, Mouse);
	PlanetKeys::SetLookScale(true, Pad);
	int32 Quality = int32(PlanetQuality::ELevel::Balanced);
	GConfig->GetInt(TEXT("Planet"), TEXT("Quality"), Quality, GGameUserSettingsIni);
	PlanetQuality::Apply(PlanetQuality::Clamped(Quality));
}

void FPlanetMenu::SaveSettings()
{
	GConfig->SetString(TEXT("Planet"), TEXT("Bindings"), *PlanetKeys::SaveBindings(), GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("Planet"), TEXT("MouseLook"), PlanetKeys::LookScale(false), GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("Planet"), TEXT("PadLook"), PlanetKeys::LookScale(true), GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("Quality"), int32(PlanetQuality::Current()), GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("VSync"), PlanetQuality::HasVSync() ? 1 : 0, GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("Fps"), ShowsRate() ? 1 : 0, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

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

	auto Picture = [&Button](PlanetQuality::ELevel Level)
	{
		return Button(PlanetQuality::Name(Level), [Level]() { PlanetQuality::Apply(Level); SaveSettings(); });
	};

	// The keys the player may move, by their default (QWERTY) place.
	struct FAction { const TCHAR* Label; FKey Default; FKey Pad = EKeys::Invalid; };
	const FAction Actions[] = {
		{ TEXT("Avancer"), EKeys::W }, { TEXT("Reculer"), EKeys::S }, { TEXT("Gauche"), EKeys::A }, { TEXT("Droite"), EKeys::D },
		{ TEXT("Sauter / grimper"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }, { TEXT("S’accroupir / glisser"), EKeys::C, EKeys::Gamepad_FaceButton_Right }, { TEXT("Courir"), EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick },
		{ TEXT("Monter / descendre"), EKeys::E, EKeys::Gamepad_FaceButton_Top }, { TEXT("Mode du vaisseau / phares"), EKeys::F, EKeys::Gamepad_FaceButton_Left },
		{ TEXT("Roulis à gauche"), EKeys::Z, EKeys::Gamepad_LeftShoulder }, { TEXT("Roulis à droite"), EKeys::X, EKeys::Gamepad_RightShoulder },
		{ TEXT("Cap sur un astre"), EKeys::G, EKeys::Gamepad_DPad_Right }, { TEXT("Vue du conducteur"), EKeys::V, EKeys::Gamepad_DPad_Left },
		{ TEXT("Tenue"), EKeys::T, EKeys::Gamepad_DPad_Down }, { TEXT("FPS : afficher / masquer"), EKeys::F7 },
		{ TEXT("Synchro verticale"), EKeys::F6 } };
	TSharedRef<SVerticalBox> Keys = SNew(SVerticalBox);
	for (const FAction& Action : Actions)
	{
		Keys->AddSlot().AutoHeight().Padding(2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Text(Action.Label, 12)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[SNew(SBox).WidthOverride(150.f)[SNew(SPlanetKeyField).Default(Action.Default)]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(150.f)
				[
				Action.Pad.IsValid() ? StaticCastSharedRef<SWidget>(SNew(SPlanetKeyField).Default(Action.Pad)) 	: SNullWidget::NullWidget
				]
			]
		];
	}
	auto Sensitivity = [&Text, &Button](const FString& Label, bool bPad)
	{
		auto Step = [bPad](float By)
		{
			PlanetKeys::SetLookScale(bPad, FMath::RoundToFloat((PlanetKeys::LookScale(bPad) + By) * 10.f) / 10.f);
			SaveSettings();
		};
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Text(Label, 12)]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("−"), [Step]() { Step(-0.1f); })]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f)
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White))
					.Text_Lambda([bPad]() { return FText::AsNumber(PlanetKeys::LookScale(bPad)); })
			]
			+ SHorizontalBox::Slot().AutoWidth()[Button(TEXT("+"), [Step]() { Step(0.1f); })];
	};
	Keys->AddSlot().AutoHeight().Padding(2.f, 10.f, 2.f, 2.f)[Sensitivity(TEXT("Sensibilité de la souris"), false)];
	Keys->AddSlot().AutoHeight().Padding(2.f)[Sensitivity(TEXT("Sensibilité de la manette"), true)];
	Keys->AddSlot().AutoHeight().Padding(2.f, 10.f, 2.f, 2.f)
	[
		Button(TEXT("Touches par défaut"), []() { PlanetKeys::ClearBindings(); SaveSettings(); })
	];

	SeedBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(Seed))).MinDesiredWidth(220.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) Play(); });

	RadiusBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(RadiusKm))).MinDesiredWidth(120.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How) { if (How == ETextCommit::OnEnter) Play(); });

	Root = SNew(SBorder).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.75f))
		[
			// Two columns, shrunk as a whole on a small window: everything, and the button above all, stays in sight.
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(32.f, 24.f)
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
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 24.f)[Button(TEXT("Jouer"), [this]() { Play(); })]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
					[
						SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White))
							.Text_Lambda([]() { return FText::FromString(FString(TEXT("Image : ")) + PlanetQuality::Name(PlanetQuality::Current())); })
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[Picture(PlanetQuality::ELevel::Fluid)]
						+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[Picture(PlanetQuality::ELevel::Balanced)]
						+ SHorizontalBox::Slot().AutoWidth()[Picture(PlanetQuality::ELevel::Best)]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
					[
						SNew(SButton).OnClicked_Lambda([]() { ShowRate(!ShowsRate()); return FReply::Handled(); })
						[
							SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).ColorAndOpacity(FSlateColor(FLinearColor::White))
								.Text_Lambda([]() { return FText::FromString(ShowsRate() ? TEXT("Images par seconde : affichées") : TEXT("Images par seconde : masquées")); })
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
					[
						SNew(SButton).OnClicked_Lambda([]() { ToggleVSync(); return FReply::Handled(); })
						[
							SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).ColorAndOpacity(FSlateColor(FLinearColor::White))
								.Text_Lambda([]() { return FText::FromString(PlanetQuality::HasVSync() ? TEXT("Synchro verticale : activée") : TEXT("Synchro verticale : désactivée, FPS sans limite")); })
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Disposition du clavier"), 12)]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[Layout(TEXT("Système"), 0)]
						+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[Layout(TEXT("AZERTY"), 1)]
						+ SHorizontalBox::Slot().AutoWidth()[Layout(TEXT("QWERTY"), 2)]
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(32.f, 24.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Touches"), 20, "Light")]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Text(TEXT("Cliquer sur une case, puis appuyer sur la touche ou le bouton voulu"), 12)]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.f)[Keys]
				]
			]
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
