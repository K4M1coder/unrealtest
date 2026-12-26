#include "PlanetMenu.h"
#include "PlanetShape.h"
#include "PlanetKeys.h"
#include "PlanetActions.h"
#include "PlanetSticks.h"
#include "PlanetQuality.h"
#include "PlanetSettings.h"
#include "PlanetBoot.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Engine/UserInterfaceSettings.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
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

	const FLinearColor Accent(0.16f, 0.42f, 0.85f, 1.f);
	const FLinearColor Amber(1.f, 0.62f, 0.18f, 1.f);

	/** A panel with soft corners and a thin edge: every page and every question is laid on this one. */
	const FSlateBrush* Panel()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor(0.012f, 0.016f, 0.022f, 0.9f), 8.f, FLinearColor(1.f, 1.f, 1.f, 0.10f), 1.f);
		return &Brush;
	}

	/** One setting: its name, its value between two arrows. Left and right change it, whatever moves through the menu. */
	class SPlanetRow : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPlanetRow) {}
			SLATE_ARGUMENT(const PlanetSettings::FSetting*, Setting)
			SLATE_ARGUMENT(TFunction<void()>, Reached)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Setting = Args._Setting;
			Reached = Args._Reached;
			auto Arrow = [this](const TCHAR* Sign, int32 By)
			{
				return SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").IsFocusable(false).ContentPadding(FMargin(14.f, 6.f))
					.OnClicked_Lambda([this, By]() { FSlateApplication::Get().SetAllUserFocus(AsShared(), EFocusCause::Mouse); Turn(By, true); return FReply::Handled(); })
					[
						SNew(STextBlock).Text(FText::FromString(Sign)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity_Lambda([this]() { return FSlateColor(Ink(IsLit() ? 1.f : 0.35f)); })
					];
			};
			ChildSlot
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(FMargin(16.f, 1.f, 4.f, 1.f))
					.BorderBackgroundColor_Lambda([this]() { return IsLit() ? FLinearColor(0.16f, 0.42f, 0.85f, 0.38f) : FLinearColor(1.f, 1.f, 1.f, 0.035f); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(Setting->Label)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity_Lambda([this]() { return FSlateColor(Ink(1.f)); })
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("au redémarrage"))).Font(FCoreStyle::GetDefaultFontStyle("Italic", 12)).ColorAndOpacity(FSlateColor(Amber))
							.Visibility_Lambda([this]() { return Setting->bRestart ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					]
					+ SHorizontalBox::Slot().AutoWidth()[Arrow(TEXT("<"), -1)]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBox).WidthOverride(270.f)
						[
							SNew(STextBlock).Justification(ETextJustify::Center).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity_Lambda([this]() { return FSlateColor(Ink(1.f)); })
								.Text_Lambda([this]() { return FText::FromString(Shown()); })
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()[Arrow(TEXT(">"), 1)]
				]
			];
		}

		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& Event) override
		{
			if (Reached) Reached();
			return FReply::Handled();
		}
		virtual void OnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			SCompoundWidget::OnMouseEnter(Geometry, Event);
			if (Reached) Reached();
		}
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse); }
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
		{
			if (Event.GetKey() != EKeys::Enter && Event.GetKey() != EKeys::SpaceBar && Event.GetKey() != EKeys::Gamepad_FaceButton_Bottom) return FReply::Unhandled();
			if (!Event.IsRepeat()) Turn(1, true);
			return FReply::Handled();
		}
		virtual FNavigationReply OnNavigation(const FGeometry& Geometry, const FNavigationEvent& Event) override
		{
			const EUINavigation Way = Event.GetNavigationType();
			if (Way != EUINavigation::Left && Way != EUINavigation::Right) return SCompoundWidget::OnNavigation(Geometry, Event);
			Turn(Way == EUINavigation::Right ? 1 : -1, false);
			return FNavigationReply::Stop();
		}

	private:
		bool IsLit() const { return IsHovered() || HasKeyboardFocus(); }
		bool IsLive() const { return !Setting->Live || Setting->Live(); }
		FLinearColor Ink(float Share) const { return FLinearColor(1.f, 1.f, 1.f, IsLive() ? Share : 0.3f * Share); }
		FString Shown() const
		{
			const TArray<PlanetSettings::FChoice> Choices = Setting->Choices();
			const int32 Now = PlanetSettings::IndexOf(Choices, Setting->Get());
			return Choices.IsValidIndex(Now) ? Choices[Now].Label : FString(TEXT("—"));
		}
		void Turn(int32 By, bool bRound)
		{
			if (!IsLive()) return;
			const TArray<PlanetSettings::FChoice> Choices = Setting->Choices();
			const int32 Now = PlanetSettings::IndexOf(Choices, Setting->Get()), Next = PlanetSettings::Step(Now, By, Choices.Num(), bRound);
			if (Choices.IsValidIndex(Next) && Next != Now) PlanetSettings::Choose(*Setting, Choices[Next].Value);
		}

		const PlanetSettings::FSetting* Setting = nullptr;
		TFunction<void()> Reached;
	};

	/** Goes back on Escape, B or the key of the menu, whatever has the focus inside. */
	class SPlanetMenuRoot : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPlanetMenuRoot) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args, FClick InBack, TFunction<void(int32)> InBeside)
		{
			OnBack = MoveTemp(InBack);
			OnBeside = MoveTemp(InBeside);
			ChildSlot[Args._Content.Widget];
		}
		/** Which hand holds the menu decides the names of the keys at the bottom. */
		virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override
		{
			PlanetActions::UsePad(Event.GetKey().IsGamepadKey());
			return FReply::Unhandled();
		}
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override
		{
			using namespace PlanetActions;
			const FKey K = Event.GetKey();
			const int32 By = K == EKeys::PageDown || K == EKeys::Gamepad_RightShoulder ? 1 : K == EKeys::PageUp || K == EKeys::Gamepad_LeftShoulder ? -1 : 0;
			if (By != 0)
			{
				if (!Event.IsRepeat() && OnBeside) OnBeside(By);
				return FReply::Handled();
			}
			if (K != EKeys::Escape && K != EKeys::Gamepad_FaceButton_Right && K != Key(EAct::Menu, false) && K != Key(EAct::Menu, true)) return FReply::Unhandled();
			// The menu lets go of this widget: nothing may follow.
			const FClick Then = OnBack;
			if (!Event.IsRepeat() && Then) Then();
			return FReply::Handled();
		}

	private:
		FClick OnBack;
		TFunction<void(int32)> OnBeside;
	};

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
	PlanetSettings::Load();
	FString Bindings, Sticks;
	GConfig->GetString(TEXT("Planet"), TEXT("Bindings"), Bindings, GGameUserSettingsIni);
	PlanetKeys::LoadBindings(Bindings);
	GConfig->GetString(TEXT("Planet"), TEXT("Sticks"), Sticks, GGameUserSettingsIni);
	PlanetSticks::LoadBinds(Sticks);
}

