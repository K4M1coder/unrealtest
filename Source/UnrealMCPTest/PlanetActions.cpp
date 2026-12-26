#include "PlanetActions.h"
#include "PlanetKeys.h"
#include "PlanetSticks.h"

#include "GameFramework/PlayerController.h"

namespace
{
	struct FActionKeys { FKey Board; FKey Pad; };

	const FActionKeys& KeysOf(PlanetActions::EAct Act)
	{
		static const FActionKeys Table[] = {
			{ EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom },
			{ EKeys::C, EKeys::Gamepad_FaceButton_Right },
			{ EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick },
			{ EKeys::E, EKeys::Gamepad_FaceButton_Top },
			{ EKeys::F, EKeys::Gamepad_FaceButton_Left },
			{ EKeys::G, EKeys::Gamepad_DPad_Right },
			{ EKeys::V, EKeys::Gamepad_DPad_Left },
			{ EKeys::R, EKeys::Gamepad_RightThumbstick },
			{ EKeys::T, EKeys::Gamepad_DPad_Down },
			{ EKeys::O, EKeys::Gamepad_Special_Left },
			{ EKeys::N, EKeys::Invalid },
			{ EKeys::BackSpace, EKeys::Invalid },
			{ EKeys::I, EKeys::Invalid },
			{ EKeys::H, EKeys::Gamepad_DPad_Up },
			{ EKeys::F10, EKeys::Gamepad_Special_Right },
			{ EKeys::F7, EKeys::Invalid },
			{ EKeys::F6, EKeys::Invalid },
			{ EKeys::Z, EKeys::Gamepad_LeftShoulder },
			{ EKeys::X, EKeys::Gamepad_RightShoulder },
			{ EKeys::L, EKeys::Gamepad_DPad_Down },
			{ EKeys::J, EKeys::Gamepad_RightThumbstick },
			{ EKeys::K, EKeys::Gamepad_Special_Left },
			{ EKeys::B, EKeys::Gamepad_DPad_Right },
			{ EKeys::M, EKeys::Gamepad_RightShoulder } };
		static_assert(UE_ARRAY_COUNT(Table) == int32(PlanetActions::EAct::Count), "one line per action");
		return Table[int32(Act)];
	}

	FString NameOfKey(const FKey& Key)
	{
		static const TMap<FKey, FString> Names = {
			{ EKeys::SpaceBar, TEXT("Espace") }, { EKeys::LeftShift, TEXT("Maj") }, { EKeys::BackSpace, TEXT("Retour") },
			{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A") }, { EKeys::Gamepad_FaceButton_Right, TEXT("B") },
			{ EKeys::Gamepad_FaceButton_Left, TEXT("X") }, { EKeys::Gamepad_FaceButton_Top, TEXT("Y") },
			{ EKeys::Gamepad_LeftThumbstick, TEXT("Clic stick gauche") }, { EKeys::Gamepad_RightThumbstick, TEXT("Clic stick droit") },
			{ EKeys::Gamepad_LeftShoulder, TEXT("LB") }, { EKeys::Gamepad_RightShoulder, TEXT("RB") },
			{ EKeys::Gamepad_LeftTrigger, TEXT("LT") }, { EKeys::Gamepad_RightTrigger, TEXT("RT") },
			{ EKeys::Gamepad_DPad_Up, TEXT("Croix haut") }, { EKeys::Gamepad_DPad_Down, TEXT("Croix bas") },
			{ EKeys::Gamepad_DPad_Left, TEXT("Croix gauche") }, { EKeys::Gamepad_DPad_Right, TEXT("Croix droite") },
			{ EKeys::Gamepad_Special_Left, TEXT("Affichage") }, { EKeys::Gamepad_Special_Right, TEXT("Menu") } };
		if (!Key.IsValid()) return FString();
		if (const FString* Name = Names.Find(Key)) return *Name;
		return Key.GetDisplayName(false).ToString();
	}

	PlanetActions::EHand Holding = PlanetActions::EHand::Board;
}

FString PlanetActions::NameOf(const FKey& Key) { return NameOfKey(Key); }

FKey PlanetActions::Default(EAct Act, bool bPad)
{
	return bPad ? KeysOf(Act).Pad : KeysOf(Act).Board;
}

FKey PlanetActions::Key(EAct Act, bool bPad)
{
	const FKey From = Default(Act, bPad);
	return From.IsValid() ? PlanetKeys::Localize(From) : From;
}

FKey PlanetActions::DefaultStick(EAct Act)
{
	// Trigger, thumb, then by how often it is needed; most sticks have twelve.
	static const EAct Order[] = { EAct::Run, EAct::Mode, EAct::Jump, EAct::Crouch, EAct::View, EAct::Course, EAct::Use, EAct::Lights, EAct::Holo, EAct::Range, EAct::Help, EAct::Menu };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Order); ++i) if (Order[i] == Act) return PlanetSticks::ButtonKey(0, i);
	return EKeys::Invalid;
}

