#include "PlanetMenu.h"
#include "PlanetShape.h"
#include "PlanetKeys.h"
#include "PlanetActions.h"
#include "PlanetSticks.h"
#include "PlanetQuality.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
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
			if (!bListening)
			{
				// Reached with the cross or Tab: A or Enter opens it, as a click does.
				if (Event.IsRepeat() || (Event.GetKey() != EKeys::Enter && Event.GetKey() != EKeys::Gamepad_FaceButton_Bottom)) return FReply::Unhandled();
				bListening = true;
				return FReply::Handled();
			}
			if (Event.IsRepeat()) return FReply::Handled();
			bListening = false;
			// A button of the same device for each: pad, joystick or keyboard.
			if (Event.GetKey() != EKeys::Escape && Event.GetKey().IsGamepadKey() == Default.IsGamepadKey() && PlanetSticks::IsStickKey(Event.GetKey()) == PlanetSticks::IsStickKey(Default))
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

	/** Shows the axis that plays a part; opened, it takes the first one moved, and the way it was moved is its positive way. */
	class SPlanetAxisField : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPlanetAxisField) {}
			SLATE_ARGUMENT(PlanetSticks::EPart, Part)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Part = Args._Part;
			ChildSlot
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(10.f, 3.f))
					.BorderBackgroundColor_Lambda([this]() { return bListening ? FLinearColor(0.25f, 0.45f, 0.9f, 0.9f) : FLinearColor(0.2f, 0.2f, 0.2f, 0.9f); })
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White)).MinDesiredWidth(110.f)
						.Text_Lambda([this]() { return FText::FromString(bListening ? FString(TEXT("bouger…")) : PlanetSticks::NameOf(PlanetSticks::BindOf(Part))); })
				]
			];
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }

		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override
		{
			Listen();
			return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
		}

		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
		{
			if (bListening)
			{
				bListening = false;
				return FReply::Handled();
			}
			if (Event.IsRepeat() || (Event.GetKey() != EKeys::Enter && Event.GetKey() != EKeys::Gamepad_FaceButton_Bottom)) return FReply::Unhandled();
			Listen();
			return FReply::Handled();
		}

		virtual void OnFocusLost(const FFocusEvent&) override { bListening = false; }

		virtual void Tick(const FGeometry& Geometry, const double Now, const float Dt) override
		{
			SCompoundWidget::Tick(Geometry, Now, Dt);
			if (!bListening) return;
			const PlanetSticks::FBind Found = PlanetSticks::Moved();
			if (!Found.IsSet()) return;
			bListening = false;
			PlanetSticks::SetBind(Part, Found);
			FPlanetMenu::SaveSettings();
		}

	private:
		void Listen()
		{
			bListening = true;
			PlanetSticks::Watch();
		}

		PlanetSticks::EPart Part = PlanetSticks::EPart::Roll;
		bool bListening = false;
	};

	using FClick = TFunction<void()>;
	using FLabel = TFunction<FString()>;

	TSharedRef<STextBlock> Words(const FString& Line, int32 Size, const char* Style = "Regular", float Light = 1.f)
	{
		return SNew(STextBlock).Text(FText::FromString(Line)).Font(FCoreStyle::GetDefaultFontStyle(Style, Size))
			.ColorAndOpacity(FSlateColor(FLinearColor(Light, Light, Light)));
	}

	/** One entry: plain words that light up under the pointer or when the arrows reach them. */
	TSharedRef<SButton> Entry(FLabel Label, FClick Clicked, int32 Size = 14, TFunction<bool()> Chosen = nullptr)
	{
		TSharedRef<SButton> Made = SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(FMargin(0.f))
			.OnClicked_Lambda([Clicked]() { Clicked(); return FReply::Handled(); });
		const TWeakPtr<SButton> Weak = Made;
		auto Lit = [Weak]() { const TSharedPtr<SButton> B = Weak.Pin(); return B && (B->IsHovered() || B->HasKeyboardFocus()); };
		Made->SetContent(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(14.f, Size > 16 ? 8.f : 5.f))
			.BorderBackgroundColor_Lambda([Lit, Chosen]()
			{
				return Lit() ? FLinearColor(0.9f, 0.9f, 0.9f, 0.95f) : Chosen && Chosen() ? FLinearColor(0.16f, 0.32f, 0.62f, 0.9f) : FLinearColor(1.f, 1.f, 1.f, 0.05f);
			})
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", Size)).Text_Lambda([Label]() { return FText::FromString(Label()); })
					.ColorAndOpacity_Lambda([Lit]() { return FSlateColor(Lit() ? FLinearColor(0.02f, 0.02f, 0.02f) : FLinearColor::White); })
			]);
		return Made;
	}
	TSharedRef<SButton> Entry(const FString& Label, FClick Clicked, int32 Size = 14, TFunction<bool()> Chosen = nullptr)
	{
		return Entry(FLabel([Label]() { return Label; }), MoveTemp(Clicked), Size, MoveTemp(Chosen));
	}

	/** What a setting is called, then its choices side by side: the one in force is blue. */
	struct FChoice { FString Label; FClick Pick; TFunction<bool()> Chosen; };
	TSharedRef<SWidget> Choices(const FString& Label, const TArray<FChoice>& All)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(260.f)[Words(Label, 14)]];
		for (const FChoice& One : All) Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[Entry(One.Label, One.Pick, 14, One.Chosen)];
		return Row;
	}

	/** Goes back on Escape, B or the key of the menu, whatever has the focus inside. */
	class SPlanetMenuRoot : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPlanetMenuRoot) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, FClick InBack) { OnBack = MoveTemp(InBack); ChildSlot[Args._Content.Widget]; }
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
		{
			using namespace PlanetActions;
			const FKey K = Event.GetKey();
			if (K != EKeys::Escape && K != EKeys::Gamepad_FaceButton_Right && K != Key(EAct::Menu, false) && K != Key(EAct::Menu, true)) return FReply::Unhandled();
			// The menu lets go of this widget: nothing may follow.
			const FClick Then = OnBack;
			if (!Event.IsRepeat() && Then) Then();
			return FReply::Handled();
		}

	private:
		FClick OnBack;
	};

	/** The window as the player left it: fills the screen without a change of mode, or stands in a frame. */
	bool bWholeScreen = false;
	void FillScreen(UWorld* World, bool bWhole)
	{
		bWholeScreen = bWhole;
		FDisplayMetrics Screen;
		FSlateApplication::Get().GetDisplayMetrics(Screen);
		const FString Line = bWhole ? FString::Printf(TEXT("r.SetRes %dx%dwf"), Screen.PrimaryDisplayWidth, Screen.PrimaryDisplayHeight) : FString(TEXT("r.SetRes 1600x900w"));
		if (GEngine) GEngine->Exec(World, *Line);
	}

	void SetConsole(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* Found = IConsoleManager::Get().FindConsoleVariable(Name)) Found->Set(Value, ECVF_SetByConsole);
	}
	float GetConsole(const TCHAR* Name)
	{
		const IConsoleVariable* Found = IConsoleManager::Get().FindConsoleVariable(Name);
		return Found ? Found->GetFloat() : 0.f;
	}

	EVisibility WithSticks() { return PlanetSticks::Plugged().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; }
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
	FString Sticks;
	GConfig->GetString(TEXT("Planet"), TEXT("Sticks"), Sticks, GGameUserSettingsIni);
	PlanetSticks::LoadBinds(Sticks);
	float Mouse = 1.f, Pad = 1.f;
	GConfig->GetFloat(TEXT("Planet"), TEXT("MouseLook"), Mouse, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("Planet"), TEXT("PadLook"), Pad, GGameUserSettingsIni);
	PlanetKeys::SetLookScale(false, Mouse);
	PlanetKeys::SetLookScale(true, Pad);
	int32 Quality = int32(PlanetQuality::ELevel::Balanced);
	GConfig->GetInt(TEXT("Planet"), TEXT("Quality"), Quality, GGameUserSettingsIni);
	PlanetQuality::Apply(PlanetQuality::Clamped(Quality));
	bool bWhole = false;
	if (GConfig->GetBool(TEXT("Planet"), TEXT("WholeScreen"), bWhole, GGameUserSettingsIni) && bWhole && !GIsEditor) FillScreen(nullptr, true);
	int32 Flashes = 3;
	if (GConfig->GetInt(TEXT("Planet"), TEXT("Flashes"), Flashes, GGameUserSettingsIni)) SetConsole(TEXT("planet.Flashes"), float(Flashes));
}

