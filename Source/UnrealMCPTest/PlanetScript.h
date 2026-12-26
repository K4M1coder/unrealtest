#pragma once

#include "CoreMinimal.h"
#include "Serialization/Archive.h"
#include "Subsystems/WorldSubsystem.h"
#include "PlanetScript.generated.h"

class ACharacter;

/** A single keyboard or mouse action at a deterministic 60 Hz scenario frame. */
struct FPlanetScriptEvent
{
	int32 Frame = 0;
	FString Key;
	bool bPressed = false;
	FVector2D MouseDelta = FVector2D::ZeroVector;
	int32 MouseFrames = 0;

	bool IsMouse() const { return MouseFrames > 0; }
};

/** A numeric assertion. Intervals include both their first and last frames. */
struct FPlanetScriptExpectation
{
	int32 FirstFrame = 0;
	int32 LastFrame = 0;
	FString Metric;
	double Min = 0.0;
	double Max = 0.0;
};

/** The data collected by the world runner for a scenario frame. */
struct FPlanetScriptMetrics
{
	int32 Frame = 0;
	double Speed = 0.0;
	double Height = 0.0;
	double Distance = 0.0;
	double Mode = 0.0;
	/** How much farther the camera moved than the pawn it follows since the last frame, cm. */
	double CamJump = 0.0;
};

namespace PlanetScript
{
	constexpr int32 FramesPerSecond = 60;

	/** Decodes the portable JSON scenario format. This has no world dependency. */
	UNREALMCPTEST_API bool Load(const FString& Json, TArray<FPlanetScriptEvent>& OutEvents,
		TArray<FPlanetScriptExpectation>& OutExpectations, FString& OutError);

	/** Returns the events which must be sent for Frame. Mouse spans are expanded here. */
	UNREALMCPTEST_API TArray<FPlanetScriptEvent> DueEvents(const TArray<FPlanetScriptEvent>& Events, int32 Frame);

	/** Appends failures for every assertion due at Metrics.Frame. */
	UNREALMCPTEST_API void Check(const TArray<FPlanetScriptExpectation>& Expectations,
		const FPlanetScriptMetrics& Metrics, TArray<FString>& OutFailures);

	/** How much farther the camera moved in a frame than the pawn it follows travelled (Moved, cm); 0 on the first. */
	UNREALMCPTEST_API double CameraJump(const FVector& LastCamera, const FVector& Camera, double Moved, bool bHadLast);

	UNREALMCPTEST_API int32 LastFrame(const TArray<FPlanetScriptEvent>& Events,
		const TArray<FPlanetScriptExpectation>& Expectations);
}

/** Executes -PlanetScenario=<json file> against a standalone world, and exits with a CSV and summary. */
UCLASS()
class UNREALMCPTEST_API UPlanetScriptSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return bActive; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPlanetScriptSubsystem, STATGROUP_Tickables); }

private:
	void RunFrame();
	void Finish();
	void WriteMetric(const FPlanetScriptMetrics& Metrics);

	bool bActive = false;
	int32 Frame = 0;
	double Accumulator = 0.0;
	double Travelled = 0.0;   // path length: positions are meaningless once the planet recentres
	TWeakObjectPtr<ACharacter> Rider;
	FVector LastCamera = FVector::ZeroVector;
	FVector LastPawn = FVector::ZeroVector;
	bool bHadCamera = false;
	TArray<FPlanetScriptEvent> Events;
	TArray<FPlanetScriptExpectation> Expectations;
	TArray<FString> Failures;
	FString ScenarioPath;
	FString CsvPath;
	FString SummaryPath;
	TUniquePtr<FArchive> Csv;
};