FKey PlanetActions::StickKey(EAct Act)
{
	const FKey From = DefaultStick(Act);
	return From.IsValid() ? PlanetKeys::Localize(From) : From;
}

bool PlanetActions::Applies(EAct Act, bool bShip)
{
	switch (Act)
	{
	case EAct::Lights: case EAct::Holo: case EAct::Range: case EAct::Course:
	case EAct::RollLeft: case EAct::RollRight: return bShip;
	case EAct::Outfit: case EAct::Ragdoll: case EAct::Orbit: case EAct::Gear: case EAct::Map: return !bShip;
	default: return true;
	}
}

bool PlanetActions::Pressed(const APlayerController* PC, EAct Act, bool bShip)
{
	if (const FKey Button = StickKey(Act); Button.IsValid() && PC->WasInputKeyJustPressed(Button)) return true;
	for (const bool bPad : { false, true })
	{
		if (bPad && !Applies(Act, bShip)) continue;
		const FKey Wanted = Key(Act, bPad);
		if (Wanted.IsValid() && PC->WasInputKeyJustPressed(Wanted)) return true;
	}
	return false;
}

bool PlanetActions::LampPressed(const APlayerController* PC)
{
	return Pressed(PC, EAct::Lights) || PC->WasInputKeyJustPressed(Key(EAct::RollLeft, true));
}

void PlanetActions::Watch(const APlayerController* PC)
{
	static const FKey Buttons[] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left,
		EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftThumbstick,
		EKeys::Gamepad_RightThumbstick, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left,
		EKeys::Gamepad_DPad_Right, EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right };
	bool bPad = false;
	for (const FKey& Button : Buttons) bPad |= PC->IsInputKeyDown(Button);
	for (const FKey& Axis : { EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY,
		EKeys::Gamepad_LeftTriggerAxis, EKeys::Gamepad_RightTriggerAxis })
	{
		bPad |= FMath::Abs(PC->GetInputAnalogKeyState(Axis)) > 0.4f;
	}
	if (bPad) Holding = EHand::Pad;
	else if (PlanetSticks::Touched()) Holding = EHand::Stick;
	else if (PC->WasInputKeyJustPressed(EKeys::AnyKey)) Holding = EHand::Board;
}

void PlanetActions::UsePad(bool bPad) { Holding = bPad ? EHand::Pad : EHand::Board; }
bool PlanetActions::UsesPad() { return Holding == EHand::Pad; }
void PlanetActions::Use(EHand Hand) { Holding = Hand; }
PlanetActions::EHand PlanetActions::InHand() { return Holding; }

FString PlanetActions::Label(EAct Act)
{
	// What a joystick has no button for stays on the keyboard.
	if (const FKey Button = StickKey(Act); Holding == EHand::Stick && Button.IsValid()) return NameOfKey(Button);
	return NameOfKey(Key(Act, Holding == EHand::Pad));
}

FString PlanetActions::Prompt(EAct Act, const TCHAR* What)
{
	const FString Button = Label(Act);
	return Button.IsEmpty() ? FString(What) : Button + TEXT("  ") + What;
}

