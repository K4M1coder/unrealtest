#include "PlanetQuality.h"

#include "HAL/IConsoleManager.h"

namespace
{
	PlanetQuality::ELevel Chosen = PlanetQuality::ELevel::Balanced;
	PlanetQuality::ELevel Dressed = PlanetQuality::ELevel::Balanced;   // leaves and hair
	PlanetQuality::ELevel Picks[16] = {};
	double Percent = 66.7;
	double Shared = 1.0;   // the governor's
}

TConstArrayView<PlanetQuality::FSetting> PlanetQuality::Settings()
{
	static const FSetting Table[] = {
		{ TEXT("r.ScreenPercentage"), { TEXT("60"), TEXT("66.7"), TEXT("100") } },
		{ TEXT("sg.GlobalIlluminationQuality"), { TEXT("2"), TEXT("2"), TEXT("3") } },
		{ TEXT("sg.AntiAliasingQuality"), { TEXT("1"), TEXT("3"), TEXT("3") } },
		{ TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), { TEXT("1.5"), TEXT("0.5"), TEXT("0.0") } },
		{ TEXT("r.Nanite.MaxPixelsPerEdge"), { TEXT("2"), TEXT("1"), TEXT("1") } },
		{ TEXT("r.VolumetricCloud.ShadowMap"), { TEXT("0"), TEXT("1"), TEXT("1") } } };
	// Not r.RayTracing.Enable: turned off in the first frames it crashes the renderer (2026-12-20), for 0.4 ms.
	return Table;
}

PlanetQuality::ELevel PlanetQuality::Clamped(int32 Level)
{
	return ELevel(FMath::Clamp(Level, 0, int32(ELevel::Count) - 1));
}

const TCHAR* PlanetQuality::Name(ELevel Level)
{
	static const TCHAR* Names[] = { TEXT("Fluide"), TEXT("Équilibré"), TEXT("Qualité") };
	return Names[int32(Level)];
}

void PlanetQuality::Apply(ELevel Level)
{
	Chosen = Dressed = Level;
	Percent = FCString::Atod(Settings()[0].Values[int32(Level)]);
	for (int32 Row = 0; Row < Settings().Num(); ++Row) Pick(Row, Level);
	UE_LOG(LogTemp, Display, TEXT("Planet quality: %d"), int32(Level));
}

PlanetQuality::ELevel PlanetQuality::Current() { return Chosen; }

void PlanetQuality::Pick(int32 Row, ELevel Level)
{
	if (Row == Leaves) Dressed = Level;
	if (!Settings().IsValidIndex(Row)) return;
	Picks[Row] = Level;
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Settings()[Row].Name)) Var->Set(Settings()[Row].Values[int32(Level)], ECVF_SetByCode);
}

PlanetQuality::ELevel PlanetQuality::Picked(int32 Row) { return Row == Leaves ? Dressed : Settings().IsValidIndex(Row) ? Picks[Row] : Chosen; }

int32 PlanetQuality::Same(int32 Row, ELevel Level)
{
	if (!Settings().IsValidIndex(Row)) return int32(Level);
	int32 Least = 0;
	while (FCString::Strcmp(Settings()[Row].Values[Least], Settings()[Row].Values[int32(Level)]) != 0) ++Least;
	return Least;
}

bool PlanetQuality::IsMixed()
{
	if (Dressed != Chosen || !FMath::IsNearlyEqual(Percent, FCString::Atod(Settings()[0].Values[int32(Chosen)]), 0.05)) return true;
	for (int32 Row = 1; Row < Settings().Num(); ++Row) if (Same(Row, Picks[Row]) != Same(Row, Chosen)) return true;
	return false;
}

void PlanetQuality::SetResolution(double InPercent)
{
	Percent = FMath::Clamp(InPercent, 25.0, 100.0);
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))) Var->Set(float(Percent * Shared), ECVF_SetByCode);
}

double PlanetQuality::Resolution() { return Percent; }

void PlanetQuality::SetVSync(bool bOn)
{
	IConsoleManager& Console = IConsoleManager::Get();
	if (IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("r.VSync"))) Var->Set(bOn ? 1 : 0, ECVF_SetByConsole);
}

void PlanetQuality::ScaleResolution(double Share)
{
	if (FMath::IsNearlyEqual(Share, Shared, 1.e-3)) return;
	Shared = Share;
	SetResolution(Percent);
}

bool PlanetQuality::HasVSync()
{
	const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"));
	return Var && Var->GetInt() != 0;
}

bool PlanetQuality::HairCards() { return Dressed == ELevel::Fluid; }
static TAutoConsoleVariable<int32> CVarWholeLeaves(TEXT("planet.WholeLeaves"), 1, TEXT("0: every leaf keeps its outline however far. Read when a square of plants is laid."));

float PlanetQuality::WholeLeaves(bool bDeepInWoods, bool bNeedles)
{
	if (CVarWholeLeaves.GetValueOnGameThread() == 0 || Dressed == ELevel::Best) return 0.f;
	return bDeepInWoods ? 3000.f : bNeedles && Dressed == ELevel::Fluid ? 4000.f : 0.f;
}
// 35 cm of sway at 150 m is two or three pixels: further trees may stand still unseen (T240).
static TAutoConsoleVariable<float> TreeWind(TEXT("planet.TreeWind"), 15000.f, TEXT("How far the trees sway, cm. Read when a square of plants is laid."));

bool PlanetQuality::IsUnderCrowns(bool bWas, double Height) { return Height < (bWas ? 1200.0 : 700.0); }

float PlanetQuality::WindReach(bool bTree)
{
	return (bTree ? TreeWind.GetValueOnGameThread() : 2500.f) * (Dressed == ELevel::Fluid ? 0.6f : 1.f);
}