void FPlanetMenu::SaveSettings()
{
	GConfig->SetString(TEXT("Planet"), TEXT("Bindings"), *PlanetKeys::SaveBindings(), GGameUserSettingsIni);
	GConfig->SetString(TEXT("Planet"), TEXT("Sticks"), *PlanetSticks::SaveBinds(), GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("Planet"), TEXT("MouseLook"), PlanetKeys::LookScale(false), GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("Planet"), TEXT("PadLook"), PlanetKeys::LookScale(true), GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("Quality"), int32(PlanetQuality::Current()), GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("VSync"), PlanetQuality::HasVSync() ? 1 : 0, GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("Fps"), ShowsRate() ? 1 : 0, GGameUserSettingsIni);
	GConfig->SetBool(TEXT("Planet"), TEXT("WholeScreen"), bWholeScreen, GGameUserSettingsIni);
	GConfig->SetInt(TEXT("Planet"), TEXT("Flashes"), FMath::RoundToInt32(GetConsole(TEXT("planet.Flashes"))), GGameUserSettingsIni);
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

bool FPlanetMenuWay::Back()
{
	if (Pages.Num() < 2) return false;
	Pages.Pop();
	return true;
}

EPlanetPage FPlanetMenu::PageNamed(const FString& Name)
{
	const TCHAR* const Names[] = { TEXT("main"), TEXT("pause"), TEXT("options"), TEXT("controls"), TEXT("world"), TEXT("picture") };
	static_assert(UE_ARRAY_COUNT(Names) == int32(EPlanetPage::Count), "one name for each page");
	for (int32 i = 0; i < int32(EPlanetPage::Count); ++i)
	{
		if (Name.Equals(Names[i], ESearchCase::IgnoreCase)) return EPlanetPage(i);
	}
	return EPlanetPage::Count;
}

void FPlanetMenu::Open(APlayerController* PC, EPlanetPage Home, int32 Seed, int32 RadiusKm, TFunction<void(int32, int32)> OnPlay)
{
	UGameViewportClient* Viewport = PC && PC->GetWorld() ? PC->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || IsOpen()) return;
	Player = PC;
	Current = Seed;
	CurrentKm = RadiusKm;
	Start = MoveTemp(OnPlay);
	Way.Begin(Home);
	bPaused = Home == EPlanetPage::Pause && UGameplayStatics::SetGamePaused(PC, true);

	// Laid out for a screen 1080 points high, and shrunk again where a page is taller: every entry stays in sight.
	Root = SNew(SPlanetMenuRoot, [this]() { Back(); })
	[
		SNew(SDPIScaler).DPIScale_Lambda([Weak = TWeakObjectPtr<APlayerController>(PC)]()
		{
			int32 Wide = 0, High = 0;
			if (const APlayerController* Of = Weak.Get()) Of->GetViewportSize(Wide, High);
			return High > 0 ? FMath::Clamp(High / 1080.f, 0.5f, 3.f) : 1.f;
		})
		[
			SAssignNew(Body, SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(96.f, 48.f)).VAlign(VAlign_Center)
				// The world shows behind the first page and the pause; a page of settings is read, not looked through.
				.BorderBackgroundColor_Lambda([this]() { return FLinearColor(0.f, 0.f, 0.f, Way.Now() <= EPlanetPage::Pause ? 0.45f : 0.82f); })
		]
	];
	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 100);
	Fill();
	// The mode of input is taken up later on, and takes the focus with it: it must be told the first entry, or no arrow works.
	PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Focus));
	PC->SetShowMouseCursor(true);
}

