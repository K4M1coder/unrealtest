#include "PlanetSticks.h"

#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/PlatformProcess.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "Misc/ScopeLock.h"

#include <atomic>

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <mmsystem.h>
#include "Windows/HideWindowsPlatformTypes.h"
#undef PlaySound   // files compiled with this one use the word
#endif

DEFINE_LOG_CATEGORY_STATIC(LogPlanetSticks, Log, All);

namespace PlanetSticks
{
	/** One reading of one device. */
	struct FReading
	{
		TStaticArray<double, Axes> Share = TStaticArray<double, Axes>(InPlace, 0.5);
		uint32 Down = 0;
		uint32 Hat = 65535;
	};

	struct FLive
	{
		FDevice Device;
		FReading Now;
		/** An axis that has not moved since it was found says nothing: drivers answer 0 for pedals nobody has touched. */
		TStaticArray<double, Axes> First = TStaticArray<double, Axes>(InPlace, 0.5);
		uint32 Awake = 0;
	};

	static FCriticalSection Gate;
	static TArray<FLive> Read;        // written by the thread
	static TArray<FLive> Mine;        // the game's copy
	static TOptional<FLive> Pretended;
	static uint32 Told[Slots] = {};
	/** Held since before anybody looked: the switches of a throttle stay down for good, they must not fire by themselves. */
	static uint32 Stuck[Slots] = {};
	static bool bTouched = false;
	static FDelegateHandle EachFrame;
	static TArray<FReading> Watched;
	static double LeverRest = -1.0;
	static bool bLeverAwake = false;
	static TMap<FString, FString> Chosen;   // set of devices -> binds
	static uint32 SetId = 0;

	static void Wake(FLive& Live)
	{
		for (int32 a = 0; a < Axes; ++a) if (FMath::Abs(Live.Now.Share[a] - Live.First[a]) > 0.04) Live.Awake |= 1u << a;
	}
}

namespace PlanetSticks
{
	/** Stands before everything that listens to the pad: the eyes, the car's own mapping, the ship. */
	class FPadGuard final : public IInputProcessor
	{
	public:
		virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
		virtual bool HandleAnalogInputEvent(FSlateApplication& App, const FAnalogInputEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			if (bLettingGo || !Key.IsGamepadKey()) return false;
			FPadRest& Rest = Axis.FindOrAdd(Key);
			if (Rest.Lets(Event.GetAnalogValue(), FPlatformTime::Seconds()))
			{
				Muted.Remove(Key);
				return false;
			}
			if (Muted.Contains(Key)) return true;
			Muted.Add(Key);
			UE_LOG(LogPlanetSticks, Display, TEXT("%s stays at %.2f, nobody holds it: left out"), *Key.ToString(), Event.GetAnalogValue());
			// What was asked last must not go on.
			TGuardValue<bool> Guard(bLettingGo, true);
			App.ProcessAnalogInputEvent(FAnalogInputEvent(Key, Event.GetModifierKeys(), Event.GetInputDeviceId(), false, 0, 0, 0.f));
			return true;
		}
		virtual const TCHAR* GetDebugName() const override { return TEXT("PlanetPadGuard"); }

	private:
		TMap<FKey, FPadRest> Axis;
		TSet<FKey> Muted;
		bool bLettingGo = false;
	};
	static TSharedPtr<FPadGuard> PadGuard;
}