void FPlanetMenu::SaveSettings()
{
	GConfig->SetString(TEXT("Planet"), TEXT("Bindings"), *PlanetKeys::SaveBindings(), GGameUserSettingsIni);
	GConfig->SetString(TEXT("Planet"), TEXT("Sticks"), *PlanetSticks::SaveBinds(), GGameUserSettingsIni);
	PlanetSettings::Save();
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

void FPlanetMenuWay::Go(EPlanetPage Page)
{
	if (Pages.IsEmpty() || Pages.Last() == Page) return;
	if (Pages.Num() > 1 && IsTab(Page) && IsTab(Pages.Last())) Pages.Pop();
	Pages.Add(Page);
}

EPlanetPage FPlanetMenuWay::Beside(EPlanetPage Page, int32 By)
{
	if (!IsTab(Page)) return Page;
	const int32 First = int32(EPlanetPage::World), Count = int32(EPlanetPage::Count) - First;
	return EPlanetPage(First + ((int32(Page) - First + By) % Count + Count) % Count);
}

bool FPlanetMenuWay::Back()
{
	if (Pages.Num() < 2) return false;
	Pages.Pop();
	return true;
}

EPlanetPage FPlanetMenu::PageNamed(const FString& Name)
{
	if (Name.Equals(TEXT("options"), ESearchCase::IgnoreCase)) return EPlanetPage::Picture;
	const TCHAR* const Names[] = { TEXT("main"), TEXT("pause"), TEXT("world"), TEXT("picture"), TEXT("display"), TEXT("sound"), TEXT("controls"), TEXT("keys") };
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
	Root = SNew(SPlanetMenuRoot, [this]() { Back(); }, [this](int32 By) { Beside(By); })
	[
		SNew(SDPIScaler).DPIScale_Lambda([Weak = TWeakObjectPtr<APlayerController>(PC)]()
		{
			int32 Wide = 0, High = 0;
			if (const APlayerController* Of = Weak.Get()) Of->GetViewportSize(Wide, High);
			if (High <= 0) return 1.f;
			// The layer of the viewport has already grown with the screen: that part is taken out, or a 4K screen counts twice.
			const float Layer = GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(Wide, High));
			return FMath::Clamp(FMath::Min(High / 1080.f, Wide / 1560.f), 0.35f, 4.f) / FMath::Max(Layer, 0.1f);
		})
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f)
				.BorderBackgroundColor_Lambda([this]() { return FLinearColor(0.f, 0.f, 0.f, FPlanetMenuWay::IsTab(Way.Now()) ? 0.6f : 0.3f); })
			[
				SNew(SBox).WidthOverride(1480.f).HeightOverride(960.f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SBorder).BorderImage(Panel()).Padding(0.f)[SAssignNew(Body, SBox)]]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SAssignNew(Asking, SBox)]
				]
			]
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

