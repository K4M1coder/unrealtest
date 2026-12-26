#include "PlanetHerd.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetHerdTests
{
	using namespace PlanetHerd;

	int32 Number(const TCHAR* Name)
	{
		for (int32 i = 0; i < PlanetFauna::NumSpecies(); ++i) if (!FCString::Strcmp(PlanetFauna::GetSpecies(i).Name, Name)) return i;
		return INDEX_NONE;
	}

	/** A group run without the engine, as PlanetHerdMass does it. */
	struct FRun
	{
		int32 Species;
		FMind Mind;
		TArray<FAnimal> All;
		TArray<FThreat> Threats;
		double Now = 100.0;
		float QuickestTurn = 0.f, WorstSlide = 0.f, WorstHop = 0.f;

		FRun(const TCHAR* Name, int32 Count, int32 Seed = 5) : Species(Number(Name)) { Begin(Species, Seed, Count, Now, Mind, All); }
		void Do(EDoing What, double For, const FVector3f& Goal = FVector3f::ZeroVector) { Mind.Doing = What; Mind.Until = Now + For; Mind.Goal = Goal; Mind.Used = Now + 1.0e6; }
		void Step(float Dt = 1.f / 30.f)
		{
			auto Free = [](const FVector3f&) { return true; };
			FAround Scene{ Now, Dt, true, Threats, {}, Free };
			Think(Species, Scene, All, Mind);
			FGrid Grid;
			Grid.Build(All, Reach(Species));
			TArray<FAnimal> Next;
			Next.SetNum(All.Num());
			for (int32 i = 0; i < All.Num(); ++i)
			{
				Next[i] = Move(Species, Scene, Mind, All, Grid, i);
				const FVector3f Gone = Next[i].At - All[i].At;
				WorstHop = FMath::Max(WorstHop, Gone.Size() / Dt);
				if (Gone.Size() > 0.05f) WorstSlide = FMath::Max(WorstSlide, 1.f - FVector3f::DotProduct(Gone.GetSafeNormal(), Next[i].Nose));
				QuickestTurn = FMath::Max(QuickestTurn, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector3f::DotProduct(All[i].Nose, Next[i].Nose), -1.f, 1.f))) / Dt);
			}
			All = MoveTemp(Next);
			Now += Dt;
		}
		void Run(double Seconds) { for (double End = Now + Seconds; Now < End;) Step(); }
		FVector3f Middle() const { FVector3f Sum(0.f); for (const FAnimal& A : All) Sum += A.At; return Sum / float(All.Num()); }
		float Speed() const { float Sum = 0.f; for (const FAnimal& A : All) Sum += A.Speed; return Sum / All.Num(); }
		/** 1 all look the same way, 0 anyhow. */
		float Order() const { FVector3f Sum(0.f); for (const FAnimal& A : All) Sum += A.Nose; return Sum.Size() / All.Num(); }
		float Closest() const
		{
			float Best = UE_BIG_NUMBER;
			for (int32 i = 0; i < All.Num(); ++i) for (int32 j = 0; j < i; ++j) Best = FMath::Min(Best, FVector3f::Dist(All[i].At, All[j].At));
			return Best;
		}
	};
}