void FPlanetMenu::Show(EPlanetPage Page)
{
	if (!IsOpen() || Page >= EPlanetPage::Count) return;
	Way.Go(Page);
	Fill();
}

void FPlanetMenu::Back()
{
	if (Way.Back()) Fill();
	else if (Way.Home() == EPlanetPage::Pause) Close();
}

void FPlanetMenu::Fill()
{
	SeedBox.Reset();
	RadiusBox.Reset();
	Focus.Reset();
	TSharedRef<SWidget> Page = SNullWidget::NullWidget;
	switch (Way.Now())
	{
	case EPlanetPage::Main: Page = MainPage(false); break;
	case EPlanetPage::Pause: Page = MainPage(true); break;
	case EPlanetPage::Options: Page = OptionsPage(); break;
	case EPlanetPage::Controls: Page = ControlsPage(); break;
	case EPlanetPage::World: Page = WorldPage(); break;
	default: Page = PicturePage(); break;
	}
	Body->SetHAlign(HAlign_Left);
	Body->SetContent(SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[Page]);
	// The arrows, the cross and Enter work at once, without the mouse.
	if (Focus) FSlateApplication::Get().SetAllUserFocus(Focus, EFocusCause::Navigation);
}

namespace
{
	/** A title, then the lines of the page one under the other. */
	TSharedRef<SVerticalBox> Sheet(const TCHAR* Title, const TArray<TSharedRef<SWidget>>& Lines, float Gap = 6.f)
	{
		TSharedRef<SVerticalBox> Box = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 28.f)[Words(Title, 40, "Light")];
		for (const TSharedRef<SWidget>& Line : Lines) Box->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, Gap)[Line];
		return Box;
	}
}

