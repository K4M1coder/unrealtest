#include "PlanetScript.h"
#include "PlanetKeys.h"
#include "ProceduralPlanet.h"
#include "EngineUtils.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "Serialization/Archive.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	bool Number(const TSharedPtr<FJsonObject>& Object, const TCHAR* Name, double& Out, FString& OutError)
	{
		if (!Object->TryGetNumberField(Name, Out))
		{
			OutError = FString::Printf(TEXT("missing or invalid '%s'"), Name);
			return false;
		}
		return true;
	}

	bool FrameNumber(const TSharedPtr<FJsonObject>& Object, const TCHAR* Name, int32& Out, FString& OutError)
	{
		double Value = 0.0;
		return Number(Object, Name, Value, OutError) && Value >= 0.0 && FMath::IsNearlyEqual(Value, FMath::RoundToDouble(Value))
			? (Out = FMath::RoundToInt(Value), true)
			: (OutError = FString::Printf(TEXT("'%s' must be a non-negative frame number"), Name), false);
	}

	bool InRange(const double Value, const FPlanetScriptExpectation& Expectation)
	{
		return Value >= Expectation.Min && Value <= Expectation.Max;
	}

	double Metric(const FPlanetScriptMetrics& Metrics, const FString& Name)
	{
		if (Name == TEXT("speed")) return Metrics.Speed;
		if (Name == TEXT("height")) return Metrics.Height;
		if (Name == TEXT("distance")) return Metrics.Distance;
		if (Name == TEXT("camjump")) return Metrics.CamJump;
		return Metrics.Mode;
	}

	FInputDeviceId InputDeviceFor(const APlayerController* PC)
	{
		IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
		const FInputDeviceId Device = Mapper.GetPrimaryInputDeviceForUser(PC->GetPlatformUserId());
		return Device == INPUTDEVICEID_NONE ? Mapper.GetDefaultInputDevice() : Device;
	}

#if WITH_DEV_AUTOMATION_TESTS
	// Use a printed letter, independent of the mapping under test. Never save a test layout.
	static FAutoConsoleCommandWithWorldAndArgs KeyboardProbe(
		TEXT("planet.TestKeyboard"), TEXT("Unattended test: layout 0|1|2 or press|release LETTER"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (!FApp::IsUnattended() || !World || Args.Num() != 2) return;
			if (Args[0] == TEXT("layout"))
			{
				if (Args[1] == TEXT("0") || Args[1] == TEXT("1") || Args[1] == TEXT("2"))
					PlanetKeys::Force(FCString::Atoi(*Args[1]));
				return;
			}
			APlayerController* PC = World->GetFirstPlayerController();
			if (!PC || Args[1].Len() != 1 || Args[1][0] < 'A' || Args[1][0] > 'Z') return;
			if (Args[0] != TEXT("press") && Args[0] != TEXT("release")) return;
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(*Args[1]),
				Args[0] == TEXT("press") ? IE_Pressed : IE_Released, 1.f, -1, InputDeviceFor(PC)));
		}));
#endif
}