#if PLATFORM_WINDOWS
namespace PlanetSticks
{
	/** Vendor and product of the pads the engine reads itself: "IG_" in the path of the device. */
	static TSet<uint32> PadsOfTheEngine(uint32& OutCount)
	{
		TSet<uint32> Out;
		UINT Count = 0;
		::GetRawInputDeviceList(nullptr, &Count, sizeof(RAWINPUTDEVICELIST));
		TArray<RAWINPUTDEVICELIST> All;
		All.SetNumZeroed(Count + 8);
		Count = All.Num();
		const UINT Got = ::GetRawInputDeviceList(All.GetData(), &Count, sizeof(RAWINPUTDEVICELIST));
		OutCount = Got == UINT(-1) ? 0 : Got;
		for (uint32 i = 0; i < OutCount; ++i)
		{
			WCHAR Path[512] = {};
			UINT Length = UE_ARRAY_COUNT(Path) - 1;
			if (::GetRawInputDeviceInfoW(All[i].hDevice, RIDI_DEVICENAME, Path, &Length) == UINT(-1)) continue;
			const FString Text = FString(Path).ToUpper();
			int32 V = Text.Find(TEXT("VID_")), P = Text.Find(TEXT("PID_"));
			if (V == INDEX_NONE || P == INDEX_NONE || !Text.Contains(TEXT("IG_"))) continue;
			Out.Add(FParse::HexNumber(*Text.Mid(V + 4, 4)) << 16 | FParse::HexNumber(*Text.Mid(P + 4, 4)));
		}
		return Out;
	}

	/** The name its maker gave it: the driver calls every one of them "Microsoft PC-joystick driver". */
	static FString MakersName(uint32 Id)
	{
		const FString Key = FString::Printf(TEXT("System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_%04X&PID_%04X"), Id >> 16, Id & 0xFFFF);
		for (HKEY Root : { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE })
		{
			WCHAR Name[256] = {};
			DWORD Size = sizeof(Name) - sizeof(WCHAR);
			if (::RegGetValueW(Root, *Key, L"OEMName", RRF_RT_REG_SZ, nullptr, Name, &Size) == ERROR_SUCCESS && Name[0]) return FString(Name);
		}
		return FString::Printf(TEXT("Joystick %04X:%04X"), Id >> 16, Id & 0xFFFF);
	}

	class FReader final : public FRunnable
	{
	public:
		virtual uint32 Run() override
		{
			double NextLook = 0.0;
			while (!bEnough)
			{
				const double Now = FPlatformTime::Seconds();
				if (Now >= NextLook)
				{
					NextLook = Now + 2.0;
					Look();
				}
				for (int32 i = Found.Num() - 1; i >= 0; --i)
				{
					if (Take(Found[i])) continue;
					Found.RemoveAt(i);
					Looks = 3;
				}
				{
					FScopeLock Lock(&Gate);
					Read = Found;
				}
				FPlatformProcess::Sleep(Found.IsEmpty() ? 0.25f : 0.006f);
			}
			return 0;
		}
		virtual void Stop() override { bEnough = true; }

	private:
		static bool Take(FLive& Live)
		{
			JOYINFOEX Info = {};
			Info.dwSize = sizeof(Info);
			Info.dwFlags = JOY_RETURNALL;
			if (::joyGetPosEx(UINT(Live.Device.Port), &Info) != JOYERR_NOERROR) return false;
			const DWORD Raw[Axes] = { Info.dwXpos, Info.dwYpos, Info.dwZpos, Info.dwRpos, Info.dwUpos, Info.dwVpos };
			for (int32 a = 0; a < Axes; ++a) if (Live.Device.Has & (1u << a)) Live.Now.Share[a] = FMath::Clamp(Raw[a] / 65535.0, 0.0, 1.0);
			Live.Now.Down = Info.dwButtons;
			Live.Now.Hat = Info.dwPOV;
			return true;
		}