TSharedRef<SWidget> FPlanetMenu::MainPage(bool bPause)
{
	TArray<TSharedRef<SWidget>> Lines;
	auto Add = [&](const TCHAR* Label, FClick Clicked) { Lines.Add(SNew(SBox).WidthOverride(360.f)[First(Entry(Label, MoveTemp(Clicked), 20))]); };
	const bool bFromPause = Way.Home() == EPlanetPage::Pause;
	if (bPause) Add(TEXT("Reprendre"), [this]() { Close(); });
	else Add(bFromPause ? TEXT("Continuer") : TEXT("Jouer"), [this]() { Close(); });
	if (!bPause) Add(TEXT("Nouveau monde"), [this]() { Show(EPlanetPage::World); });
	Add(TEXT("Options"), [this]() { Show(EPlanetPage::Options); });
	if (bPause) Add(TEXT("Menu principal"), [this]() { Show(EPlanetPage::Main); });
	Add(TEXT("Quitter le jeu"), [this]()
	{
		if (APlayerController* PC = Player.Get()) UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
	});
	Lines.Add(Words(FString::Printf(TEXT("Graine %d, rayon %d km"), Current, CurrentKm), 12, "Regular", 0.7f));
	return Sheet(bPause ? TEXT("Pause") : TEXT("Planète"), Lines);
}

TSharedRef<SWidget> FPlanetMenu::OptionsPage()
{
	TArray<TSharedRef<SWidget>> Lines;
	auto Add = [&](const TCHAR* Label, FClick Clicked) { Lines.Add(SNew(SBox).WidthOverride(360.f)[First(Entry(Label, MoveTemp(Clicked), 20))]); };
	Add(TEXT("Commandes"), [this]() { Show(EPlanetPage::Controls); });
	Add(TEXT("Monde"), [this]() { Show(EPlanetPage::World); });
	Add(TEXT("Graphismes"), [this]() { Show(EPlanetPage::Picture); });
	Add(TEXT("Retour"), [this]() { Back(); });
	return Sheet(TEXT("Options"), Lines);
}