void FPlanetMenu::Beside(int32 By)
{
	if (IsOpen() && !Asking->GetVisibility().IsVisible()) Show(FPlanetMenuWay::Beside(Way.Now(), By));
}

void FPlanetMenu::Back()
{
	if (!IsOpen()) return;
	if (Asking->GetVisibility().IsVisible())
	{
		// Escape before the question is "later": it is not asked again for the same choice.
		Postponed = Awaited();
		if (!bLeaving)
		{
			Fill();
			return;
		}
	}
	else if (FPlanetMenuWay::IsTab(Way.Now()) && !Awaited().IsEmpty() && Awaited() != Postponed)
	{
		AskRestart();
		bLeaving = true;
		return;
	}
	if (Way.Back()) Fill();
	else if (Way.Home() == EPlanetPage::Pause) Close();
}

FString FPlanetMenu::Awaited()
{
	FString Out;
	for (const PlanetSettings::FSetting* One : PlanetSettings::Waiting()) Out += FString(One->Key) + TEXT("=") + One->Get() + TEXT(";");
	return Out;
}

void FPlanetMenu::Fill()
{
	SeedBox.Reset();
	RadiusBox.Reset();
	Focus.Reset();
	InHand = nullptr;
	Asking->SetVisibility(EVisibility::Collapsed);
	Body->SetEnabled(true);
	const EPlanetPage Now = Way.Now();
	const TSharedRef<SWidget> Page = !FPlanetMenuWay::IsTab(Now) ? HomePage(Now == EPlanetPage::Pause) : Now == EPlanetPage::Keys ? KeysPage() : SettingsPage(Now);
	Body->SetContent(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Header()]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(40.f, 26.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Top)[Page]]
		+ SVerticalBox::Slot().AutoHeight()[Footer()]);
	// The arrows, the cross and Enter work at once, without the mouse.
	if (Focus) FSlateApplication::Get().SetAllUserFocus(Focus, EFocusCause::Navigation);
}

namespace
{
	const TCHAR* TitleOf(EPlanetPage Page)
	{
		static const TCHAR* const Titles[] = { TEXT("Menu principal"), TEXT("Pause"), TEXT("Monde"), TEXT("Graphismes"), TEXT("Affichage"), TEXT("Son"), TEXT("Commandes"), TEXT("Touches") };
		static_assert(UE_ARRAY_COUNT(Titles) == int32(EPlanetPage::Count), "one title for each page");
		return Titles[int32(Page)];
	}