		/** Asks again only when something was plugged in or out: to ask an empty port takes milliseconds. */
		void Look()
		{
			uint32 Count = 0;
			const TSet<uint32> Pads = PadsOfTheEngine(Count);
			// More than once: the driver may be ready after Windows has told of the device.
			if (Count != Known) Looks = 3;
			if (Looks <= 0) return;
			--Looks;
			Known = Count;
			::joyConfigChanged(0);
			TArray<FDevice> Next;
			for (UINT Port = 0; Port < FMath::Min<UINT>(::joyGetNumDevs(), 16); ++Port)
			{
				JOYCAPSW Caps = {};
				JOYINFOEX Info = {};
				Info.dwSize = sizeof(Info);
				Info.dwFlags = JOY_RETURNALL;
				if (::joyGetPosEx(Port, &Info) != JOYERR_NOERROR || ::joyGetDevCapsW(Port, &Caps, sizeof(Caps)) != JOYERR_NOERROR) continue;
				FDevice D;
				D.Id = uint32(Caps.wMid) << 16 | Caps.wPid;
				if (Pads.Contains(D.Id) || Caps.wNumAxes < 2) continue;
				D.Port = int32(Port);
				D.Has = 3 | (Caps.wCaps & JOYCAPS_HASZ ? 4 : 0) | (Caps.wCaps & JOYCAPS_HASR ? 8 : 0) | (Caps.wCaps & JOYCAPS_HASU ? 16 : 0) | (Caps.wCaps & JOYCAPS_HASV ? 32 : 0);
				D.Name = MakersName(D.Id);
				D.Kind = KindOf(D.Name, D.Has);
				Next.Add(D);
			}
			Order(Next);
			if (Next.Num() > Slots) Next.SetNum(Slots);
			TArray<FLive> Fresh;
			for (const FDevice& D : Next)
			{
				if (const FLive* Was = Found.FindByPredicate([&D](const FLive& L) { return L.Device.Id == D.Id && L.Device.Port == D.Port; }))
				{
					Fresh.Add(*Was);
					continue;
				}
				FLive& Live = Fresh.AddDefaulted_GetRef();
				Live.Device = D;
				if (Take(Live)) Live.First = Live.Now.Share;
				UE_LOG(LogPlanetSticks, Display, TEXT("Joystick %d: %s, kind %d, axes %x"), Fresh.Num(), *D.Name, int32(D.Kind), D.Has);
			}
			Found = MoveTemp(Fresh);
		}

		TArray<FLive> Found;
		uint32 Known = MAX_uint32;
		int32 Looks = 0;
		std::atomic<bool> bEnough = false;
	};

	static TUniquePtr<FReader> Reader;
	static TUniquePtr<FRunnableThread> Thread;
}

void PlanetSticks::Start()
{
	if (Thread || IsRunningCommandlet() || !FSlateApplication::IsInitialized()) return;
	Reader = MakeUnique<FReader>();
	Thread.Reset(FRunnableThread::Create(Reader.Get(), TEXT("PlanetSticks"), 0, TPri_BelowNormal));
	PadGuard = MakeShared<FPadGuard>();
	FSlateApplication::Get().RegisterInputPreProcessor(PadGuard);
	EachFrame = FSlateApplication::Get().OnPreTick().AddLambda([](float) { Pump(); });
}

