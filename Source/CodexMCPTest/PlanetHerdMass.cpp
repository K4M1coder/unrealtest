#include "PlanetHerdMass.h"
#include "Async/ParallelFor.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "MassExecutor.h"
#include "MassProcessingContext.h"

UPlanetHerdProcessor::UPlanetHerdProcessor() : Animals(*this)
{
	// Run by FPlanetHerds alone, in its own world of entities.
	bAutoRegisterWithProcessingPhases = false;
	ExecutionFlags = uint8(EProcessorExecutionFlags::All);
}

void UPlanetHerdProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Animals.AddRequirement<FPlanetAnimalFragment>(EMassFragmentAccess::ReadWrite);
	Animals.AddConstSharedRequirement<FPlanetHerdFragment>();
}

void UPlanetHerdProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	if (!Herds) return;
	Animals.ParallelForEachEntityChunk(Context, [this](FMassExecutionContext& Chunk)
	{
		FPlanetHerds::FHerd& H = Herds->All[Chunk.GetConstSharedFragment<FPlanetHerdFragment>().Herd];
		if (!H.bTurn) return;
		const PlanetHerd::FAround Around{ Herds->Now, H.Dt, H.bAwake, H.Threats, H.Prey, H.CanGo };
		for (FPlanetAnimalFragment& One : Chunk.GetMutableFragmentView<FPlanetAnimalFragment>())
		{
			One.Animal = PlanetHerd::Move(H.Species, Around, H.Mind, H.Were, H.Grid, One.Member);
			H.Are[One.Member] = One.Animal;
		}
	}, FMassEntityQuery::EParallelExecutionFlags::AutoBalance);
}

FPlanetHerds::FPlanetHerds(UObject& Owner)
{
	Manager = MakeShared<FMassEntityManager>(&Owner);
	Manager->Initialize();
	Manager->PostInitialize();
	const UScriptStruct* Parts[] = { FPlanetAnimalFragment::StaticStruct(), FPlanetHerdFragment::StaticStruct() };
	Kind = Manager->CreateArchetype(Parts);
	Processor = NewObject<UPlanetHerdProcessor>(&Owner, NAME_None, RF_Transient);
	Processor->Herds = this;
	Processor->CallInitialize(&Owner, Manager.ToSharedRef());
}

FPlanetHerds::~FPlanetHerds()
{
	if (Processor) Processor->Herds = nullptr;
	Manager->Deinitialize();
}

int32 FPlanetHerds::Add(int32 Species, int32 Seed, int32 Count, double InNow)
{
	int32 Slot = 0;
	while (Slot < All.Num() && All[Slot].bLives) ++Slot;
	if (Slot == All.Num()) All.Add(new FHerd());
	FHerd& H = All[Slot];
	H = FHerd();
	H.Species = Species;
	H.Seed = Seed;
	H.bLives = true;
	H.Last = InNow;
	H.CanGo = [](const FVector3f&) { return true; };
	PlanetHerd::Begin(Species, Seed, Count, InNow, H.Mind, H.Are);
	H.Were = H.Are;
	FPlanetHerdFragment Shared;
	Shared.Herd = Slot;
	FMassArchetypeSharedFragmentValues Values;
	Values.Add(Manager->GetOrCreateConstSharedFragment(Shared));
	Values.Sort();
	{
		const auto Making = Manager->BatchCreateEntities(Kind, Values, Count, H.Who);
		for (int32 i = 0; i < Count; ++i)
		{
			FPlanetAnimalFragment& One = Manager->GetFragmentDataChecked<FPlanetAnimalFragment>(H.Who[i]);
			One.Animal = H.Are[i];
			One.Member = i;
		}
	}
	++Living;
	return Slot;
}

void FPlanetHerds::Remove(int32 Herd)
{
	FHerd& H = All[Herd];
	if (!H.bLives) return;
	Manager->BatchDestroyEntities(H.Who);
	H = FHerd();
	--Living;
}

int32 FPlanetHerds::Step(double InNow)
{
	Now = InNow;
	TArray<FHerd*, TInlineAllocator<64>> Turn;
	int32 Moved = 0;
	for (FHerd& H : All)
	{
		H.bTurn = H.bLives && H.Every >= 0.f && Now - H.Last >= H.Every && Now > H.Last;
		if (!H.bTurn) continue;
		H.Dt = float(FMath::Min(Now - H.Last, 0.2));
		H.Last = Now;
		H.Were = H.Are;
		Moved += H.Are.Num();
		Turn.Add(&H);
		// What it decides asks the planet about the ground: here, not on the threads.
		PlanetHerd::Think(H.Species, { Now, H.Dt, H.bAwake, H.Threats, H.Prey, H.CanGo }, H.Were, H.Mind);
	}
	if (Turn.IsEmpty()) return 0;
	ParallelFor(Turn.Num(), [&Turn](int32 i) { Turn[i]->Grid.Build(Turn[i]->Were, PlanetHerd::Reach(Turn[i]->Species)); });
	UE::Mass::FProcessingContext Context(Manager, Turn[0]->Dt);
	UE::Mass::Executor::Run(*Processor, Context);
	return Moved;
}
