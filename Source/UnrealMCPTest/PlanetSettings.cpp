#include "PlanetSettings.h"
#include "PlanetBoot.h"
#include "PlanetKeys.h"
#include "PlanetQuality.h"

#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace
{
	using namespace PlanetSettings;
	const TCHAR* const Section = TEXT("Planet");

	float ViewWish = 90.f;
	int32 Loudness = 100;
	int32 BrightWish = 0;
	bool bWholeScreen = false;
	FString WindowWish = TEXT("1600x900");
	FString ScreenWish;   // empty: the main one
	bool bReading = false;   // the file is being read: the window moves once, at the end

	IConsoleVariable* Console(const TCHAR* Name) { return IConsoleManager::Get().FindConsoleVariable(Name); }
	FString Read(const TCHAR* Name)
	{
		const IConsoleVariable* Found = Console(Name);
		return Found ? FString::SanitizeFloat(Found->GetFloat(), 0) : FString();
	}
	void Write(const TCHAR* Name, const FString& Value)
	{
		if (IConsoleVariable* Found = Console(Name)) Found->Set(*Value, ECVF_SetByConsole);
	}

	TFunction<TArray<FChoice>()> List(TArray<FChoice> Fixed) { return [Fixed = MoveTemp(Fixed)]() { return Fixed; }; }
	TArray<FChoice> YesNo(const TCHAR* Yes = TEXT("Oui"), const TCHAR* No = TEXT("Non")) { return { { No, TEXT("0") }, { Yes, TEXT("1") } }; }

	/** A setting that is one console variable. */
	FSetting Switch(const TCHAR* Key, ETab Tab, const TCHAR* Label, const TCHAR* Help, const TCHAR* Variable, TArray<FChoice> Choices, const TCHAR* Default)
	{
		FSetting Out;
		Out.Key = Key; Out.Tab = Tab; Out.Label = Label; Out.Help = Help; Out.Default = Default;
		Out.Choices = List(MoveTemp(Choices));
		Out.Get = [Variable]() { return Read(Variable); };
		Out.Set = [Variable](const FString& Value) { Write(Variable, Value); };
		return Out;
	}

	/** One line of the quality, which the player may set apart from the rest. */
	FSetting Detail(const TCHAR* Key, int32 Row, const TCHAR* Label, const TCHAR* Help)
	{
		FSetting Out;
		Out.Key = Key; Out.Tab = ETab::Picture; Out.Label = Label; Out.Help = Help;
		Out.Default = FString::FromInt(PlanetQuality::Same(Row, PlanetQuality::ELevel::Balanced));
		Out.Choices = [Row]()
		{
			// Two levels may ask the same of the engine: one choice, not two.
			TArray<int32> Levels;
			for (int32 i = 0; i < int32(PlanetQuality::ELevel::Count); ++i) Levels.AddUnique(PlanetQuality::Same(Row, PlanetQuality::ELevel(i)));
			static const TCHAR* const Two[] = { TEXT("Simple"), TEXT("Complet") };
			static const TCHAR* const Three[] = { TEXT("Bas"), TEXT("Moyen"), TEXT("Haut") };
			TArray<FChoice> Made;
			for (int32 i = 0; i < Levels.Num(); ++i) Made.Add({ Levels.Num() > 2 ? Three[i] : Two[i], FString::FromInt(Levels[i]) });
			return Made;
		};
		Out.Get = [Row]() { return FString::FromInt(PlanetQuality::Same(Row, PlanetQuality::Picked(Row))); };
		Out.Set = [Row](const FString& Value) { PlanetQuality::Pick(Row, PlanetQuality::Clamped(FCString::Atoi(*Value))); };
		return Out;
	}

	TArray<FMonitorInfo> Screens()
	{
		FDisplayMetrics Desk;
		if (FSlateApplication::IsInitialized()) FSlateApplication::Get().GetDisplayMetrics(Desk);
		// Left to right, as they stand on the desk.
		Desk.MonitorInfo.Sort([](const FMonitorInfo& A, const FMonitorInfo& B) { return A.DisplayRect.Left < B.DisplayRect.Left; });
		return Desk.MonitorInfo;
	}
	const FMonitorInfo* ScreenOf(const TArray<FMonitorInfo>& All, const FString& Id)
	{
		const FMonitorInfo* Found = Id.IsEmpty() ? nullptr : All.FindByPredicate([&](const FMonitorInfo& One) { return One.ID == Id; });
		if (!Found) Found = All.FindByPredicate([](const FMonitorInfo& One) { return One.bIsPrimary; });
		return Found ? Found : All.IsEmpty() ? nullptr : &All[0];
	}

	/** Puts the window where the player wants it: the whole of a screen without a change of mode, or a frame in the middle of it. */
	void Place()
	{
		if (bReading || GIsEditor || !GEngine || !GEngine->GameViewport) return;
		const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow();
		const TArray<FMonitorInfo> All = Screens();
		const FMonitorInfo* Screen = ScreenOf(All, ScreenWish);
		if (!Window || !Screen) return;
		const FPlatformRect& Whole = Screen->DisplayRect;
		const FPlatformRect& Free = Screen->WorkArea;
		FString Wide, High;
		WindowWish.Split(TEXT("x"), &Wide, &High);
		// The frame and its title take some room as well.
		const FIntPoint Size(FMath::Clamp(FCString::Atoi(*Wide), 640, FMath::Max(640, Free.Right - Free.Left - 16)), FMath::Clamp(FCString::Atoi(*High), 360, FMath::Max(360, Free.Bottom - Free.Top - 48)));
		// Out of the whole screen first. The engine gives the window the size of the screen but leaves it where it stands: it goes to the corner.
		if (Window->GetWindowMode() != EWindowMode::Windowed) GEngine->Exec(nullptr, *FString::Printf(TEXT("r.SetRes %dx%dw"), Size.X, Size.Y));
		Window->MoveWindowTo(bWholeScreen ? FVector2D(Whole.Left, Whole.Top) : FVector2D((Free.Left + Free.Right - Size.X) / 2, (Free.Top + Free.Bottom - Size.Y) / 2));
		GEngine->Exec(nullptr, bWholeScreen ? *FString::Printf(TEXT("r.SetRes %dx%dwf"), Whole.Right - Whole.Left, Whole.Bottom - Whole.Top)
			: *FString::Printf(TEXT("r.SetRes %dx%dw"), Size.X, Size.Y));
	}

	void Hear()
	{
		if (!GEngine) return;
		if (FAudioDeviceHandle Device = GEngine->GetMainAudioDevice()) Device->SetTransientPrimaryVolume(Loudness / 100.f);
	}

	TArray<FChoice> Numbers(float From, float To, float By, const TCHAR* Unit, float Shown = 1.f)
	{
		TArray<FChoice> Out;
		const int32 Count = FMath::RoundToInt32((To - From) / By) + 1;
		for (int32 i = 0; i < Count; ++i)
		{
			const float Value = FMath::RoundToFloat((From + By * i) * 1000.f) / 1000.f;
			Out.Add({ FString::SanitizeFloat(FMath::RoundToFloat(Value * Shown * 100.f) / 100.f, 0).Replace(TEXT("."), TEXT(",")) + Unit, FString::SanitizeFloat(Value, 0) });
		}
		return Out;
	}

	TArray<FSetting> Make()
	{
		TArray<FSetting> Out;
		auto Own = [&](const TCHAR* Key, ETab Tab, const TCHAR* Label, const TCHAR* Help, TFunction<TArray<FChoice>()> Choices, const TCHAR* Default, TFunction<FString()> Get, TFunction<void(const FString&)> Set) -> FSetting&
		{
			FSetting& One = Out.AddDefaulted_GetRef();
			One.Key = Key; One.Tab = Tab; One.Label = Label; One.Help = Help; One.Choices = MoveTemp(Choices); One.Default = Default;
			One.Get = MoveTemp(Get); One.Set = MoveTemp(Set);
			return One;
		};

		// The world being played.
		Out.Add(Switch(TEXT("Weather"), ETab::World, TEXT("Météo"), TEXT("Le temps qu’il fait autour de vous. « Naturelle » suit le climat du lieu et la saison."), TEXT("planet.Weather"),
			{ { TEXT("Naturelle"), TEXT("-1") }, { TEXT("Clair"), TEXT("0") }, { TEXT("Pluie"), TEXT("1") }, { TEXT("Neige"), TEXT("2") }, { TEXT("Brouillard"), TEXT("3") }, { TEXT("Orage"), TEXT("4") }, { TEXT("Blizzard"), TEXT("5") } }, TEXT("-1")));
		Out.Last().bKept = false;
		Out.Add(Switch(TEXT("Day"), ETab::World, TEXT("Durée du jour"), TEXT("Le temps que met la planète à tourner sur elle-même. Les orbites suivent la même allure."), TEXT("planet.TimeScale"),
			{ { TEXT("Arrêtée"), TEXT("0") }, { TEXT("24 h"), TEXT("0.0333") }, { TEXT("48 min"), TEXT("1") }, { TEXT("12 min"), TEXT("4") } }, TEXT("1")));
		Out.Last().bKept = false;

		// The picture.
		Own(TEXT("Quality"), ETab::Picture, TEXT("Qualité"), TEXT("Règle d’un coup toutes les lignes jusqu’à « Feuillages et cheveux ». Fluide vise 60 images par seconde ; Qualité est faite pour regarder et photographier."),
			[]()
			{
				TArray<FChoice> Levels;
				for (int32 i = 0; i < int32(PlanetQuality::ELevel::Count); ++i) Levels.Add({ PlanetQuality::Name(PlanetQuality::ELevel(i)), FString::FromInt(i) });
				if (PlanetQuality::IsMixed()) Levels.Add({ TEXT("Personnalisée"), TEXT("mixed") });
				return Levels;
			}, TEXT("1"),
			[]() { return PlanetQuality::IsMixed() ? FString(TEXT("mixed")) : FString::FromInt(int32(PlanetQuality::Current())); },
			[](const FString& Value) { if (Value.IsNumeric()) PlanetQuality::Apply(PlanetQuality::Clamped(FCString::Atoi(*Value))); });
		Own(TEXT("Resolution"), ETab::Picture, TEXT("Définition du rendu"), TEXT("Part de la définition de l’écran réellement dessinée ; Unreal (TSR) reconstruit le reste. Plus bas : plus d’images par seconde, un peu moins net. Le jeu peut descendre encore quand la carte ne suit plus."),
			[]() { return TArray<FChoice>{ { TEXT("50 %"), TEXT("50") }, { TEXT("60 %"), TEXT("60") }, { TEXT("67 %"), TEXT("66.7") }, { TEXT("75 %"), TEXT("75") }, { TEXT("85 %"), TEXT("85") }, { TEXT("100 %"), TEXT("100") } }; }, TEXT("66.7"),
			[]() { return FString::SanitizeFloat(FMath::RoundToDouble(PlanetQuality::Resolution() * 10.0) / 10.0, 0); }, [](const FString& Value) { PlanetQuality::SetResolution(FCString::Atod(*Value)); });
		Out.Add(Detail(TEXT("Light"), 1, TEXT("Lumière indirecte"), TEXT("La lumière que le sol, les parois et les feuilles se renvoient (Lumen).")));
		Out.Add(Detail(TEXT("Edges"), 2, TEXT("Lissage des contours"), TEXT("Finesse avec laquelle l’image est reconstruite d’une image à l’autre : bords des feuilles, herbes lointaines.")));
		Out.Add(Detail(TEXT("Shadows"), 3, TEXT("Finesse des ombres"), TEXT("Netteté des ombres du soleil. Une des lignes les plus chères en forêt.")));
		Out.Add(Detail(TEXT("Shapes"), 4, TEXT("Finesse des formes"), TEXT("Taille des plus petits triangles dessinés sur les rochers, les arbres et les engins (Nanite).")));
		Out.Add(Detail(TEXT("CloudShade"), 5, TEXT("Ombres des nuages"), TEXT("Les nuages assombrissent le sol et la mer en passant.")));
		Out.Add(Detail(TEXT("Leaves"), PlanetQuality::Leaves, TEXT("Feuillages et cheveux"), TEXT("Découpe des feuilles au loin, distance où le vent agite les plantes, cheveux en mèches ou brin par brin. Se voit sur les plantes qui apparaissent ensuite.")));
		Out.Add(Switch(TEXT("Relief"), ETab::Picture, TEXT("Relief du sol"), TEXT("Cailloux, sable et feuilles mortes ont une épaisseur près de vous."), TEXT("planet.Relief"), YesNo(), TEXT("1")));
		Out.Add(Switch(TEXT("Blur"), ETab::Picture, TEXT("Flou de mouvement"), TEXT("Ce qui bouge vite laisse une traînée, comme à la caméra. Sans flou, l’image est plus nette en tournant la tête."), TEXT("r.MotionBlurQuality"),
			{ { TEXT("Non"), TEXT("0") }, { TEXT("Oui"), TEXT("3") } }, TEXT("3")));
		Own(TEXT("Dust"), ETab::Picture, TEXT("Poussières et pollen"), TEXT("Poussière soulevée, embruns, neige soufflée, pollen et feuilles portés par le vent."), List(YesNo()), TEXT("1"),
			[]() { return Read(TEXT("planet.Drift")); }, [](const FString& Value) { Write(TEXT("planet.Drift"), Value); Write(TEXT("planet.Motes"), Value); });
		Out.Add(Switch(TEXT("VehicleFx"), ETab::Picture, TEXT("Effets des engins"), TEXT("Jets, poussière, gerbes d’eau et neige projetées par les engins."), TEXT("planet.VehicleFx"), YesNo(), TEXT("1")));
		Own(TEXT("Cloth"), ETab::Picture, TEXT("Cheveux et tissus animés"), TEXT("Les cheveux, les capes et les écharpes bougent avec vous et avec le vent."), List(YesNo()), TEXT("1"),
			[]() { return Read(TEXT("planet.Cloth")); }, [](const FString& Value) { Write(TEXT("planet.Cloth"), Value); Write(TEXT("planet.HairSimulation"), Value); });
		Out.Add(Switch(TEXT("Caustics"), ETab::Picture, TEXT("Lumière sous l’eau"), TEXT("Les vagues dessinent un filet de lumière sur le fond et des rayons dans l’eau."), TEXT("planet.Caustics"), YesNo(), TEXT("1")));
		Out.Add(Switch(TEXT("Flashes"), ETab::Picture, TEXT("Éclairs des orages"), TEXT("Trois éclairs par seconde au plus. À couper en cas de sensibilité aux lumières vives : le tonnerre reste."), TEXT("planet.Flashes"),
			{ { TEXT("Non, tonnerre seul"), TEXT("0") }, { TEXT("Oui"), TEXT("3") } }, TEXT("3")));

		// The screen.
		Own(TEXT("Screen"), ETab::Display, TEXT("Écran"), TEXT("L’écran sur lequel le jeu s’affiche, compté de gauche à droite sur le bureau."),
			[]()
			{
				TArray<FChoice> Made;
				int32 Number = 0;
				for (const FMonitorInfo& One : Screens())
				{
					Made.Add({ FString::Printf(TEXT("%d : %d × %d%s"), ++Number, One.DisplayRect.Right - One.DisplayRect.Left, One.DisplayRect.Bottom - One.DisplayRect.Top, One.bIsPrimary ? TEXT(" (principal)") : TEXT("")), One.ID });
				}
				return Made;
			}, TEXT(""),
			[]() { const TArray<FMonitorInfo> All = Screens(); const FMonitorInfo* One = ScreenOf(All, ScreenWish); return One ? One->ID : FString(); },
			[](const FString& Value) { ScreenWish = Value; Place(); }).Live = []() { return Screens().Num() > 1; };
		Own(TEXT("WholeScreen"), ETab::Display, TEXT("Affichage"), TEXT("Plein écran sans bord : on passe aux autres fenêtres sans attendre."), List({ { TEXT("Fenêtre"), TEXT("False") }, { TEXT("Plein écran"), TEXT("True") } }), TEXT("False"),
			[]() { return FString(bWholeScreen ? TEXT("True") : TEXT("False")); }, [](const FString& Value) { bWholeScreen = Value.ToBool(); Place(); });
		Own(TEXT("Window"), ETab::Display, TEXT("Taille de la fenêtre"), TEXT("Réduite si l’écran est plus petit. En plein écran, l’image prend la définition de l’écran."),
			List({ { TEXT("1280 × 720"), TEXT("1280x720") }, { TEXT("1600 × 900"), TEXT("1600x900") }, { TEXT("1920 × 1080"), TEXT("1920x1080") }, { TEXT("2560 × 1440"), TEXT("2560x1440") }, { TEXT("3200 × 1800"), TEXT("3200x1800") } }), TEXT("1600x900"),
			[]() { return WindowWish; }, [](const FString& Value) { WindowWish = Value; if (!bWholeScreen) Place(); }).Live = []() { return !bWholeScreen; };
		Own(TEXT("VSync"), ETab::Display, TEXT("Synchro verticale"), TEXT("Chaque image attend l’écran : jamais coupée en deux, jamais plus d’images que l’écran n’en montre."), List(YesNo()), TEXT("1"),
			[]() { return FString(PlanetQuality::HasVSync() ? TEXT("1") : TEXT("0")); }, [](const FString& Value) { PlanetQuality::SetVSync(Value.ToBool()); });
		Out.Add(Switch(TEXT("MaxRate"), ETab::Display, TEXT("Images par seconde, au plus"), TEXT("Une limite repose la carte graphique et réduit le bruit et la chaleur."), TEXT("t.MaxFPS"),
			{ { TEXT("Sans limite"), TEXT("0") }, { TEXT("30"), TEXT("30") }, { TEXT("60"), TEXT("60") }, { TEXT("90"), TEXT("90") }, { TEXT("120"), TEXT("120") }, { TEXT("144"), TEXT("144") }, { TEXT("165"), TEXT("165") }, { TEXT("240"), TEXT("240") } }, TEXT("0")));
		Out.Add(Switch(TEXT("Fps"), ETab::Display, TEXT("Compteur d’images"), TEXT("Images par seconde et réglages en cours, en haut de l’écran. Une touche le montre et le cache en jeu."), TEXT("planet.Fps"), { { TEXT("Masqué"), TEXT("0") }, { TEXT("Affiché"), TEXT("1") } }, TEXT("1")));
		Own(TEXT("Bright"), ETab::Display, TEXT("Luminosité"), TEXT("À régler dans l’ombre d’un sous-bois : les troncs doivent rester lisibles sans que le noir devienne gris."), []()
			{
				TArray<FChoice> Made;
				for (int32 i = -4; i <= 4; ++i) Made.Add({ i ? FString::Printf(TEXT("%+d"), i) : FString(TEXT("Normale")), FString::FromInt(i) });
				return Made;
			}, TEXT("0"),
			[]() { return FString::FromInt(BrightWish); }, [](const FString& Value) { BrightWish = FMath::Clamp(FCString::Atoi(*Value), -4, 4); if (GEngine) GEngine->DisplayGamma = 2.2f + 0.2f * BrightWish; });
		Own(TEXT("View"), ETab::Display, TEXT("Champ de vision"), TEXT("Plus large : on voit davantage sur les côtés, et tout paraît plus loin. S’applique à pied, en engin et en cabine."), []() { return Numbers(70.f, 110.f, 5.f, TEXT("°")); }, TEXT("90"),
			[]() { return FString::SanitizeFloat(ViewWish, 0); }, [](const FString& Value) { ViewWish = FMath::Clamp(FCString::Atof(*Value), 60.f, 120.f); });
		FSetting& Card = Own(TEXT("Adapter"), ETab::Display, TEXT("Carte graphique"), TEXT("La carte qui dessine le jeu. « Automatique » prend la plus puissante."),
			[]()
			{
				static const TArray<PlanetBoot::FAdapter> Cards = PlanetBoot::Adapters();
				TArray<FChoice> Made{ { TEXT("Automatique"), TEXT("") } };
				for (const PlanetBoot::FAdapter& One : Cards) Made.Add({ FString::Printf(TEXT("%s, %.0f Go"), *One.Name.Replace(TEXT("(R)"), TEXT("")).Replace(TEXT("(TM)"), TEXT("")), One.MemoryMb / 1024.f), One.Name });
				return Made;
			}, TEXT(""), []() { return PlanetBoot::Wanted(); }, [](const FString& Value) { PlanetBoot::Want(Value); });
		Card.bRestart = true;

		// The sound.
		Own(TEXT("Volume"), ETab::Sound, TEXT("Volume général"), TEXT("Le volume de tous les sons du jeu."), []() { return Numbers(0.f, 100.f, 5.f, TEXT(" %")); }, TEXT("100"),
			[]() { return FString::FromInt(Loudness); }, [](const FString& Value) { Loudness = FMath::Clamp(FCString::Atoi(*Value), 0, 100); Hear(); });
		Own(TEXT("Behind"), ETab::Sound, TEXT("Son en arrière-plan"), TEXT("Le jeu reste audible quand une autre fenêtre est devant."), List(YesNo()), TEXT("0"),
			[]() { return FString(FApp::GetUnfocusedVolumeMultiplier() > 0.f ? TEXT("1") : TEXT("0")); }, [](const FString& Value) { FApp::SetUnfocusedVolumeMultiplier(Value.ToBool() ? 1.f : 0.f); });

		// The controls; the keys themselves have their own page.
		Own(TEXT("Keyboard"), ETab::Controls, TEXT("Disposition du clavier"), TEXT("Les déplacements gardent la même place sous la main : ZQSD en AZERTY, WASD en QWERTY."), List({ { TEXT("Celle de Windows"), TEXT("0") }, { TEXT("AZERTY"), TEXT("1") }, { TEXT("QWERTY"), TEXT("2") } }), TEXT("0"),
			[]() { return FString::FromInt(PlanetKeys::ForcedLayout()); }, [](const FString& Value) { PlanetKeys::Force(FCString::Atoi(*Value)); });
		for (const bool bPad : { false, true })
		{
			Own(bPad ? TEXT("PadLook") : TEXT("MouseLook"), ETab::Controls, bPad ? TEXT("Sensibilité de la manette") : TEXT("Sensibilité de la souris"), bPad ? TEXT("Vitesse à laquelle le stick droit tourne la vue et oriente les engins.") : TEXT("Vitesse à laquelle la souris tourne la vue et oriente les engins."),
				[]() { return Numbers(PlanetKeys::MinLookScale, PlanetKeys::MaxLookScale, 0.1f, TEXT("")); }, TEXT("1"),
				[bPad]() { return FString::SanitizeFloat(FMath::RoundToFloat(PlanetKeys::LookScale(bPad) * 10.f) / 10.f, 0); }, [bPad](const FString& Value) { PlanetKeys::SetLookScale(bPad, FCString::Atof(*Value)); });
			Own(bPad ? TEXT("PadInvert") : TEXT("MouseInvert"), ETab::Controls, bPad ? TEXT("Manette : haut et bas inversés") : TEXT("Souris : haut et bas inversés"), TEXT("Pousser vers l’avant fait regarder vers le bas, à pied et autour des voitures. Le pilotage ne change pas."),
				List(YesNo()), TEXT("0"), [bPad]() { return FString(PlanetKeys::LookInverted(bPad) ? TEXT("1") : TEXT("0")); }, [bPad](const FString& Value) { PlanetKeys::InvertLook(bPad, Value.ToBool()); });
		}
		return Out;
	}
}