	TSharedRef<SWidget> Band(TSharedRef<SWidget> Inside)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.045f)).Padding(FMargin(40.f, 0.f))[Inside];
	}
}

TSharedRef<SWidget> FPlanetMenu::Header()
{
	const EPlanetPage Now = Way.Now();
	const bool bTab = FPlanetMenuWay::IsTab(Now);
	// Where one is and where Back leads, read from left to right.
	const FString Path = !bTab ? FString(TEXT("Planète")) : FString::Printf(TEXT("%s  ›  Options"), TitleOf(Way.Home()));
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 20.f, 0.f, 0.f)[Words(Path, 13, "Regular", 0.6f)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, bTab ? 8.f : 18.f)[Words(TitleOf(Now), 32, "Light")];
	if (!bTab) return Band(Box);
	TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	auto Hint = [&](const TCHAR* Pad, const TCHAR* Keyboard)
	{
		Tabs->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 16.f, 4.f)
			[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.55f))).Text_Lambda([Pad, Keyboard]() { return FText::FromString(PlanetActions::UsesPad() ? Pad : Keyboard); })];
	};
	Hint(TEXT("LB"), TEXT("Page préc."));
	for (int32 i = int32(EPlanetPage::World); i < int32(EPlanetPage::Count); ++i)
	{
		const EPlanetPage Page = EPlanetPage(i);
		const bool bHere = Page == Now;
		// Not for the arrows: they stay in the page, the band has its own keys.
		TSharedRef<SButton> Tab = SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").IsFocusable(false).ContentPadding(0.f).OnClicked_Lambda([this, Page]() { Show(Page); return FReply::Handled(); });
		const TWeakPtr<SButton> Weak = Tab;
		Tab->SetContent(SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(16.f, 8.f, 16.f, 8.f)
			[
				SNew(STextBlock).Text(FText::FromString(TitleOf(Page))).Font(FCoreStyle::GetDefaultFontStyle(bHere ? "Bold" : "Regular", 16))
					.ColorAndOpacity_Lambda([bHere, Weak]() { const TSharedPtr<SButton> B = Weak.Pin(); return FSlateColor(FLinearColor(1.f, 1.f, 1.f, bHere || (B && B->IsHovered()) ? 1.f : 0.6f)); })
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).HeightOverride(4.f)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(bHere ? Accent : FLinearColor::Transparent)]
			]);
		Tabs->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)[Tab];
	}
	Hint(TEXT("RB"), TEXT("Page suiv."));
	Box->AddSlot().AutoHeight()[Tabs];
	return Band(Box);
}

TSharedRef<SWidget> FPlanetMenu::Footer()
{
	const EPlanetPage Now = Way.Now();
	const bool bTab = FPlanetMenuWay::IsTab(Now), bRows = bTab && Now != EPlanetPage::Keys;
	const bool bMayLeave = bTab || Now == EPlanetPage::Pause || Way.Home() != Now;
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.65f))).Text_Lambda([bTab, bRows, bMayLeave]()
			{
				const bool bPad = PlanetActions::UsesPad();
				FString Line = bPad ? TEXT("Croix ou stick : se déplacer") : TEXT("Haut, bas : se déplacer");
				if (bRows) Line += bPad ? TEXT("     Gauche, droite : changer") : TEXT("     Gauche, droite : changer");
				Line += bPad ? TEXT("     A : choisir") : TEXT("     Entrée : choisir");
				if (bMayLeave) Line += bPad ? TEXT("     B : retour") : TEXT("     Échap : retour");
				return FText::FromString(Line);
			})
		];
	if (bTab)
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(SBox).Visibility_Lambda([]() { return PlanetSettings::Waiting().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
				[Entry(TEXT("Redémarrer pour appliquer"), [this]() { AskRestart(); }, 14, []() { return true; })]
		];
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)[Entry(Now == EPlanetPage::Keys ? TEXT("Touches par défaut") : TEXT("Valeurs par défaut"), [Now]()
		{
			if (Now != EPlanetPage::Keys) PlanetSettings::Reset(PlanetSettings::ETab(int32(Now) - int32(EPlanetPage::World)));
			else { PlanetKeys::ClearBindings(); PlanetSticks::ClearBinds(); SaveSettings(); }
		})];
	}
	if (bMayLeave) Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 0.f, 0.f)[Entry(TEXT("Retour"), [this]() { Back(); })];
	return Band(SNew(SBox).HeightOverride(64.f).VAlign(VAlign_Center)[Row]);
}

