#include "Misc/AutomationTest.h"
#include "PlanetScript.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScriptRulesTest, "UnrealMCPTest.Script.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetScriptRulesTest::RunTest(const FString&)
{
	const FString Json = TEXT(R"({
 	"events": [{"frame": 2, "key": "W", "action": "press"}, {"frame": 5, "mouse": [3, -2], "frames": 2}],
 	"expectations": [{"frame": 2, "metric": "speed", "min": 1, "max": 4}, {"interval": [3, 4], "metric": "mode", "min": 1, "max": 1}]
})");
	TArray<FPlanetScriptEvent> Events;
	TArray<FPlanetScriptExpectation> Expectations;
	FString Error;
	TestTrue(TEXT("loads valid timeline"), PlanetScript::Load(Json, Events, Expectations, Error));
	TestEqual(TEXT("two events"), Events.Num(), 2);
	TestEqual(TEXT("two expectations"), Expectations.Num(), 2);
	TestEqual(TEXT("key is due exactly once"), PlanetScript::DueEvents(Events, 2).Num(), 1);
	TestEqual(TEXT("mouse begins on its frame"), PlanetScript::DueEvents(Events, 5).Num(), 1);
	TestEqual(TEXT("mouse spans requested frames"), PlanetScript::DueEvents(Events, 6).Num(), 1);
	TestEqual(TEXT("mouse stops after its span"), PlanetScript::DueEvents(Events, 7).Num(), 0);
	TestEqual(TEXT("last frame includes mouse span"), PlanetScript::LastFrame(Events, Expectations), 6);

	TArray<FString> Failures;
	PlanetScript::Check(Expectations, {2, 2.0, 0.0, 0.0, 1.0}, Failures);
	PlanetScript::Check(Expectations, {3, 0.0, 0.0, 0.0, 1.0}, Failures);
	PlanetScript::Check(Expectations, {4, 0.0, 0.0, 0.0, 2.0}, Failures);
	TestEqual(TEXT("only out-of-range interval sample fails"), Failures.Num(), 1);

	TestFalse(TEXT("rejects invalid action"), PlanetScript::Load(TEXT(R"({"events":[{"frame":0,"key":"W","action":"tap"}],"expectations":[]})"), Events, Expectations, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScriptCameraJumpTest, "UnrealMCPTest.Script.CameraJump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetScriptCameraJumpTest::RunTest(const FString&)
{
	// A transition must not make the view jump: how far the camera moved around the character in one frame.
	TArray<FPlanetScriptEvent> Events;
	TArray<FPlanetScriptExpectation> Expectations;
	FString Error;
	TestTrue(TEXT("camjump is a metric"), PlanetScript::Load(TEXT(R"({"events":[],"expectations":[{"interval":[0,9],"metric":"camjump","min":0,"max":40}]})"), Events, Expectations, Error));
	FPlanetScriptMetrics Smooth{ 3, 0.0, 0.0, 0.0, 1.0 };
	Smooth.CamJump = 12.0;
	FPlanetScriptMetrics Popped = Smooth;
	Popped.CamJump = 250.0;
	TArray<FString> Failures;
	PlanetScript::Check(Expectations, Smooth, Failures);
	TestEqual(TEXT("a smooth frame passes"), Failures.Num(), 0);
	PlanetScript::Check(Expectations, Popped, Failures);
	TestEqual(TEXT("a pop fails"), Failures.Num(), 1);

	// What the player sees: the camera moving more than what it follows travelled. A character put on a seat
	// while the camera stays where it was is no jump; a camera cut is.
	const FVector Cam(1000.0, 0.0, 200.0);
	TestEqual(TEXT("first frame"), PlanetScript::CameraJump(FVector::ZeroVector, Cam, 0.0, false), 0.0);
	TestEqual(TEXT("still camera"), PlanetScript::CameraJump(Cam, Cam, 0.0, true), 0.0);
	TestEqual(TEXT("moving with the pawn"), PlanetScript::CameraJump(Cam, Cam + FVector(11.0, 0.0, 0.0), 12.0, true), 0.0);
	TestEqual(TEXT("cut"), PlanetScript::CameraJump(Cam, Cam + FVector(0.0, 0.0, 512.0), 12.0, true), 500.0);
	return true;
}

#endif