static FAutoConsoleCommand PlanetWindow(TEXT("planet.Window"), TEXT("Writes where the window of the game stands and how large it is."), FConsoleCommandDelegate::CreateLambda([]()
{
	const TSharedPtr<SWindow> Window = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
#if PLATFORM_WINDOWS
	// What Windows itself says: Slate may keep the place the window had before it filled the screen.
	RECT Real{};
	if (Window && Window->GetNativeWindow() && GetWindowRect(static_cast<HWND>(Window->GetNativeWindow()->GetOSWindowHandle()), &Real))
		UE_LOG(LogTemp, Display, TEXT("Window for the system: from %d, %d to %d, %d"), int32(Real.left), int32(Real.top), int32(Real.right), int32(Real.bottom));
#endif
	if (Window) UE_LOG(LogTemp, Display, TEXT("Window at %s, %s, %s"), *Window->GetPositionInScreen().ToString(), *Window->GetClientSizeInScreen().ToString(), Window->GetWindowMode() == EWindowMode::Windowed ? TEXT("in a frame") : TEXT("whole screen"));
}));

const TArray<PlanetSettings::FSetting>& PlanetSettings::All()
{
	static const TArray<FSetting> Made = Make();
	return Made;
}

const PlanetSettings::FSetting* PlanetSettings::Find(const TCHAR* Key)
{
	return All().FindByPredicate([Key](const FSetting& One) { return FCString::Stricmp(One.Key, Key) == 0; });
}

