#include "PlanetActions.h"
#include "PlanetKeys.h"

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
			{ EKeys::X, EKeys::Gamepad_RightShoulder } };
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

	bool bPadInHand = false;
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

bool PlanetActions::Pressed(const APlayerController* PC, EAct Act)
{
	for (const bool bPad : { false, true })
	{
		const FKey Wanted = Key(Act, bPad);
		if (Wanted.IsValid() && PC->WasInputKeyJustPressed(Wanted)) return true;
	}
	return false;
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
	if (bPad) bPadInHand = true;
	else if (PC->WasInputKeyJustPressed(EKeys::AnyKey)) bPadInHand = false;
}

void PlanetActions::UsePad(bool bPad) { bPadInHand = bPad; }
bool PlanetActions::UsesPad() { return bPadInHand; }

FString PlanetActions::Label(EAct Act) { return NameOfKey(Key(Act, bPadInHand)); }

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
			{ EAct::Use, TEXT("monter dans un véhicule") }, { EAct::Ragdoll, TEXT("se laisser tomber") }, { EAct::Outfit, TEXT("changer de tenue") },
			{ EAct::Orbit, TEXT("vue d’orbite") }, { EAct::NewPlanet, TEXT("nouvelle planète") }, { EAct::Home, TEXT("retour au départ") } },
		{ { EAct::Run, TEXT("nager vite") }, { EAct::Jump, TEXT("remonter") }, { EAct::Crouch, TEXT("plonger") }, { EAct::Use, TEXT("monter à bord") } },
		{ { EAct::Jump, TEXT("frein à main") }, { EAct::Run, TEXT("accélérer plus") }, { EAct::Mode, TEXT("phares") }, { EAct::View, TEXT("vue du conducteur") }, { EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("monter, cabrer") }, { EAct::Crouch, TEXT("descendre, piquer") }, { EAct::Run, TEXT("pleine puissance") },
			{ EAct::Mode, TEXT("phares") }, { EAct::View, TEXT("vue du pilote") },
			{ EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("monter") }, { EAct::Crouch, TEXT("descendre") }, { EAct::Run, TEXT("pousser") } },
		{ { EAct::Jump, TEXT("monter") }, { EAct::Crouch, TEXT("descendre, se poser") }, { EAct::Run, TEXT("pleine puissance") }, { EAct::Mode, TEXT("passer en vol six axes") },
			{ EAct::Course, TEXT("cap sur l’astre visé") }, { EAct::View, TEXT("vue du pilote") }, { EAct::Use, TEXT("descendre") } },
		{ { EAct::Jump, TEXT("pousser vers le haut") }, { EAct::Crouch, TEXT("pousser vers le bas") }, { EAct::RollLeft, TEXT("roulis à gauche") }, { EAct::RollRight, TEXT("roulis à droite") },
			{ EAct::Run, TEXT("postcombustion") }, { EAct::Mode, TEXT("passer en VTOL") }, { EAct::Course, TEXT("cap sur l’astre visé") }, { EAct::View, TEXT("vue du pilote") },
			{ EAct::Use, TEXT("descendre") } } };
	TArray<FString> Lines;
	// Moving about: the four letters as they are printed on this board, or the stick.
	const auto Letter = [](const FKey& K) { return PlanetKeys::Localize(K).GetDisplayName(false).ToString(); };
	Lines.Add((bPadInHand ? FString(TEXT("Stick gauche")) : Letter(EKeys::W) + TEXT(" ") + Letter(EKeys::A) + TEXT(" ") + Letter(EKeys::S) + TEXT(" ") + Letter(EKeys::D))
		+ (Place == EPlace::Road || Place == EPlace::Air ? TEXT("  conduire") : Place == EPlace::Vtol || Place == EPlace::Ship ? TEXT("  avancer, reculer, glisser de côté") : TEXT("  se déplacer")));
	if (Place == EPlace::Vtol) Lines.Add(FString(bPadInHand ? TEXT("Stick droit") : TEXT("Souris")) + TEXT("  tourner sur place, regarder"));
	if (Place == EPlace::Ship) Lines.Add(FString(bPadInHand ? TEXT("Stick droit") : TEXT("Souris")) + TEXT("  lacet et tangage"));
	if (!bPadInHand && (Place == EPlace::Vtol || Place == EPlace::Ship)) Lines.Add(TEXT("Clic droit tenu  regarder autour"));
	for (const FLine& Line : Places[int32(Place)])
	{
		if (!Label(Line.Act).IsEmpty()) Lines.Add(Prompt(Line.Act, Line.What));
	}
	for (const FLine& Line : { FLine{ EAct::Info, TEXT("informations") }, FLine{ EAct::Rate, TEXT("afficher ou masquer les FPS") }, FLine{ EAct::Sync, TEXT("synchronisation verticale") }, FLine{ EAct::Menu, TEXT("menu et réglages") }, FLine{ EAct::Help, TEXT("afficher ou masquer cette aide") } })
	{
		if (!Label(Line.Act).IsEmpty()) Lines.Add(Prompt(Line.Act, Line.What));
	}
	return FString::Join(Lines, TEXT("\n"));
}