TSharedRef<SWidget> FPlanetMenu::WorldPage()
{
	SeedBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(Current))).MinDesiredWidth(200.f).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14));
	RadiusBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(CurrentKm))).MinDesiredWidth(200.f).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14));
	auto Named = [](const TCHAR* Label, TSharedRef<SWidget> Box, TSharedRef<SWidget> After)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(260.f)[Words(Label, 14)]]
			+ SHorizontalBox::Slot().AutoWidth()[Box]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f)[After];
	};
	const TCHAR* const Weather = TEXT("planet.Weather");
	TArray<FChoice> Skies;
	const TCHAR* const Names[] = { TEXT("Naturelle"), TEXT("Clair"), TEXT("Pluie"), TEXT("Neige"), TEXT("Brouillard"), TEXT("Orage"), TEXT("Blizzard") };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Names); ++i)
	{
		const float Value = float(i - 1);
		Skies.Add({ Names[i], [Weather, Value]() { SetConsole(Weather, Value); }, [Weather, Value]() { return GetConsole(Weather) == Value; } });
	}
	const TCHAR* const Speed = TEXT("planet.TimeScale");
	TArray<FChoice> Days;
	for (const TPair<const TCHAR*, float>& One : { TPair<const TCHAR*, float>(TEXT("Arrêté"), 0.f), TPair<const TCHAR*, float>(TEXT("24 h"), 1.f / 30.f),
		TPair<const TCHAR*, float>(TEXT("48 min"), 1.f), TPair<const TCHAR*, float>(TEXT("12 min"), 4.f) })
	{
		const float Value = One.Value;
		Days.Add({ One.Key, [Speed, Value]() { SetConsole(Speed, Value); }, [Speed, Value]() { return FMath::IsNearlyEqual(GetConsole(Speed), Value, 1.0e-3f); } });
	}
	const TSharedRef<SWidget> Make = Entry(TEXT("Créer ce monde"), [this]()
	{
		Play(ReadSeed(SeedBox ? SeedBox->GetText().ToString() : FString(), Current), ReadRadiusKm(RadiusBox ? RadiusBox->GetText().ToString() : FString(), CurrentKm));
	}, 20);
	First(Make);
	return Sheet(TEXT("Monde"), {
		Words(TEXT("Nouveau monde : la même graine et le même rayon donnent toujours la même planète"), 12, "Regular", 0.7f),
		Named(TEXT("Graine"), SeedBox.ToSharedRef(), Entry(TEXT("Au hasard"), [this]()
		{
			if (SeedBox) SeedBox->SetText(FText::AsCultureInvariant(FString::FromInt(FMath::RandRange(1, 999999))));
		})),
		Named(TEXT("Rayon en km"), RadiusBox.ToSharedRef(), Words(TEXT("de 100 à 10 000"), 12, "Regular", 0.7f)),
		Make,
		Words(TEXT("Monde en cours : réglages valables jusqu’à la fin de la partie"), 12, "Regular", 0.7f),
		Choices(TEXT("Météo"), Skies),
		Choices(TEXT("Durée du jour"), Days),
		Entry(TEXT("Retour"), [this]() { Back(); }, 20) }, 9.f);
}

TSharedRef<SWidget> FPlanetMenu::PicturePage()
{
	TArray<FChoice> Levels;
	for (int32 i = 0; i < int32(PlanetQuality::ELevel::Count); ++i)
	{
		const PlanetQuality::ELevel Level = PlanetQuality::ELevel(i);
		Levels.Add({ PlanetQuality::Name(Level), [Level]() { PlanetQuality::Apply(Level); SaveSettings(); }, [Level]() { return PlanetQuality::Current() == Level; } });
	}
	auto OnOff = [](const TCHAR* Label, const TCHAR* On, const TCHAR* Off, TFunction<bool()> Is, TFunction<void(bool)> Set)
	{
		return Choices(Label, { { On, [Set]() { Set(true); }, Is }, { Off, [Set]() { Set(false); }, [Is]() { return !Is(); } } });
	};
	const TCHAR* const Flashes = TEXT("planet.Flashes");
	const TSharedRef<SWidget> Leave = Entry(TEXT("Retour"), [this]() { Back(); }, 20);
	First(Leave);
	return Sheet(TEXT("Graphismes"), {
		Choices(TEXT("Qualité de l’image"), Levels),
		OnOff(TEXT("Affichage"), TEXT("Plein écran"), TEXT("Fenêtre"), []() { return bWholeScreen; }, [this](bool bOn)
		{
			FillScreen(Player.IsValid() ? Player->GetWorld() : nullptr, bOn);
			SaveSettings();
		}),
		OnOff(TEXT("Synchro verticale"), TEXT("Oui"), TEXT("Non, images sans limite"), []() { return PlanetQuality::HasVSync(); }, [](bool bOn) { if (bOn != PlanetQuality::HasVSync()) ToggleVSync(); }),
		OnOff(TEXT("Images par seconde"), TEXT("Affichées"), TEXT("Masquées"), []() { return ShowsRate(); }, [](bool bOn) { ShowRate(bOn); }),
		OnOff(TEXT("Éclairs des orages"), TEXT("Oui"), TEXT("Non, tonnerre seul"), [Flashes]() { return GetConsole(Flashes) > 0.f; }, [Flashes](bool bOn) { SetConsole(Flashes, bOn ? 3.f : 0.f); SaveSettings(); }),
		Leave }, 9.f);
}