void FPlanetMenu::AskRestart()
{
	bLeaving = false;
	const TArray<const PlanetSettings::FSetting*> Waiting = PlanetSettings::Waiting();
	if (Waiting.IsEmpty()) return;
	FString Names;
	for (const PlanetSettings::FSetting* One : Waiting)
	{
		const TArray<PlanetSettings::FChoice> Choices = One->Choices();
		const int32 Now = PlanetSettings::IndexOf(Choices, One->Get());
		Names += FString::Printf(TEXT("%s%s : %s"), Names.IsEmpty() ? TEXT("") : TEXT("\n"), One->Label, Choices.IsValidIndex(Now) ? *Choices[Now].Label : TEXT("—"));
	}
	TSharedRef<SButton> Now = Entry(TEXT("Redémarrer maintenant"), [this]() { Restart(); }, 16);
	Asking->SetContent(SNew(SBorder).BorderImage(Panel()).Padding(FMargin(44.f, 34.f))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Words(TEXT("Redémarrer le jeu ?"), 26, "Light")]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[Words(Names, 16)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 26.f)
			[Words(TEXT("Ce réglage ne s’applique qu’au démarrage. Le jeu se ferme, se relance et reprend\nsur la même planète, au point d’arrivée : votre position n’est pas gardée."), 14, "Regular", 0.75f)]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Now]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f)[Entry(TEXT("Plus tard"), [this]() { Back(); }, 16)]
			+ SHorizontalBox::Slot().AutoWidth()[Entry(TEXT("Annuler le changement"), [this]() { PlanetSettings::Forget(); Fill(); }, 16)]
		]
	]);
	Body->SetEnabled(false);
	Asking->SetVisibility(EVisibility::Visible);
	FSlateApplication::Get().SetAllUserFocus(Now, EFocusCause::Navigation);
}

void FPlanetMenu::Restart()
{
	APlayerController* PC = Player.Get();
	if (PC && PlanetBoot::Relaunch(Current, CurrentKm)) UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
}

TSharedRef<SWidget> FPlanetMenu::HomePage(bool bPause)
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto Add = [&](const TCHAR* Label, FClick Clicked) { List->AddSlot().AutoHeight().Padding(0.f, 5.f)[SNew(SBox).WidthOverride(460.f)[First(Entry(Label, MoveTemp(Clicked), 20))]]; };
	const bool bFromPause = Way.Home() == EPlanetPage::Pause;
	Add(bPause ? TEXT("Reprendre") : bFromPause ? TEXT("Continuer") : TEXT("Jouer"), [this]() { Close(); });
	if (!bPause) Add(TEXT("Nouveau monde"), [this]() { Show(EPlanetPage::World); });
	Add(TEXT("Options"), [this]() { Show(EPlanetPage::Picture); });
	if (bPause) Add(TEXT("Menu principal"), [this]() { Show(EPlanetPage::Main); });
	Add(TEXT("Quitter le jeu"), [this]()
	{
		if (APlayerController* PC = Player.Get()) UKismetSystemLibrary::QuitGame(PC, PC, EQuitPreference::Quit, false);
	});
	const TSharedRef<SWidget> About = Words(FString::Printf(TEXT("Graine %d\nRayon %d km\n\n%s"), Current, CurrentKm, bPause ? TEXT("Le jeu est arrêté.") : TEXT("La même graine et le même rayon donnent\ntoujours la même planète.")), 16, "Regular", 0.8f);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[List]
		+ SHorizontalBox::Slot().AutoWidth().Padding(64.f, 10.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[Words(TEXT("Monde en cours"), 20, "Light")]
			+ SVerticalBox::Slot().AutoHeight()[About]
		];
}