// G27: from the lone animal to several hundreds, and most groups near the usual size of their kind.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHerdSizeTest, "UnrealMCPTest.Planet.HerdSizes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetHerdSizeTest::RunTest(const FString&)
{
	using namespace PlanetHerdTests;
	for (int32 i = 0; i < PlanetFauna::NumSpecies(); ++i)
	{
		const PlanetFauna::FSpecies& S = PlanetFauna::GetSpecies(i);
		if (Lives(S)) TestTrue(FString::Printf(TEXT("%s has ways of its own"), S.Name), !FCString::Strcmp(ConductOf(i).Name, S.Name));
	}
	for (const TCHAR* Name : { TEXT("Bison"), TEXT("Reindeer"), TEXT("Red Deer"), TEXT("Starling"), TEXT("Elephant") })
	{
		const int32 Kind = Number(Name);
		const FConduct& C = ConductOf(Kind);
		int32 Least = MAX_int32, Most = 0, Alone = 0;
		TArray<int32> Sizes;
		for (int32 Seed = 0; Seed < 2000; ++Seed)
		{
			const int32 N = SizeOf(Kind, Seed);
			TestEqual(TEXT("the same for a seed"), N, SizeOf(Kind, Seed));
			Alone += N == 1; Least = FMath::Min(Least, N); Most = FMath::Max(Most, N);
			Sizes.Add(N);
		}
		Sizes.Sort();
		AddInfo(FString::Printf(TEXT("%s: %d to %d, middle one %d, %d %% alone"), Name, Least, Most, Sizes[1000], Alone / 20));
		TestTrue(TEXT("the middle one is near the usual"), Sizes[1000] > C.Usual * 0.6 && Sizes[1000] < C.Usual * 1.6);
		TestTrue(TEXT("some are large"), Most > C.Most * 0.7);
		TestTrue(TEXT("as many loners as said"), FMath::Abs(Alone / 2000.0 - C.Alone) < 0.03);
	}
	return true;
}

// Nobody slides sideways, spins, jumps, walks through another or leaves its land, whatever the group does.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHerdBodyTest, "UnrealMCPTest.Planet.HerdBodies", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetHerdBodyTest::RunTest(const FString&)
{
	using namespace PlanetHerdTests;
	struct FCase { const TCHAR* Name; int32 Count; };
	for (const FCase& K : { FCase{ TEXT("Bison"), 120 }, FCase{ TEXT("Elephant"), 14 }, FCase{ TEXT("Gazelle"), 60 }, FCase{ TEXT("Grey Wolf"), 7 }, FCase{ TEXT("Starling"), 250 },
		FCase{ TEXT("Sardine School"), 300 }, FCase{ TEXT("Wild Goose"), 17 }, FCase{ TEXT("Snow Hare"), 1 }, FCase{ TEXT("Harbour Seal"), 30 }, FCase{ TEXT("Blue Whale"), 2 } })
	{
		FRun R(K.Name, K.Count);
		const FConduct& C = ConductOf(R.Species);
		const PlanetFauna::FSpecies& S = PlanetFauna::GetSpecies(R.Species);
		R.Run(60.0);
		// Then someone comes running into the middle of them.
		FThreat T;
		T.Noise = 1.6f;
		T.At = R.Middle() + FVector3f(3000.f, 0.f, 0.f);
		R.Threats = { T };
		for (int32 i = 0; i < 300; ++i) { R.Threats[0].At += (R.Middle() - R.Threats[0].At).GetSafeNormal() * (700.f / 30.f); R.Step(); }
		float Farthest = 0.f;
		for (const FAnimal& A : R.All) Farthest = FMath::Max(Farthest, A.At.Size());
		AddInfo(FString::Printf(TEXT("%s x%d: slide %.4f, turn %.0f deg/s, fastest %.0f cm/s, closest %.0f cm, farthest %.0f m of %.0f"), K.Name, K.Count, R.WorstSlide, R.QuickestTurn, R.WorstHop, R.Closest(), Farthest / 100.f, Territory(R.Species, K.Count) / 100.0));
		TestTrue(TEXT("it goes where its nose points"), R.WorstSlide < 0.002f);
		TestTrue(TEXT("it turns no faster than its weight allows"), R.QuickestTurn < C.Turn * 1.05f);
		TestTrue(TEXT("no hop"), R.WorstHop < S.FleeSpeedCms * 1.6);
		TestTrue(TEXT("it stays near its land"), Farthest < 2.0 * Territory(R.Species, K.Count));
		if (K.Count > 1) TestTrue(TEXT("nobody stands in another"), R.Closest() > 0.16 * S.SizeCm);
	}
	return true;
}