FString PlanetActions::HelpText(EPlace Place)
{
	struct FLine { EAct Act; const TCHAR* What; };
	static const TArray<FLine> Places[] = {
		{ { EAct::Run, TEXT("courir") }, { EAct::Jump, TEXT("sauter, grimper") }, { EAct::Crouch, TEXT("s’accroupir, glisser en courant") },
			{ EAct::Use, TEXT("monter dans un véhicule, ramasser") }, { EAct::Gear, TEXT("hache, arc, canne à pêche, mains libres") }, { EAct::Mode, TEXT("feu de camp") },
			{ EAct::Lights, TEXT("lampe torche") }, { EAct::Ragdoll, TEXT("se laisser tomber") }, { EAct::Outfit, TEXT("changer de tenue") },
			{ EAct::Map, TEXT("carte") }, { EAct::Orbit, TEXT("vue d’orbite") }, { EAct::NewPlanet, TEXT("nouvelle planète") }, { EAct::Home, TEXT("retour au départ") } },
		{ { EAct::Run, TEXT("nager vite") }, { EAct::Jump, TEXT("remonter") }, { EAct::Crouch, TEXT("plonger") }, { EAct::Use, TEXT("monter à bord") } },
		{ { EAct::Jump, TEXT("frein à main") }, { EAct::Run, TEXT("accélérer plus") }, { EAct::Mode, TEXT("phares") }, { EAct::View, TEXT("vue du conducteur") }, { EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("monter") }, { EAct::Crouch, TEXT("descendre") }, { EAct::Run, TEXT("pleine puissance") },
			{ EAct::Mode, TEXT("phares") }, { EAct::View, TEXT("vue du pilote") },
			{ EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("monter") }, { EAct::Crouch, TEXT("descendre") }, { EAct::Run, TEXT("pousser") } },
		{ { EAct::Jump, TEXT("monter") }, { EAct::Crouch, TEXT("descendre, se poser") }, { EAct::Run, TEXT("pleine puissance") }, { EAct::Mode, TEXT("passer en vol six axes") },
			{ EAct::Course, TEXT("cap sur l’astre visé") }, { EAct::View, TEXT("vue du pilote") },
			{ EAct::Lights, TEXT("phares") }, { EAct::Holo, TEXT("hologramme (cockpit)") }, { EAct::Range, TEXT("portée de la carte (cockpit)") }, { EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("pousser vers le haut") }, { EAct::Crouch, TEXT("pousser vers le bas") }, { EAct::RollLeft, TEXT("roulis à gauche") }, { EAct::RollRight, TEXT("roulis à droite") },
			{ EAct::Run, TEXT("postcombustion") }, { EAct::Mode, TEXT("passer en VTOL") }, { EAct::Course, TEXT("cap sur l’astre visé") }, { EAct::View, TEXT("vue du pilote") },
			{ EAct::Lights, TEXT("phares") }, { EAct::Holo, TEXT("hologramme (cockpit)") }, { EAct::Range, TEXT("portée de la carte (cockpit)") },
			{ EAct::Use, TEXT("descendre") } },
		{ { EAct::Run, TEXT("accélérer plus") }, { EAct::Mode, TEXT("phares") }, { EAct::View, TEXT("vue du pilote") }, { EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("cabrer") }, { EAct::Crouch, TEXT("piquer") }, { EAct::Run, TEXT("pleine puissance") }, { EAct::Mode, TEXT("phares") },
			{ EAct::View, TEXT("vue du pilote") }, { EAct::Use, TEXT("descendre") } },
		{ { EAct::Use, TEXT("ouvrir ou ranger le parachute") }, { EAct::Ragdoll, TEXT("se laisser tomber") } } };
	static_assert(UE_ARRAY_COUNT(Places) == int32(EPlace::Count), "one help per place");
	TArray<FString> Lines;
	const bool bPad = Holding == EHand::Pad;
	const bool bAboard = Place != EPlace::Foot && Place != EPlace::Water && Place != EPlace::Space && Place != EPlace::Fall;
	const bool bStick = Holding == EHand::Stick && bAboard;
	const bool bShip = Place == EPlace::Vtol || Place == EPlace::Ship;
	const bool bWheels = Place == EPlace::Road || Place == EPlace::Boat;
	auto Say = [&Lines](const TCHAR* With, const TCHAR* What) { Lines.Add(FString(With) + TEXT("  ") + What); };
	if (bPad)
	{
		Say(TEXT("Stick gauche"), bWheels ? TEXT("tourner") : Place == EPlace::Plane ? TEXT("virer ; vers soi, cabrer") : Place == EPlace::Air ? TEXT("avancer, reculer, tourner")
			: bShip ? TEXT("avancer, reculer, glisser de côté") : Place == EPlace::Fall ? TEXT("virer ; vers soi, freiner ; en avant, piquer") : TEXT("se déplacer"));
		if (bAboard) Say(TEXT("RT / LT"), bWheels ? TEXT("accélérer / freiner, reculer") : Place == EPlace::Plane ? TEXT("gaz / ralentir") : TEXT("monter / descendre"));
	}
	else if (bStick)
	{
		const bool bGas = PlanetSticks::BindOf(PlanetSticks::EPart::Gas).IsSet();
		Say(TEXT("Joystick"), bWheels ? (bGas ? TEXT("tourner") : TEXT("tourner, avancer, freiner")) : Place == EPlace::Plane ? TEXT("virer ; vers soi, cabrer") : Place == EPlace::Air ? TEXT("avancer, reculer, tourner")
			: Place == EPlace::Vtol ? TEXT("avancer, reculer, glisser de côté") : TEXT("tangage et roulis"));
		if (bWheels && bGas) Say(TEXT("Pédales"), TEXT("accélérer, freiner"));
		if (bShip) Say(TEXT("Torsion ou palonnier"), Place == EPlace::Vtol ? TEXT("tourner sur place") : TEXT("lacet"));
		if (PlanetSticks::BindOf(PlanetSticks::EPart::Lever).IsSet()) Say(TEXT("Manette des gaz"), Place == EPlace::Air || Place == EPlace::Vtol ? TEXT("monter, descendre ; au milieu, tenir") : Place == EPlace::Plane ? TEXT("vitesse") : TEXT("avancer"));
		if (Place == EPlace::Ship) Say(TEXT("Chapeau"), TEXT("glisser de côté, monter, descendre"));
	}
	else
	{
		// Moving about: the four letters as they are printed on this board.
		const auto Letter = [](const FKey& K) { return PlanetKeys::Localize(K).GetDisplayName(false).ToString(); };
		Say(*(Letter(EKeys::W) + TEXT(" ") + Letter(EKeys::A) + TEXT(" ") + Letter(EKeys::S) + TEXT(" ") + Letter(EKeys::D)),
			bShip ? TEXT("avancer, reculer, glisser de côté") : bAboard ? TEXT("conduire") : TEXT("se déplacer"));
	}
	if (bShip && !bStick) Say(bPad ? TEXT("Stick droit") : TEXT("Souris"), Place == EPlace::Vtol ? TEXT("tourner sur place, regarder") : TEXT("lacet et tangage"));
	if (bShip && Holding == EHand::Board) Say(TEXT("Clic droit tenu"), TEXT("regarder autour"));
	for (const FLine& Line : Places[int32(Place)])
	{
		// Said above, better than by a button.
		if (bPad && bAboard && Place != EPlace::Road && (Line.Act == EAct::Jump || Line.Act == EAct::Crouch)) continue;
		const FString Button = Label(bPad && bAboard && !bShip && Line.Act == EAct::Run ? EAct::RollRight : bPad && Place == EPlace::Foot && Line.Act == EAct::Lights ? EAct::RollLeft : Line.Act);
		if (!Button.IsEmpty()) Lines.Add(Button + TEXT("  ") + Line.What);
	}
	for (const FLine& Line : { FLine{ EAct::Info, TEXT("informations") }, FLine{ EAct::Rate, TEXT("afficher ou masquer les FPS") }, FLine{ EAct::Sync, TEXT("synchronisation verticale") }, FLine{ EAct::Menu, TEXT("menu et réglages") }, FLine{ EAct::Help, TEXT("afficher ou masquer cette aide") } })
	{
		if (!Label(Line.Act).IsEmpty()) Lines.Add(Prompt(Line.Act, Line.What));
	}
	return FString::Join(Lines, TEXT("\n"));
}