bool PlanetScript::Load(const FString& Json, TArray<FPlanetScriptEvent>& OutEvents,
	TArray<FPlanetScriptExpectation>& OutExpectations, FString& OutError)
{
	OutEvents.Reset();
	OutExpectations.Reset();
	OutError.Reset();
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root.IsValid())
	{
		OutError = TEXT("invalid JSON");
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* JsonEvents = nullptr;
	if (!Root->TryGetArrayField(TEXT("events"), JsonEvents))
	{
		OutError = TEXT("missing 'events' array");
		return false;
	}
	for (const TSharedPtr<FJsonValue>& Value : *JsonEvents)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		FPlanetScriptEvent Event;
		if (!Object.IsValid() || !FrameNumber(Object, TEXT("frame"), Event.Frame, OutError)) return false;
		if (Object->TryGetStringField(TEXT("key"), Event.Key))
		{
			FString Action;
			if (!Object->TryGetStringField(TEXT("action"), Action) || (Action != TEXT("press") && Action != TEXT("release")))
			{
				OutError = TEXT("key event action must be 'press' or 'release'");
				return false;
			}
			Event.bPressed = Action == TEXT("press");
		}
		else
		{
			const TArray<TSharedPtr<FJsonValue>>* Mouse = nullptr;
			double MouseX = 0.0;
			double MouseY = 0.0;
			if (!Object->TryGetArrayField(TEXT("mouse"), Mouse) || Mouse->Num() != 2 ||
				!(*Mouse)[0]->TryGetNumber(MouseX) || !(*Mouse)[1]->TryGetNumber(MouseY) ||
				!FrameNumber(Object, TEXT("frames"), Event.MouseFrames, OutError) || Event.MouseFrames < 1)
			{
				OutError = TEXT("mouse event needs mouse: [dx, dy] and frames >= 1");
				return false;
			}
			Event.MouseDelta = FVector2D(MouseX, MouseY);
		}
		OutEvents.Add(MoveTemp(Event));
	}

	const TArray<TSharedPtr<FJsonValue>>* JsonExpectations = nullptr;
	if (!Root->TryGetArrayField(TEXT("expectations"), JsonExpectations))
	{
		OutError = TEXT("missing 'expectations' array");
		return false;
	}
	for (const TSharedPtr<FJsonValue>& Value : *JsonExpectations)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		FPlanetScriptExpectation Expectation;
		if (!Object.IsValid() || !Object->TryGetStringField(TEXT("metric"), Expectation.Metric) ||
			(Expectation.Metric != TEXT("speed") && Expectation.Metric != TEXT("height") && Expectation.Metric != TEXT("distance") && Expectation.Metric != TEXT("mode") && Expectation.Metric != TEXT("camjump")) ||
			!Number(Object, TEXT("min"), Expectation.Min, OutError) || !Number(Object, TEXT("max"), Expectation.Max, OutError))
		{
			OutError = OutError.IsEmpty() ? TEXT("invalid expectation metric or bounds") : OutError;
			return false;
		}
		if (Object->HasField(TEXT("frame")))
		{
			if (!FrameNumber(Object, TEXT("frame"), Expectation.FirstFrame, OutError)) return false;
			Expectation.LastFrame = Expectation.FirstFrame;
		}
		else
		{
			const TArray<TSharedPtr<FJsonValue>>* Interval = nullptr;
			double First = 0.0;
			double Last = 0.0;
			if (!Object->TryGetArrayField(TEXT("interval"), Interval) || Interval->Num() != 2 ||
				!(*Interval)[0]->TryGetNumber(First) || !(*Interval)[1]->TryGetNumber(Last) ||
				First < 0.0 || Last < First || !FMath::IsNearlyEqual(First, FMath::RoundToDouble(First)) || !FMath::IsNearlyEqual(Last, FMath::RoundToDouble(Last)))
			{
				OutError = TEXT("expectation needs frame or interval: [first, last]");
				return false;
			}
			Expectation.FirstFrame = FMath::RoundToInt(First);
			Expectation.LastFrame = FMath::RoundToInt(Last);
		}
		if (Expectation.Min > Expectation.Max)
		{
			OutError = TEXT("expectation min cannot exceed max");
			return false;
		}
		OutExpectations.Add(MoveTemp(Expectation));
	}
	return true;
}

TArray<FPlanetScriptEvent> PlanetScript::DueEvents(const TArray<FPlanetScriptEvent>& Events, int32 InFrame)
{
	TArray<FPlanetScriptEvent> Due;
	for (const FPlanetScriptEvent& Event : Events)
	{
		if (Event.IsMouse() ? (InFrame >= Event.Frame && InFrame < Event.Frame + Event.MouseFrames) : Event.Frame == InFrame)
		{
			Due.Add(Event);
		}
	}
	return Due;
}