// Each kind answers in its own way to someone who comes near.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHerdFearTest, "UnrealMCPTest.Planet.HerdFears", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetHerdFearTest::RunTest(const FString&)
{
	using namespace PlanetHerdTests;
	/** Someone stands Metres away from the edge of a group that feeds: what is it doing some seconds later? */
	auto Meet = [](const TCHAR* Name, int32 Count, double Metres, float Noise, double Seconds = 8.0)
	{
		FRun R(Name, Count);
		R.Do(EDoing::Feed, 60.0);
		R.Run(10.0);
		float Edge = 0.f;
		for (const FAnimal& A : R.All) Edge = FMath::Max(Edge, A.At.X);
		FThreat T;
		T.Noise = Noise;
		T.At = FVector3f(Edge + float(Metres) * 100.f, R.Middle().Y, 0.f);
		R.Threats = { T };
		R.Mind.Used = 0.0;
		R.Run(Seconds);
		return R;
	};
	const FRun Deer = Meet(TEXT("Red Deer"), 14, 40.0, 1.f), Hidden = Meet(TEXT("Red Deer"), 14, 40.0, 0.4f), Bison = Meet(TEXT("Bison"), 60, 25.0, 1.f), Buffalo = Meet(TEXT("Bison"), 60, 6.0, 1.6f);
	const FRun Gazelle = Meet(TEXT("Gazelle"), 40, 30.0, 1.f), Hare = Meet(TEXT("Snow Hare"), 1, 15.0, 1.f), Lion = Meet(TEXT("Lioness"), 6, 20.0, 1.f, 2.5), Camel = Meet(TEXT("Camel"), 10, 15.0, 1.f);
	// Before the edge of their land turns them all back the same way.
	const FRun Together = Meet(TEXT("Red Deer"), 14, 40.0, 1.f, 3.5), Apart = Meet(TEXT("Gazelle"), 40, 30.0, 1.f, 3.5);
	AddInfo(FString::Printf(TEXT("cm/s after 8 s: deer %.0f (crouching %.0f), bison %.0f and %.0f, gazelle %.0f, hare %.0f, lioness %.0f, camel %.0f; order deer %.2f gazelle %.2f"),
		Deer.Speed(), Hidden.Speed(), Bison.Speed(), Buffalo.Speed(), Gazelle.Speed(), Hare.Speed(), Lion.Speed(), Camel.Speed(), Together.Order(), Apart.Order()));
	TestTrue(TEXT("deer run"), Deer.Mind.Doing == EDoing::Flee && Deer.Speed() > 900.f);
	TestTrue(TEXT("not from someone who crouches"), Hidden.Mind.Doing != EDoing::Flee);
	TestTrue(TEXT("bison face it"), Bison.Mind.Doing == EDoing::Watch && FVector3f::DotProduct(Bison.All[0].Nose, FVector3f::ForwardVector) > 0.5f);
	TestTrue(TEXT("until it is too near"), Buffalo.Mind.Doing == EDoing::Flee);
	TestTrue(TEXT("gazelles scatter, deer keep together"), Apart.Order() < Together.Order() - 0.05f);
	TestTrue(TEXT("a hare does not move"), Hare.Speed() < 5.f);
	TestTrue(TEXT("a lioness looks"), Lion.Mind.Doing == EDoing::Watch && Lion.Speed() < 30.f);
	TestTrue(TEXT("camels walk off"), Camel.Mind.Doing == EDoing::Travel && Camel.Speed() > 120.f && Camel.Speed() < 700.f);
	return true;
}

