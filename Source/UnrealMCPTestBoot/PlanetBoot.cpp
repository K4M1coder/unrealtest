#include "PlanetBoot.h"

#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_6.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogPlanetBoot, Log, All);

namespace
{
	const TCHAR* const Section = TEXT("Planet");
	const TCHAR* const Entry = TEXT("Adapter");
	const TCHAR* const AfterSwitch = TEXT("PlanetAfter=");
	FString Started;
}

TArray<PlanetBoot::FAdapter> PlanetBoot::Adapters()
{
	TArray<FAdapter> Out;
#if PLATFORM_WINDOWS
	IDXGIFactory6* Factory = nullptr;
	if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory6), reinterpret_cast<void**>(&Factory)))) return Out;
	// In the order the engine counts them: the index means nothing in another one.
	IDXGIAdapter1* One = nullptr;
	for (uint32 i = 0; Factory->EnumAdapterByGpuPreference(i, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, __uuidof(IDXGIAdapter1), reinterpret_cast<void**>(&One)) != DXGI_ERROR_NOT_FOUND; ++i)
	{
		if (!One) continue;
		DXGI_ADAPTER_DESC1 About{};
		if (SUCCEEDED(One->GetDesc1(&About)) && !(About.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
		{
			const FString Name = About.Description;
			int32 Same = 1;
			for (const FAdapter& Other : Out) Same += Other.Name == Name || Other.Name.StartsWith(Name + TEXT(" (")) ? 1 : 0;
			Out.Add({ Same > 1 ? FString::Printf(TEXT("%s (%d)"), *Name, Same) : Name, int32(i), int32(About.DedicatedVideoMemory >> 20) });
		}
		One->Release();
		One = nullptr;
	}
	Factory->Release();
#endif
	return Out;
}

int32 PlanetBoot::Find(const TArray<FAdapter>& All, const FString& Name)
{
	const FAdapter* Found = Name.IsEmpty() ? nullptr : All.FindByPredicate([&](const FAdapter& One) { return One.Name == Name; });
	return Found ? Found->Index : INDEX_NONE;
}

FString PlanetBoot::Wanted()
{
	FString Name;
	if (GConfig) GConfig->GetString(Section, Entry, Name, GGameUserSettingsIni);
	return Name;
}

void PlanetBoot::Want(const FString& Name)
{
	GConfig->SetString(Section, Entry, *Name, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

const FString& PlanetBoot::AtStart() { return Started; }

FString PlanetBoot::NextCommand(const FString& Command, int32 Seed, int32 RadiusKm, uint32 After)
{
	FString Out;
	const TCHAR* Rest = *Command;
	FString Word;
	// Quotes are kept as written: a path may hold spaces.
	while (FParse::Token(Rest, Word, false))
	{
		const FString Bare = Word.Replace(TEXT("\""), TEXT(""));
		bool bLeftOut = Bare.Equals(TEXT("-PlanetMenu"), ESearchCase::IgnoreCase);
		for (const TCHAR* Switch : { TEXT("-PlanetSeed="), TEXT("-PlanetRadius="), TEXT("-PlanetAfter="), TEXT("-ExecCmds="), TEXT("-graphicsadapter=") })
		{
			bLeftOut |= Bare.StartsWith(Switch, ESearchCase::IgnoreCase);
		}
		if (bLeftOut) continue;
		if (!Out.IsEmpty()) Out += TEXT(" ");
		int32 Equals = INDEX_NONE;
		if (!Bare.Contains(TEXT(" "))) Out += Bare;
		else if (Bare.StartsWith(TEXT("-")) && Bare.FindChar(TEXT('='), Equals)) Out += Bare.Left(Equals + 1) + TEXT("\"") + Bare.Mid(Equals + 1) + TEXT("\"");
		else Out += TEXT("\"") + Bare + TEXT("\"");
	}
	return Out + FString::Printf(TEXT(" -PlanetSeed=%d -PlanetRadius=%d -%s%u"), Seed, RadiusKm, AfterSwitch, After);
}

bool PlanetBoot::Relaunch(int32 Seed, int32 RadiusKm)
{
	const FString Next = NextCommand(FCommandLine::GetOriginal(), Seed, RadiusKm, FPlatformProcess::GetCurrentProcessId());
	FProcHandle Made = FPlatformProcess::CreateProc(FPlatformProcess::ExecutablePath(), *Next, true, false, false, nullptr, 0, nullptr, nullptr);
	UE_LOG(LogPlanetBoot, Display, TEXT("Starting again (%s): %s"), Made.IsValid() ? TEXT("done") : TEXT("refused"), *Next);
	if (!Made.IsValid()) return false;
	FPlatformProcess::CloseProc(Made);
	return true;
}

class FPlanetBootModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// The run that asked for this one still holds its memory and the card: two of them do not fit.
		uint32 After = 0;
		if (FParse::Value(FCommandLine::Get(), AfterSwitch, After) && After != 0)
		{
			const double Until = FPlatformTime::Seconds() + 60.0;
			while (FPlatformProcess::IsApplicationRunning(After) && FPlatformTime::Seconds() < Until) FPlatformProcess::Sleep(0.1f);
		}
		Started = PlanetBoot::Wanted();
		int32 Named = 0;
		if (GIsEditor && !FParse::Param(FCommandLine::Get(), TEXT("game"))) return;
		if (Started.IsEmpty() || FApp::IsUnattended() || FParse::Value(FCommandLine::Get(), TEXT("graphicsadapter="), Named)) return;
		// By its name, never by a number kept from another day: a card taken out would leave the engine with none, and no game.
		const int32 Index = PlanetBoot::Find(PlanetBoot::Adapters(), Started);
		if (Index != INDEX_NONE) FCommandLine::Append(*FString::Printf(TEXT(" -graphicsadapter=%d"), Index));
		UE_LOG(LogPlanetBoot, Display, TEXT("Graphics card asked for: %s, index %d"), *Started, Index);
	}
};

IMPLEMENT_MODULE(FPlanetBootModule, UnrealMCPTestBoot);