void PlanetScript::Check(const TArray<FPlanetScriptExpectation>& Expectations,
	const FPlanetScriptMetrics& Metrics, TArray<FString>& OutFailures)
{
	for (const FPlanetScriptExpectation& Expectation : Expectations)
	{
		if (Metrics.Frame >= Expectation.FirstFrame && Metrics.Frame <= Expectation.LastFrame && !InRange(Metric(Metrics, Expectation.Metric), Expectation))
		{
			OutFailures.Add(FString::Printf(TEXT("frame %d: %s %.3f outside [%.3f, %.3f]"), Metrics.Frame,
				*Expectation.Metric, Metric(Metrics, Expectation.Metric), Expectation.Min, Expectation.Max));
		}
	}
}

double PlanetScript::CameraJump(const FVector& LastCamera, const FVector& Camera, double Moved, bool bHadLast)
{
	return bHadLast ? FMath::Max(0.0, FVector::Dist(LastCamera, Camera) - Moved) : 0.0;
}

int32 PlanetScript::LastFrame(const TArray<FPlanetScriptEvent>& Events, const TArray<FPlanetScriptExpectation>& Expectations)
{
	int32 Last = 0;
	for (const FPlanetScriptEvent& Event : Events) Last = FMath::Max(Last, Event.Frame + FMath::Max(0, Event.MouseFrames - 1));
	for (const FPlanetScriptExpectation& Expectation : Expectations) Last = FMath::Max(Last, Expectation.LastFrame);
	return Last;
}

void UPlanetScriptSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (!FParse::Value(FCommandLine::Get(), TEXT("PlanetScenario="), ScenarioPath)) return;
	const FString Name = FPaths::GetBaseFilename(ScenarioPath);
	const FString Output = FPaths::ProjectSavedDir() / TEXT("Scenarios");
	IFileManager::Get().MakeDirectory(*Output, true);
	CsvPath = Output / (Name + TEXT(".csv"));
	SummaryPath = Output / (Name + TEXT(".txt"));
	FString Json;
	FString Error;
	if (!FFileHelper::LoadFileToString(Json, *ScenarioPath) || !PlanetScript::Load(Json, Events, Expectations, Error))
	{
		UE_LOG(LogTemp, Error, TEXT("PlanetScenario: %s"), *Error);
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("FAIL: %s\n%s\n"), *FPaths::GetCleanFilename(ScenarioPath), *Error), *SummaryPath);
		FGenericPlatformMisc::RequestExit(false);
		return;
	}
	Csv.Reset(IFileManager::Get().CreateFileWriter(*CsvPath));
	if (!Csv)
	{
		UE_LOG(LogTemp, Error, TEXT("PlanetScenario: cannot create %s"), *CsvPath);
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("FAIL: %s\ncannot create CSV\n"), *FPaths::GetCleanFilename(ScenarioPath)), *SummaryPath);
		FGenericPlatformMisc::RequestExit(false);
		return;
	}
	FTCHARToUTF8 Header(TEXT("frame,speed,height,distance,mode,camjump\n"));
	Csv->Serialize((void*)Header.Get(), Header.Length());
	bActive = true;
	UE_LOG(LogTemp, Display, TEXT("PlanetScenario: running %s"), *ScenarioPath);
}

void UPlanetScriptSubsystem::Deinitialize()
{
	Csv.Reset();
	Super::Deinitialize();
}

void UPlanetScriptSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Accumulator += DeltaTime;
	if (Accumulator < 1.0 / PlanetScript::FramesPerSecond) return;
	Accumulator -= 1.0 / PlanetScript::FramesPerSecond;
	RunFrame(); // At most one simulation frame per world tick: presses remain real input edges.
}