TSharedRef<SWidget> FPlanetMenu::ControlsPage()
{
	auto Layout = [](const TCHAR* Label, int32 Choice)
	{
		return FChoice{ Label, [Choice]()
		{
			PlanetKeys::Force(Choice);
			GConfig->SetInt(TEXT("Planet"), TEXT("Keyboard"), Choice, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}, [Choice]() { return PlanetKeys::ForcedLayout() == Choice; } };
	};

	// The keys the player may move, by their default (QWERTY) place.
	using PlanetActions::EAct;
	struct FAction { const TCHAR* Label; FKey Default; FKey Pad = EKeys::Invalid; EAct Act = EAct::Count; };
	auto Of = [](const TCHAR* Label, EAct Act) { return FAction{ Label, PlanetActions::Default(Act, false), PlanetActions::Default(Act, true), Act }; };
	const FAction Actions[] = {
		{ TEXT("Avancer"), EKeys::W }, { TEXT("Reculer"), EKeys::S }, { TEXT("Gauche"), EKeys::A }, { TEXT("Droite"), EKeys::D },
		Of(TEXT("Sauter / monter"), EAct::Jump), Of(TEXT("S’accroupir / descendre"), EAct::Crouch), Of(TEXT("Courir / pleine puissance"), EAct::Run),
		Of(TEXT("Monter à bord / descendre"), EAct::Use), Of(TEXT("Mode du vaisseau / phares / feu de camp"), EAct::Mode),
		Of(TEXT("Roulis à gauche"), EAct::RollLeft), Of(TEXT("Roulis à droite"), EAct::RollRight),
		Of(TEXT("Cap sur un astre"), EAct::Course), Of(TEXT("Vue du conducteur"), EAct::View),
		Of(TEXT("Vaisseau : phares ; à pied : lampe"), EAct::Lights), Of(TEXT("Vaisseau : hologramme"), EAct::Holo), Of(TEXT("Vaisseau : portée de la carte"), EAct::Range),
		Of(TEXT("Tenue"), EAct::Outfit), Of(TEXT("Objet en main"), EAct::Gear), Of(TEXT("Carte"), EAct::Map), Of(TEXT("Se laisser tomber"), EAct::Ragdoll), Of(TEXT("Aide"), EAct::Help), Of(TEXT("Menu"), EAct::Menu),
		Of(TEXT("FPS : afficher / masquer"), EAct::Rate), Of(TEXT("Synchro verticale"), EAct::Sync) };
	auto Title = [](const TCHAR* Label) { return SNew(SBox).WidthOverride(150.f)[Words(Label, 12, "Bold")]; };
	TSharedRef<SVerticalBox> Keys = SNew(SVerticalBox);
	Keys->AddSlot().AutoHeight().Padding(2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)[SNullWidget::NullWidget]
		+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[Title(TEXT("Clavier"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)[Title(TEXT("Manette Xbox"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)[SNew(SBox).Visibility_Static(&WithSticks)[Title(TEXT("Joystick"))]]
	];
	for (const FAction& Action : Actions)
	{
		Keys->AddSlot().AutoHeight().Padding(2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Words(Action.Label, 12)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[SNew(SBox).WidthOverride(150.f)[SNew(SPlanetKeyField).Default(Action.Default)]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(150.f)
				[
				Action.Pad.IsValid() ? StaticCastSharedRef<SWidget>(SNew(SPlanetKeyField).Default(Action.Pad)) 	: SNullWidget::NullWidget
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(150.f).Visibility_Static(&WithSticks)
				[
				Action.Act != EAct::Count && PlanetActions::DefaultStick(Action.Act).IsValid() ? StaticCastSharedRef<SWidget>(SNew(SPlanetKeyField).Default(PlanetActions::DefaultStick(Action.Act))) : SNullWidget::NullWidget
				]
			]
		];
	}
	auto Sensitivity = [](const FString& Label, bool bPad)
	{
		auto Step = [bPad](float By)
		{
			PlanetKeys::SetLookScale(bPad, FMath::RoundToFloat((PlanetKeys::LookScale(bPad) + By) * 10.f) / 10.f);
			SaveSettings();
		};
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Words(Label, 12)]
			+ SHorizontalBox::Slot().AutoWidth()[Entry(TEXT("−"), [Step]() { Step(-0.1f); })]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f)
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White))
					.Text_Lambda([bPad]() { return FText::AsNumber(PlanetKeys::LookScale(bPad)); })
			]
			+ SHorizontalBox::Slot().AutoWidth()[Entry(TEXT("+"), [Step]() { Step(0.1f); })];
	};

	// Joysticks: what is plugged in, and which axis does what. Seen as soon as one is there, even with the menu open.
	TSharedRef<SVerticalBox> Sticks = SNew(SVerticalBox);
	Sticks->AddSlot().AutoHeight().Padding(8.f)[Words(TEXT("Joystick"), 20, "Light")];
	Sticks->AddSlot().AutoHeight().Padding(8.f)
	[
		SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White)).Text_Lambda([]()
		{
			FString Line;
			for (const PlanetSticks::FDevice& Device : PlanetSticks::Plugged()) Line += (Line.IsEmpty() ? TEXT("") : TEXT("\n")) + Device.Name;
			return FText::FromString(Line);
		})
	];
	Sticks->AddSlot().AutoHeight().Padding(8.f)[Words(TEXT("Ouvrir une case, puis bouger l’axe à fond :\nà droite, vers soi, ou plein gaz"), 12)];
	for (int32 i = 0; i < int32(PlanetSticks::EPart::Count); ++i)
	{
		const PlanetSticks::EPart Part = PlanetSticks::EPart(i);
		Sticks->AddSlot().AutoHeight().Padding(8.f, 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Words(PlanetSticks::PartName(Part), 12)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 6.f, 0.f)[SNew(SBox).WidthOverride(130.f)[SNew(SPlanetAxisField).Part(Part)]]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).OnClicked_Lambda([Part]()
				{
					PlanetSticks::FBind Bind = PlanetSticks::BindOf(Part);
					if (!Bind.IsSet()) return FReply::Handled();
					Bind.bInvert = !Bind.bInvert;
					PlanetSticks::SetBind(Part, Bind);
					SaveSettings();
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 12)).ColorAndOpacity(FSlateColor(FLinearColor::White))
						.Text_Lambda([Part]() { return FText::FromString(PlanetSticks::BindOf(Part).bInvert ? TEXT("inversé") : TEXT("normal")); })
				]
			]
		];
	}
	const TSharedRef<SWidget> Leave = Entry(TEXT("Retour"), [this]() { Back(); }, 20);
	First(Leave);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 64.f, 0.f)
		[
			Sheet(TEXT("Commandes"), {
				Choices(TEXT("Disposition du clavier"), { Layout(TEXT("Système"), 0), Layout(TEXT("AZERTY"), 1), Layout(TEXT("QWERTY"), 2) }),
				SNew(SBox).WidthOverride(560.f)[Sensitivity(TEXT("Sensibilité de la souris"), false)],
				SNew(SBox).WidthOverride(560.f)[Sensitivity(TEXT("Sensibilité de la manette"), true)],
				Words(TEXT("Pour changer une touche : ouvrir sa case (clic, Entrée ou A),\npuis appuyer sur la touche ou le bouton voulu. Échap annule."), 12, "Regular", 0.7f),
				Entry(TEXT("Remettre les touches par défaut"), []() { PlanetKeys::ClearBindings(); PlanetSticks::ClearBinds(); SaveSettings(); }),
				SNew(SBox).Visibility_Static(&WithSticks)[Sticks],
				Leave }, 9.f)
		]
		+ SHorizontalBox::Slot().AutoWidth()[Keys];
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
		if (bPaused) UGameplayStatics::SetGamePaused(PC, false);
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	bPaused = false;
	Root.Reset();
	Body.Reset();
	Focus.Reset();
	SeedBox.Reset();
	RadiusBox.Reset();
}

void FPlanetMenu::Submit(const FString& Seed)
{
	if (IsOpen()) Play(ReadSeed(Seed, Current), CurrentKm);
}

void FPlanetMenu::Play(int32 Seed, int32 Km)
{
	const TFunction<void(int32, int32)> Then = Start;
	Close();
	if (Then) Then(Seed, Km);
}