void PlanetSticks::Stop()
{
	if (EachFrame.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().OnPreTick().Remove(EachFrame);
	EachFrame.Reset();
	if (PadGuard && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(PadGuard);
	PadGuard.Reset();
	if (Thread) Thread->Kill(true);
	Thread.Reset();
	Reader.Reset();
}
#else
void PlanetSticks::Start() {}
void PlanetSticks::Stop() {}
#endif

bool PlanetSticks::FPadRest::Lets(double Value, double Now)
{
	const double Push = FMath::Abs(Value);
	const bool bHalfWay = Push > 0.2 && Push < 0.97;   // held against its stop, a stick reads the same for long
	if (!bKnown)
	{
		// Found pushed when the game starts: nobody has it in hand yet.
		bKnown = true;
		bAsleep = bHalfWay;
		Last = Value;
		Since = Now;
		return !bAsleep;
	}
	if (FMath::Abs(Value - Last) > (bAsleep ? 0.1 : 0.0005))
	{
		bAsleep = false;
		Last = Value;
		Since = Now;
	}
	else if (bHalfWay && Now - Since > 5.0) bAsleep = true;
	return !bAsleep;
}

double PlanetSticks::Centred(double Share, double DeadZone)
{
	const double V = FMath::Clamp(Share, 0.0, 1.0) * 2.0 - 1.0;
	return FMath::Abs(V) <= DeadZone ? 0.0 : FMath::Sign(V) * (FMath::Abs(V) - DeadZone) / (1.0 - DeadZone);
}

PlanetSticks::EKind PlanetSticks::KindOf(const FString& Name, uint32 Has)
{
	auto Says = [&Name](std::initializer_list<const TCHAR*> Words)
	{
		for (const TCHAR* Word : Words) if (Name.Contains(Word)) return true;
		return false;
	};
	if (Says({ TEXT("pedal"), TEXT("rudder"), TEXT("palonnier") })) return EKind::Pedals;
	if (Says({ TEXT("wheel"), TEXT("volant"), TEXT("racing"), TEXT("G25"), TEXT("G27"), TEXT("G29"), TEXT("G920"), TEXT("G923"), TEXT("T150"), TEXT("T248"), TEXT("T300"), TEXT("TMX") })) return EKind::Wheel;
	// "Stick and throttle in one" names both: it is a stick.
	if (Says({ TEXT("throttle"), TEXT("TWCS"), TEXT("quadrant") }) && !Says({ TEXT("stick"), TEXT("hotas") })) return EKind::Throttle;
	return EKind::Stick;
}

FVector2D PlanetSticks::HatOf(uint32 Hundredths)
{
	if (Hundredths > 36000) return FVector2D::ZeroVector;
	const double A = FMath::DegreesToRadians(Hundredths / 100.0);
	auto Whole = [](double V) { return V > 0.38 ? 1.0 : V < -0.38 ? -1.0 : 0.0; };
	return FVector2D(Whole(FMath::Sin(A)), Whole(FMath::Cos(A)));
}

void PlanetSticks::Order(TArray<FDevice>& All)
{
	All.StableSort([](const FDevice& A, const FDevice& B)
	{
		if (A.Kind != B.Kind) return A.Kind < B.Kind;
		return A.Id != B.Id ? A.Id < B.Id : A.Port < B.Port;
	});
}

PlanetSticks::FBinds PlanetSticks::Preset(TConstArrayView<FDevice> All)
{
	enum { X, Y, Z, R };
	FBinds Out;
	auto Give = [&Out](EPart Part, int32 Slot, const FDevice& D, int32 Axis, bool bInvert)
	{
		if (!Out[int32(Part)].IsSet() && (D.Has & (1u << Axis))) Out[int32(Part)] = { Slot, Axis, bInvert };
	};
	// What has a device of its own is taken from it first: pedals before a twisting stick, a throttle before a slider.
	for (int32 i = 0; i < FMath::Min(All.Num(), Slots); ++i)
	{
		const FDevice& D = All[i];
		if (D.Kind == EKind::Pedals)
		{
			Give(EPart::Yaw, i, D, R, false);
			Give(EPart::Yaw, i, D, Z, false);
		}
		// Levers and pedals read full when let go.
		if (D.Kind == EKind::Throttle)
		{
			Give(EPart::Lever, i, D, Z, true);
			Give(EPart::Lever, i, D, X, true);
		}
	}
	for (int32 i = 0; i < FMath::Min(All.Num(), Slots); ++i)
	{
		const FDevice& D = All[i];
		if (D.Kind == EKind::Stick)
		{
			Give(EPart::Roll, i, D, X, false);
			Give(EPart::Pitch, i, D, Y, false);
			Give(EPart::Yaw, i, D, R, false);
			Give(EPart::Lever, i, D, Z, true);
		}
		if (D.Kind == EKind::Wheel)
		{
			Give(EPart::Roll, i, D, X, false);
			Give(EPart::Gas, i, D, Y, true);
			Give(EPart::Brake, i, D, (D.Has & (1u << R)) ? int32(R) : int32(Z), true);
		}
	}
	return Out;
}

const TCHAR* PlanetSticks::PartName(EPart Part)
{
	static const TCHAR* Names[] = { TEXT("Roulis / direction"), TEXT("Tangage"), TEXT("Lacet"), TEXT("Manette des gaz"), TEXT("Accélérateur"), TEXT("Frein") };
	static_assert(UE_ARRAY_COUNT(Names) == int32(EPart::Count), "one name per part");
	return Names[int32(Part)];
}

FString PlanetSticks::NameOf(const FBind& Bind)
{
	if (!Bind.IsSet()) return TEXT("aucun");
	return FString::Printf(TEXT("%d : axe %c"), Bind.Slot + 1, TEXT("XYZRUV")[Bind.Axis]);
}

FKey PlanetSticks::ButtonKey(int32 Slot, int32 Button)
{
	return FKey(*FString::Printf(TEXT("PlanetStick%d_%d"), Slot + 1, Button + 1));
}

bool PlanetSticks::IsStickKey(const FKey& Key) { return Key.GetFName().ToString().StartsWith(TEXT("PlanetStick")); }

void PlanetSticks::AddKeys()
{
	static bool bDone = false;
	if (bDone) return;
	bDone = true;
	EKeys::AddMenuCategoryDisplayInfo(TEXT("PlanetStick"), FText::FromString(TEXT("Joystick")), TEXT("GraphEditor.PadEvent_16x"));
	for (int32 s = 0; s < Slots; ++s)
	{
		for (int32 b = 0; b < Buttons; ++b)
		{
			const FString Name = s == 0 ? FString::Printf(TEXT("Bouton %d"), b + 1) : FString::Printf(TEXT("Joystick %d, bouton %d"), s + 1, b + 1);
			EKeys::AddKey(FKeyDetails(ButtonKey(s, b), FText::FromString(Name), 0, TEXT("PlanetStick")));
		}
	}
}

namespace PlanetSticks
{
	static FString SetName()
	{
		TArray<FString> Ids;
		for (const FLive& L : Mine) Ids.Add(FString::Printf(TEXT("%08X"), L.Device.Id));
		return FString::Join(Ids, TEXT("+"));
	}

	static FString Write(const FBinds& Binds)
	{
		TArray<FString> Parts;
		for (const FBind& B : Binds) Parts.Add(B.IsSet() ? FString::Printf(TEXT("%d%d%d"), B.Slot, B.Axis, B.bInvert ? 1 : 0) : FString(TEXT("-")));
		return FString::Join(Parts, TEXT(","));
	}

	static bool Parse(const FString& Text, FBinds& Out)
	{
		TArray<FString> Parts;
		Text.ParseIntoArray(Parts, TEXT(","));
		if (Parts.Num() != Out.Num()) return false;
		for (int32 i = 0; i < Out.Num(); ++i)
		{
			Out[i] = FBind();
			if (Parts[i].Len() != 3) continue;
			Out[i] = { Parts[i][0] - '0', Parts[i][1] - '0', Parts[i][2] == '1' };
			if (!Out[i].IsSet()) Out[i] = FBind();
		}
		return true;
	}

	static FBinds Current()
	{
		FBinds Out;
		if (const FString* Own = Chosen.Find(SetName()); Own && Parse(*Own, Out)) return Out;
		TArray<FDevice> All;
		for (const FLive& L : Mine) All.Add(L.Device);
		return Preset(All);
	}

	/** Share 0..1 the way the player bound it; unset while its device is gone. */
	static TOptional<double> RawShareOf(const FBind& B)
	{
		if (!B.IsSet() || !Mine.IsValidIndex(B.Slot)) return {};
		const double V = Mine[B.Slot].Now.Share[B.Axis];
		return B.bInvert ? 1.0 - V : V;
	}

	/** The same, unset too while the axis has never moved. */
	static TOptional<double> ShareOf(const FBind& B)
	{
		return B.IsSet() && Mine.IsValidIndex(B.Slot) && (Mine[B.Slot].Awake & (1u << B.Axis)) ? RawShareOf(B) : TOptional<double>();
	}
}

PlanetSticks::FBind PlanetSticks::BindOf(EPart Part) { return Current()[int32(Part)]; }

void PlanetSticks::SetBind(EPart Part, const FBind& Bind)
{
	FBinds Next = Current();
	Next[int32(Part)] = Bind;
	Chosen.Add(SetName(), Write(Next));
	bLeverAwake = false;
	LeverRest = -1.0;
}

void PlanetSticks::ClearBinds() { Chosen.Reset(); }

FString PlanetSticks::SaveBinds()
{
	TArray<FString> Lines;
	for (const auto& Pair : Chosen) Lines.Add(Pair.Key + TEXT("=") + Pair.Value);
	Lines.Sort();
	return FString::Join(Lines, TEXT(";"));
}

void PlanetSticks::LoadBinds(const FString& Text)
{
	Chosen.Reset();
	TArray<FString> Lines;
	Text.ParseIntoArray(Lines, TEXT(";"));
	for (const FString& Line : Lines)
	{
		FString Set, Binds;
		FBinds Unused;
		if (Line.Split(TEXT("="), &Set, &Binds) && Parse(Binds, Unused)) Chosen.Add(Set, Binds);
	}
}

void PlanetSticks::Pump()
{
	{
		FScopeLock Lock(&Gate);
		Mine = Read;
	}
	if (Pretended.IsSet()) Mine = { Pretended.GetValue() };
	uint32 Set = Mine.Num();
	for (FLive& L : Mine)
	{
		Set = HashCombineFast(Set, L.Device.Id);
		// The thread only reads; the game judges what has moved, and keeps it until the device goes.
		Wake(L);
	}
	static TMap<uint64, uint32> AwakeOf;
	TMap<uint64, uint32> Still;
	for (FLive& L : Mine)
	{
		const uint64 Which = uint64(L.Device.Id) << 8 | uint8(L.Device.Port);
		L.Awake |= AwakeOf.FindRef(Which);
		Still.Add(Which, L.Awake);
	}
	AwakeOf = MoveTemp(Still);
	if (Set != SetId)
	{
		SetId = Set;
		RestLever();
		for (int32 s = 0; s < Slots; ++s) Stuck[s] = Mine.IsValidIndex(s) ? Mine[s].Now.Down : 0;
	}

	// The buttons, told like those of a keyboard: only to the window in front.
	const bool bFront = Pretended.IsSet() || !FSlateApplication::IsInitialized() || FSlateApplication::Get().IsActive();
	{
		const FPlatformUserId User = IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser();
		const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		for (int32 s = 0; s < Slots; ++s)
		{
			const uint32 Down = Mine.IsValidIndex(s) ? Mine[s].Now.Down : 0;
			Stuck[s] = bFront ? Stuck[s] & Down : Down;
			const uint32 Now = Down & ~Stuck[s];
			bTouched |= (Now & ~Told[s]) != 0;
			for (uint32 Changed = FSlateApplication::IsInitialized() ? Now ^ Told[s] : 0; Changed; Changed &= Changed - 1)
			{
				const int32 b = FMath::CountTrailingZeros(Changed);
				const FName Name = ButtonKey(s, b).GetFName();
				if (Now & (1u << b)) FSlateApplication::Get().OnControllerButtonPressed(Name, User, Device, false);
				else FSlateApplication::Get().OnControllerButtonReleased(Name, User, Device, false);
			}
			Told[s] = Now;
		}
	}

	if (const TOptional<double> Lever = RawShareOf(BindOf(EPart::Lever)); Lever.IsSet())
	{
		if (LeverRest < 0.0) LeverRest = Lever.GetValue();
		if (!bLeverAwake && FMath::Abs(Lever.GetValue() - LeverRest) > 0.06) bLeverAwake = bTouched = true;
	}
	const FHands Now = Hands();
	bTouched |= FMath::Max3(FMath::Abs(Now.Roll), FMath::Abs(Now.Pitch), Now.Gas) > 0.5;
}

bool PlanetSticks::Touched()
{
	const bool bWas = bTouched;
	bTouched = false;
	return bWas;
}

TArray<PlanetSticks::FDevice> PlanetSticks::Plugged()
{
	TArray<FDevice> Out;
	for (const FLive& L : Mine) Out.Add(L.Device);
	return Out;
}

void PlanetSticks::RestLever()
{
	bLeverAwake = false;
	LeverRest = RawShareOf(BindOf(EPart::Lever)).Get(-1.0);
}

PlanetSticks::FHands PlanetSticks::Hands()
{
	FHands Out;
	if (Mine.IsEmpty() || (!Pretended.IsSet() && FSlateApplication::IsInitialized() && !FSlateApplication::Get().IsActive())) return Out;
	const FBinds Binds = Current();
	auto Middle = [&Binds](EPart Part, double DeadZone) { return Centred(ShareOf(Binds[int32(Part)]).Get(0.5), DeadZone); };
	auto Foot = [&Binds](EPart Part) { const double V = ShareOf(Binds[int32(Part)]).Get(0.0); return V < 0.04 ? 0.0 : V; };
	Out.Roll = Middle(EPart::Roll, 0.05);
	Out.Pitch = Middle(EPart::Pitch, 0.05);
	Out.Yaw = Middle(EPart::Yaw, 0.1);   // a twisted wrist is less sure than an arm
	Out.Gas = Foot(EPart::Gas);
	Out.Brake = Foot(EPart::Brake);
	Out.bPedals = ShareOf(Binds[int32(EPart::Gas)]).IsSet();
	if (bLeverAwake) if (const TOptional<double> V = ShareOf(Binds[int32(EPart::Lever)]); V.IsSet()) Out.Lever = V.GetValue() < 0.03 ? 0.0 : V.GetValue() > 0.97 ? 1.0 : V.GetValue();
	for (const FLive& L : Mine) if (Out.Hat.IsZero()) Out.Hat = HatOf(L.Now.Hat);
	return Out;
}

void PlanetSticks::Watch()
{
	Watched.Reset();
	for (const FLive& L : Mine) Watched.Add(L.Now);
}

PlanetSticks::FBind PlanetSticks::Moved()
{
	FBind Best;
	double Most = 0.35;
	for (int32 s = 0; s < FMath::Min(Mine.Num(), Watched.Num()); ++s)
	{
		for (int32 a = 0; a < Axes; ++a)
		{
			const double By = Mine[s].Now.Share[a] - Watched[s].Share[a];
			if (FMath::Abs(By) <= Most) continue;
			Most = FMath::Abs(By);
			Best = { s, a, By < 0.0 };
		}
	}
	return Best;
}

void PlanetSticks::Pretend(const FString& Name, const TArray<float>& Shares, uint32 ButtonBits, uint32 Hat)
{
	if (Name.IsEmpty())
	{
		Pretended.Reset();
		return;
	}
	FLive Next = Pretended.Get(FLive());
	const bool bNew = Next.Device.Name != Name;
	if (bNew) Next = FLive();
	Next.Device.Name = Name;
	Next.Device.Id = 0xFFFF0000 | (GetTypeHash(Name) & 0xFFFF);
	Next.Device.Has = (1u << FMath::Clamp(Shares.Num(), 0, Axes)) - 1;
	Next.Device.Kind = KindOf(Name, Next.Device.Has);
	for (int32 a = 0; a < FMath::Min(Shares.Num(), Axes); ++a) Next.Now.Share[a] = Shares[a];
	Next.Now.Down = ButtonBits;
	Next.Now.Hat = Hat;
	if (bNew) Next.First = Next.Now.Share;
	Pretended = Next;
}
