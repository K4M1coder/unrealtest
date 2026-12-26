// What a crash report holds about the character (T200).
#include "PlanetPoseTrace.h"

#include "GenericPlatform/GenericPlatformCrashContext.h"
#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_DEV_AUTOMATION_TESTS && WITH_ADDITIONAL_CRASH_CONTEXTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPoseTraceTest, "UnrealMCPTest.PoseTrace", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetPoseTraceTest::RunTest(const FString&)
{
	struct FReport : FCrashContextExtendedWriter
	{
		TMap<FString, FString> Texts;
		virtual void AddBuffer(const TCHAR*, const uint8*, uint32) override {}
		virtual void AddString(const TCHAR* Name, const TCHAR* Data) override { Texts.Add(Name, Data); }
		virtual bool MoveFile(const TCHAR*) override { return false; }
	};
	PlanetPoseTrace::Clear();
	for (int32 i = 1; i <= 12; ++i)
	{
		PlanetPoseTrace::FSample Sample;
		Sample.Frame = 1000 + i;
		Sample.Bones.Init(FTransform::Identity, PlanetPoseTrace::BoneNames().Num());
		if (i == 12) Sample.Bones[1].SetLocation(FVector(0.0, 0.0, std::numeric_limits<double>::quiet_NaN()));
		PlanetPoseTrace::Keep(MoveTemp(Sample));
	}
	// The very call the engine makes while it writes a crash report.
	FReport Report;
	FGenericCrashContext::OnAdditionalCrashContextDelegateEx().Broadcast(Report, FAdditionalCrashContextParams());
	const FString Text = Report.Texts.FindRef(TEXT("PlanetPose"));
	TestFalse(TEXT("an old frame is gone"), Text.Contains(TEXT("frame 1004,")));
	TestTrue(TEXT("the last eight are there, in order"), Text.Contains(TEXT("frame 1005,")) && Text.Find(TEXT("frame 1005,")) < Text.Find(TEXT("frame 1012,")));
	TestTrue(TEXT("the bone at fault is named"), Text.Contains(TEXT("pelvis INVALID")));
	TestFalse(TEXT("the others are not"), Text.Contains(TEXT("root INVALID")));
	PlanetPoseTrace::Clear();
	return true;
}

#endif
