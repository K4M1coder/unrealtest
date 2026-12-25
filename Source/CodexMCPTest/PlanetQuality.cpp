#include "PlanetQuality.h"

#include "HAL/IConsoleManager.h"

namespace
{
	PlanetQuality::ELevel Chosen = PlanetQuality::ELevel::Balanced;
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
	Chosen = Level;
	for (const FSetting& Setting : Settings())
	{
		if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Setting.Name))
		{
			Var->Set(Setting.Values[int32(Level)], ECVF_SetByCode);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Planet quality: %d"), int32(Level));
}

PlanetQuality::ELevel PlanetQuality::Current() { return Chosen; }

void PlanetQuality::SetVSync(bool bOn)
{
	IConsoleManager& Console = IConsoleManager::Get();
	if (IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("r.VSync"))) Var->Set(bOn ? 1 : 0, ECVF_SetByConsole);
	if (IConsoleVariable* Var = Console.FindConsoleVariable(TEXT("t.MaxFPS"))) Var->Set(0.f, ECVF_SetByConsole);
}

void PlanetQuality::ScaleResolution(double Share)
{
	static double Applied = 1.0;
	static ELevel AppliedLevel = ELevel::Count;
	if (FMath::IsNearlyEqual(Share, Applied, 1.e-3) && AppliedLevel == Chosen) return;
	if (Share >= 1.0 - 1.e-3 && AppliedLevel == ELevel::Count) return;   // never scaled: Apply's value stands
	Applied = Share;
	AppliedLevel = Chosen;
	const double Base = FCString::Atod(Settings()[0].Values[int32(Chosen)]);
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))) Var->Set(float(Base * Share), ECVF_SetByCode);
}

bool PlanetQuality::HasVSync()
{
	const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"));
	return Var && Var->GetInt() != 0;
}

bool PlanetQuality::HairCards() { return Chosen == ELevel::Fluid; }
static TAutoConsoleVariable<int32> CVarWholeLeaves(TEXT("planet.WholeLeaves"), 1, TEXT("0: every leaf keeps its outline however far. Read when a square of plants is laid."));

float PlanetQuality::WholeLeaves(bool bDeepInWoods, bool bNeedles)
{
	if (CVarWholeLeaves.GetValueOnGameThread() == 0 || Chosen == ELevel::Best) return 0.f;
	return bDeepInWoods ? 3000.f : bNeedles && Chosen == ELevel::Fluid ? 4000.f : 0.f;
}
// 35 cm of sway at 150 m is two or three pixels: further trees may stand still unseen (T240).
static TAutoConsoleVariable<float> TreeWind(TEXT("planet.TreeWind"), 15000.f, TEXT("How far the trees sway, cm. Read when a square of plants is laid."));

bool PlanetQuality::IsUnderCrowns(bool bWas, double Height) { return Height < (bWas ? 1200.0 : 700.0); }

float PlanetQuality::WindReach(bool bTree)
{
	return (bTree ? TreeWind.GetValueOnGameThread() : 2500.f) * (Chosen == ELevel::Fluid ? 0.6f : 1.f);
}