// News crosses a group as it does in nature: a wave through a flock, one after the other through a herd (docs/specs/faune.md, sources).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHerdNewsTest, "UnrealMCPTest.Planet.HerdNews", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetHerdNewsTest::RunTest(const FString&)
{
	using namespace PlanetHerdTests;
	/** Seconds until a tenth, then nine tenths of them do it, and the size of the group, m. */
	auto Spread = [](const TCHAR* Name, int32 Count, EDoing From, EDoing To)
	{
		FRun R(Name, Count);
		R.Do(From, 1000.0);
		R.Run(8.0);
		for (FAnimal& A : R.All) A.Does = From;
		int32 First = 0;
		for (int32 i = 1; i < R.All.Num(); ++i) if (R.All[i].At.X > R.All[First].At.X) First = i;
		float Wide = 0.f;
		for (const FAnimal& A : R.All) Wide = FMath::Max(Wide, FVector3f::Dist(A.At, R.All[First].At));
		R.Mind.OldGoal = R.Mind.Goal;
		R.Mind.OldAway = R.Mind.Away;
		Change(R.Mind, To, R.All[First].At, R.Now);
		R.Mind.Until = R.Now + 60.0;
		R.Mind.Goal = R.Middle() + FVector3f(60000.f, 0.f, 0.f);
		const double Began = R.Now;
		FVector3f Out(-1.f, -1.f, Wide / 100.f);
		while (R.Now < Began + 30.0 && Out.Y < 0.f)
		{
			R.Step(1.f / 60.f);
			int32 Told = 0;
			for (const FAnimal& A : R.All) Told += A.Does == To;
			if (Out.X < 0.f && Told * 10 >= R.All.Num()) Out.X = float(R.Now - Began);
			if (Told * 10 >= R.All.Num() * 9) Out.Y = float(R.Now - Began);
		}
		return Out;
	};
	const FVector3f Birds = Spread(TEXT("Starling"), 600, EDoing::Travel, EDoing::Flee), Fish = Spread(TEXT("Sardine School"), 700, EDoing::Travel, EDoing::Flee);
	const FVector3f Leave = Spread(TEXT("Bison"), 120, EDoing::Feed, EDoing::Travel), Run = Spread(TEXT("Red Deer"), 20, EDoing::Feed, EDoing::Flee);
	for (const auto& [Name, T] : { TPair<const TCHAR*, FVector3f>(TEXT("starlings take fright"), Birds), { TEXT("sardines take fright"), Fish }, { TEXT("bison leave"), Leave }, { TEXT("deer bolt"), Run } })
		AddInfo(FString::Printf(TEXT("%s: a tenth after %.2f s, nine tenths after %.2f s, over %.0f m"), Name, T.X, T.Y, T.Z));
	TestTrue(TEXT("a wave through the flock, not all at once"), Birds.Y > 0.6f * Birds.Z / 13.4f * 0.7f && Birds.Y < Birds.Z / 13.4f + 0.3f);
	TestTrue(TEXT("a wave through the school"), Fish.Y > 0.1f && Fish.Y < Fish.Z / 7.45f + 0.3f);
	TestTrue(TEXT("a herd leaves over several seconds"), Leave.Y - Leave.X > 2.f && Leave.Y < 25.f);
	TestTrue(TEXT("but takes fright at once"), Run.Y < 2.f);

	// Wolves around something that does not run: on every side, by two rules alone.
	FRun Pack(TEXT("Grey Wolf"), 6);
	const FVector3f Prey = Pack.Middle() + FVector3f(4000.f, 0.f, 0.f);
	Pack.Do(EDoing::Chase, 1000.0, Prey);
	Pack.Mind.Hungry = 1.0e9;
	Pack.Run(25.0);
	FVector3f Sum(0.f);
	float Far = 0.f;
	for (const FAnimal& A : Pack.All) { Sum += (A.At - Prey).GetSafeNormal(); Far = FMath::Max(Far, FVector3f::Dist(A.At, Prey)); }
	AddInfo(FString::Printf(TEXT("wolves: lopsided %.2f (1 all on one side), farthest %.0f m"), Sum.Size() / 6.f, Far / 100.f));
	TestTrue(TEXT("the pack surrounds its prey"), Sum.Size() / 6.f < 0.5f && Far < 2500.f);
	return true;
}

