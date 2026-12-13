#include "Misc/AutomationTest.h"
#include "PlanetScript.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScriptRulesTest, "CodexMCPTest.Script.Rules",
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

#endif
