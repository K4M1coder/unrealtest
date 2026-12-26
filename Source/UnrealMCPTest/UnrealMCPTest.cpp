#include "Modules/ModuleManager.h"

#include "PlanetSticks.h"

class FPlanetModule final : public FDefaultGameModuleImpl
{
public:
	// The keys of the joysticks must exist before anything reads a binding.
	virtual void StartupModule() override { PlanetSticks::AddKeys(); }
	virtual void ShutdownModule() override { PlanetSticks::Stop(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FPlanetModule, UnrealMCPTest, "UnrealMCPTest");