// Resting, feeding and on the march they do not look alike, and elephants go in a file where bison go abreast.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetHerdDayTest, "UnrealMCPTest.Planet.HerdDays", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetHerdDayTest::RunTest(const FString&)
{
	using namespace PlanetHerdTests;
	FRun Rest(TEXT("Red Deer"), 20);
	Rest.Do(EDoing::Rest, 60.0);
	Rest.Run(20.0);
	int32 Lying = 0;
	for (const FAnimal& A : Rest.All) Lying += A.Lie > 0.9f;
	TestTrue(FString::Printf(TEXT("most lie, some watch: %d of 20"), Lying), Lying > 12 && Lying < 20);
	Rest.Do(EDoing::Travel, 60.0, FVector3f(9000.f, 0.f, 0.f));
	Rest.Run(12.0);
	TestTrue(FString::Printf(TEXT("they got up and left: %.0f cm/s"), Rest.Speed()), Rest.Speed() > 120.f);

	FRun Feed(TEXT("Bison"), 60);
	Feed.Do(EDoing::Feed, 200.0);
	int32 Down = 0, Seen = 0;
	for (int32 i = 0; i < 30; ++i) { Feed.Run(1.0); for (const FAnimal& A : Feed.All) { Down += A.Graze > 0.5f; ++Seen; } }
	TestTrue(FString::Printf(TEXT("heads down %.0f %% of the time"), 100.0 * Down / Seen), Down > 0.35 * Seen && Down < 0.9 * Seen);

	/** Length of the group along its way against its width. */
	auto March = [this](const TCHAR* Name, int32 Count)
	{
		FRun R(Name, Count);
		R.Do(EDoing::Travel, 200.0, R.Middle() + FVector3f(60000.f, 0.f, 0.f));
		R.Run(50.0);
		const FVector3f M = R.Middle();
		float X = 0.f, Y = 0.f;
		for (const FAnimal& A : R.All) { X += FMath::Square(A.At.X - M.X); Y += FMath::Square(A.At.Y - M.Y); }
		AddInfo(FString::Printf(TEXT("%s on the march: %.0f m long, %.0f m wide, order %.2f, %.0f cm/s"), Name, FMath::Sqrt(X / Count) / 100.f, FMath::Sqrt(Y / Count) / 100.f, R.Order(), R.Speed()));
		TestTrue(TEXT("all the same way"), R.Order() > 0.9f);
		return FMath::Sqrt(X / FMath::Max(1.f, Y));
	};
	const float Elephants = March(TEXT("Elephant"), 12), Bison = March(TEXT("Bison"), 60);
	TestTrue(TEXT("elephants in a file"), Elephants > 4.f);
	TestTrue(TEXT("bison abreast"), Bison < 1.6f);

	// A pack hungry near its prey stalks it, then runs.
	FRun Pack(TEXT("Grey Wolf"), 6);
	Pack.Mind.Hungry = 0.0;
	bool bStalked = false, bRan = false;
	const FVector3f Prey = Pack.Middle() + FVector3f(9000.f, 0.f, 0.f);
	for (int32 i = 0; i < 30 * 70 && !bRan; ++i)
	{
		auto Free = [](const FVector3f&) { return true; };
		FAround Scene{ Pack.Now, 1.f / 30.f, true, {}, Prey, Free };
		Think(Pack.Species, Scene, Pack.All, Pack.Mind);
		FGrid Grid;
		Grid.Build(Pack.All, Reach(Pack.Species));
		TArray<FAnimal> Next;
		for (int32 a = 0; a < Pack.All.Num(); ++a) Next.Add(Move(Pack.Species, Scene, Pack.Mind, Pack.All, Grid, a));
		Pack.All = Next;
		Pack.Now += Scene.Dt;
		bStalked |= Pack.Mind.Doing == EDoing::Stalk;
		bRan |= Pack.Mind.Doing == EDoing::Chase && Pack.Speed() > 800.f;
	}
	TestTrue(TEXT("the pack stalks"), bStalked);
	TestTrue(TEXT("then runs"), bRan);

	// Cost of a large herd without any help.
	FRun Many(TEXT("Reindeer"), 500);
	const double Began = FPlatformTime::Seconds();
	for (int32 i = 0; i < 60; ++i) Many.Step();
	const double Ms = (FPlatformTime::Seconds() - Began) * 1000.0 / 60.0;
	AddInfo(FString::Printf(TEXT("500 reindeer: %.2f ms a step on one thread"), Ms));
	TestTrue(TEXT("500 animals under 3 ms"), Ms < 3.0);
	return true;
}

#endif