void UPlanetScriptSubsystem::RunFrame()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	// The player's character, kept while a vehicle is possessed (it rides attached to it).
	if (PC && !Rider.IsValid()) Rider = Cast<ACharacter>(PC->GetPawn());
	ACharacter* Character = Rider.Get();
	if (!PC || !Character) return; // Wait for map startup without consuming scenario time.
	const FInputDeviceId InputDevice = InputDeviceFor(PC);
	for (const FPlanetScriptEvent& Event : PlanetScript::DueEvents(Events, Frame))
	{
		if (Event.IsMouse())
		{
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, Event.MouseDelta.X, -1, InputDevice));
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY, IE_Axis, Event.MouseDelta.Y, -1, InputDevice));
		}
		else
		{
			// Scenarios name keys by their place on a QWERTY board, like the bindings of the game.
			const FKey Key = PlanetKeys::Localize(FKey(*Event.Key));
			if (!Key.IsValid()) Failures.Add(FString::Printf(TEXT("frame %d: unknown key '%s'"), Frame, *Event.Key));
			else PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event.bPressed ? IE_Pressed : IE_Released, 1.0f, -1, InputDevice));
		}
	}
	const UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	FPlanetScriptMetrics Metrics;
	Metrics.Frame = Frame;
	Metrics.Speed = Character->GetVelocity().Size();
	// Altitude above the sea: the world Z means nothing once the planet has turned under the player.
	Metrics.Height = Character->GetActorLocation().Z;
	for (TActorIterator<AProceduralPlanet> It(Character->GetWorld()); It; ++It)
	{
		Metrics.Height = It->AltitudeAt(Character->GetActorLocation());
	}
	Travelled += Character->GetVelocity().Size2D() / PlanetScript::FramesPerSecond;
	Metrics.Distance = Travelled;
	Metrics.Mode = Movement ? int32(Movement->MovementMode) : -1;
	if (PC->PlayerCameraManager)
	{
		// The pawn driven (character or vehicle) carries the camera; a world rebase moves both and is skipped.
		const FVector Camera = PC->PlayerCameraManager->GetCameraLocation();
		const APawn* Driven = PC->GetPawn();
		const double Moved = (Driven ? Driven->GetVelocity().Size() : 0.0) / PlanetScript::FramesPerSecond;
		const bool bRebased = Driven && !Driven->GetActorLocation().Equals(LastPawn + Driven->GetVelocity() / PlanetScript::FramesPerSecond, 20000.0);
		Metrics.CamJump = PlanetScript::CameraJump(LastCamera, Camera, Moved, bHadCamera && !bRebased);
		LastCamera = Camera;
		LastPawn = Driven ? Driven->GetActorLocation() : FVector::ZeroVector;
		bHadCamera = true;
	}
	WriteMetric(Metrics);
	PlanetScript::Check(Expectations, Metrics, Failures);
	if (Frame++ >= PlanetScript::LastFrame(Events, Expectations)) Finish();
}

void UPlanetScriptSubsystem::WriteMetric(const FPlanetScriptMetrics& Metrics)
{
	const FString Line = FString::Printf(TEXT("%d,%.3f,%.3f,%.3f,%.0f,%.1f\n"), Metrics.Frame, Metrics.Speed,
		Metrics.Height, Metrics.Distance, Metrics.Mode, Metrics.CamJump);
	FTCHARToUTF8 Utf8(*Line);
	Csv->Serialize((void*)Utf8.Get(), Utf8.Length());
}

void UPlanetScriptSubsystem::Finish()
{
	bActive = false;
	Csv.Reset();
	FString Summary = FString::Printf(TEXT("%s: %s\nframes: %d\ncsv: %s\n"),
		Failures.IsEmpty() ? TEXT("PASS") : TEXT("FAIL"), *FPaths::GetCleanFilename(ScenarioPath), Frame, *CsvPath);
	for (const FString& Failure : Failures) Summary += Failure + TEXT("\n");
	FFileHelper::SaveStringToFile(Summary, *SummaryPath);
	UE_LOG(LogTemp, Display, TEXT("PlanetScenario: %s"), *Summary.Replace(TEXT("\n"), TEXT(" | ")));
	FGenericPlatformMisc::RequestExit(false);
}