int32 PlanetSettings::IndexOf(const TArray<FChoice>& Choices, const FString& Value)
{
	const bool bNumber = Value.IsNumeric();
	return Choices.IndexOfByPredicate([&](const FChoice& One)
	{
		return One.Value == Value || (bNumber && One.Value.IsNumeric() && FMath::IsNearlyEqual(FCString::Atof(*One.Value), FCString::Atof(*Value), 1.0e-3f));
	});
}

int32 PlanetSettings::Step(int32 From, int32 By, int32 Count, bool bRound)
{
	if (Count <= 0) return INDEX_NONE;
	if (From < 0) return By > 0 ? 0 : Count - 1;
	return bRound ? ((From + By) % Count + Count) % Count : FMath::Clamp(From + By, 0, Count - 1);
}

void PlanetSettings::Choose(const FSetting& Setting, const FString& Value)
{
	Setting.Set(Value);
	if (Setting.bKept && !FApp::IsUnattended()) Save();
}

void PlanetSettings::Load()
{
	TGuardValue<bool> Reading(bReading, true);
	bool bPlaced = false;
	for (const FSetting& One : All())
	{
		if (!One.bKept || One.bRestart) continue;
		FString Value;
		const bool bThere = GConfig->GetString(Section, One.Key, Value, GGameUserSettingsIni);
		// The details not in the file keep what the quality, read before them, gave them.
		if (!bThere && Find(TEXT("Quality")) != &One && One.Tab == ETab::Picture && IndexOf(One.Choices(), One.Get()) != INDEX_NONE) continue;
		bPlaced |= bThere && (FCString::Strcmp(One.Key, TEXT("WholeScreen")) == 0 || FCString::Strcmp(One.Key, TEXT("Window")) == 0);
		Value.TrimStartAndEndInline();
		One.Set(bThere && IndexOf(One.Choices(), Value) != INDEX_NONE ? Value : One.Default);
	}
	// A size asked for on the command line (measurements, films) wins over the player's.
	int32 Named = 0;
	const TCHAR* Line = FCommandLine::Get();
	bReading = false;
	if (bPlaced && !FParse::Value(Line, TEXT("ResX="), Named) && !FParse::Param(Line, TEXT("windowed"))) Place();
}