TSharedRef<SWidget> FPlanetMenu::NewWorld()
{
	SeedBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(Current))).MinDesiredWidth(200.f).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15));
	RadiusBox = SNew(SEditableTextBox).Text(FText::AsCultureInvariant(FString::FromInt(CurrentKm))).MinDesiredWidth(200.f).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15));
	auto Named = [](const TCHAR* Label, TSharedRef<SWidget> Box, TSharedRef<SWidget> After)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)[SNew(SBox).WidthOverride(260.f)[Words(Label, 15)]]
			+ SHorizontalBox::Slot().AutoWidth()[Box]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f)[After];
	};
	const TSharedRef<SWidget> Make = Entry(TEXT("Créer ce monde"), [this]()
	{
		Play(ReadSeed(SeedBox ? SeedBox->GetText().ToString() : FString(), Current), ReadRadiusKm(RadiusBox ? RadiusBox->GetText().ToString() : FString(), CurrentKm));
	}, 18);
	First(Make);
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[Words(TEXT("Nouveau monde"), 20, "Light")]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f)[Named(TEXT("Graine"), SeedBox.ToSharedRef(), Entry(TEXT("Au hasard"), [this]()
		{
			if (SeedBox) SeedBox->SetText(FText::AsCultureInvariant(FString::FromInt(FMath::RandRange(1, 999999))));
		}))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f)[Named(TEXT("Rayon en km"), RadiusBox.ToSharedRef(), Words(TEXT("de 100 à 10 000"), 13, "Regular", 0.7f))]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 10.f, 0.f, 34.f)[Make]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[Words(TEXT("Monde en cours, jusqu’à la fin de la partie"), 20, "Light")];
}

TSharedRef<SWidget> FPlanetMenu::SettingsPage(EPlanetPage Page)
{
	const PlanetSettings::ETab Tab = PlanetSettings::ETab(int32(Page) - int32(EPlanetPage::World));
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	if (Page == EPlanetPage::World) Rows->AddSlot().AutoHeight()[NewWorld()];
	for (const PlanetSettings::FSetting& One : PlanetSettings::All())
	{
		if (One.Tab != Tab) continue;
		if (!InHand) InHand = &One;
		Rows->AddSlot().AutoHeight().Padding(0.f, 3.f)[First(SNew(SPlanetRow).Setting(&One).Reached([this, Which = &One]() { InHand = Which; }))];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(890.f)[Rows]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(44.f, 4.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(440.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Light", 20)).ColorAndOpacity(FSlateColor(FLinearColor::White)).Text_Lambda([this]() { return FText::FromString(InHand ? InHand->Label : TEXT("")); })
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).ColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.8f))).WrapTextAt(430.f)
						.Text_Lambda([this]() { return FText::FromString(InHand ? InHand->Help : TEXT("")); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f)
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).ColorAndOpacity(FSlateColor(Amber)).WrapTextAt(430.f)
						.Text(FText::FromString(TEXT("Demande de redémarrer le jeu. En quittant les options, il propose de le faire pour vous.")))
						.Visibility_Lambda([this]() { return InHand && InHand->bRestart ? EVisibility::Visible : EVisibility::Collapsed; })
				]
			]
		];
}

TSharedRef<SWidget> FPlanetMenu::KeysPage()
{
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
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[SNew(SBox).WidthOverride(150.f)[First(SNew(SPlanetKeyField).Default(Action.Default))]]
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
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(890.f)[Keys]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(44.f, 4.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(440.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[Words(TEXT("Changer une touche"), 20, "Light")]
				+ SVerticalBox::Slot().AutoHeight()[Words(TEXT("Ouvrir sa case (clic, Entrée ou A), puis appuyer sur\nla touche ou le bouton voulu. Échap annule."), 14, "Regular", 0.8f)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 26.f, 0.f, 0.f)[SNew(SBox).Visibility_Static(&WithSticks)[Sticks]]
			]
		];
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
	Asking.Reset();
	InHand = nullptr;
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