void PlanetSettings::Save()
{
	for (const FSetting& One : All())
	{
		if (!One.bKept || One.bRestart) continue;
		FString Value = One.Get();
		if (One.Key == Find(TEXT("Quality"))->Key) Value = FString::FromInt(int32(PlanetQuality::Current()));
		GConfig->SetString(Section, One.Key, *Value, GGameUserSettingsIni);
	}
	GConfig->Flush(false, GGameUserSettingsIni);
}

void PlanetSettings::Reset(ETab Tab)
{
	for (const FSetting& One : All()) if (One.Tab == Tab) One.Set(One.Default);
	if (!FApp::IsUnattended()) Save();
}

TArray<const PlanetSettings::FSetting*> PlanetSettings::Waiting()
{
	TArray<const FSetting*> Out;
	for (const FSetting& One : All()) if (One.bRestart && One.Get() != PlanetBoot::AtStart()) Out.Add(&One);
	return Out;
}

void PlanetSettings::Forget()
{
	for (const FSetting* One : Waiting()) One->Set(PlanetBoot::AtStart());
}

float PlanetSettings::WidenView(float Fov)
{
	if (FMath::IsNearlyEqual(ViewWish, 90.f)) return Fov;
	// The tangent is what the picture shows: a cockpit at 70 degrees widens as much as the view on foot.
	return FMath::Clamp(FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f)) * FMath::Tan(FMath::DegreesToRadians(ViewWish * 0.5f)))), 5.f, 150.f);
}
