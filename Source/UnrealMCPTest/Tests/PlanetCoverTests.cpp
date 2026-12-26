#include "Misc/AutomationTest.h"
#include "PlanetCover.h"

#if WITH_DEV_AUTOMATION_TESTS

/** A viewer flies over one face; squares take some frames to be made, and are forgotten soon after they stop being drawn. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCoverTest, "UnrealMCPTest.Cover.NothingDrawnLeavesBeforeItsReplacement",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetCoverTest::RunTest(const FString&)
{
	constexpr int32 Finest = 6, Cells = 1 << Finest;
	struct FSquare { int32 ReadyAt = 0; int32 Used = 0; };
	TMap<FPlanetKey, FSquare> Squares;
	TArray<FPlanetKey> Shown;
	TArray<int32> Before;
	Before.Init(-1, Cells * Cells);
	int32 Lost = 0, Twice = 0, Coarsest = 0, Swaps = 0;
	for (int32 Frame = 0; Frame < 1500; ++Frame)
	{
		const FVector2D View(0.1 + 0.8 * Frame / 1500.0, 0.5 + 0.2 * FMath::Sin(Frame / 90.0));
		auto Away = [&View](const FPlanetKey& Key)
		{
			const double Size = 1.0 / (1 << Key.Level);
			const FVector2D Low(Key.X * Size, Key.Y * Size), High = Low + FVector2D(Size, Size);
			return FVector2D(FMath::Max3(Low.X - View.X, 0.0, View.X - High.X), FMath::Max3(Low.Y - View.Y, 0.0, View.Y - High.Y)).Size();
		};
		auto Want = [&Away](const FPlanetKey& Key, FPlanetCover::ENow Now)
		{
			if (Away(Key) > 0.4) return FPlanetCover::EWant::Nothing;
			return Key.Level < Finest && Away(Key) < (Now == FPlanetCover::ENow::Finer ? 1.4 : 1.2) / (1 << Key.Level) ? FPlanetCover::EWant::Split : FPlanetCover::EWant::Whole;
		};
		auto Ready = [&Squares, Frame](const FPlanetKey& Key)
		{
			FSquare& Square = Squares.FindOrAdd(Key, { Frame + 4 + int32(GetTypeHash(Key) % 13), Frame });
			Square.Used = Frame;
			return Square.ReadyAt <= Frame;
		};
		FPlanetCover Cover(Want, Ready, Shown);
		TArray<FPlanetKey> Visible;
		Cover.Resolve(FPlanetKey{}, Visible);
		TArray<int32> Now;
		Now.Init(-1, Cells * Cells);
		for (const FPlanetKey& Key : Visible)
		{
			Squares.FindOrAdd(Key).Used = Frame;
			const int32 Side = 1 << (Finest - Key.Level);
			for (int32 y = Key.Y * Side; y < (Key.Y + 1) * Side; ++y)
			{
				for (int32 x = Key.X * Side; x < (Key.X + 1) * Side; ++x)
				{
					Twice += Now[y * Cells + x] >= 0;
					Now[y * Cells + x] = Key.Level;
				}
			}
		}
		for (int32 i = 0; i < Now.Num(); ++i)
		{
			const FPlanetKey Cell{ 0, Finest, i % Cells, i / Cells };
			if (Away(Cell) > 0.39) continue;
			// Drawn a frame ago, inside the horizon, and gone.
			Lost += Before[i] >= 0 && Now[i] < 0;
			// At most one level coarser at once: the viewer moves by far less than a square in a frame.
			if (Before[i] >= 0 && Now[i] >= 0) Coarsest = FMath::Max(Coarsest, Before[i] - Now[i]);
			Swaps += Before[i] != Now[i];
		}
		Before = Now;
		Shown = Visible;
		for (auto It = Squares.CreateIterator(); It; ++It)
		{
			if (Frame - It->Value.Used > 20) It.RemoveCurrent();
		}
	}
	TestTrue(TEXT("the flight does change squares"), Swaps > 1000);
	TestEqual(TEXT("ground lost"), Lost, 0);
	TestEqual(TEXT("ground drawn twice"), Twice, 0);
	TestTrue(FString::Printf(TEXT("levels lost at once: %d"), Coarsest), Coarsest <= 1);
	return true;
}

/** The same flight, with squares late to come: a square is only swapped for others while both look alike (T319). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBlendTest, "UnrealMCPTest.Cover.SquaresAreSwappedOnlyWhenAlike",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetBlendTest::RunTest(const FString&)
{
	constexpr int32 Finest = 6;
	TMap<FPlanetKey, int32> ReadyAt;
	TArray<FPlanetKey> Shown;
	FPlanetBlend Blend;
	int32 Splits = 0, Merges = 0, Unlike = 0, Blended = 0;
	double Fastest = 0.0;
	TMap<FPlanetKey, double> Last;
	for (int32 Frame = 0; Frame < 3000; ++Frame)
	{
		// There and back, slowly then fast.
		const double Turn = Frame < 2000 ? Frame / 2000.0 : (Frame - 2000) / 250.0;
		const FVector2D View(0.5 + 0.4 * FMath::Sin(Turn * 2.0 * PI), 0.5 + 0.2 * FMath::Cos(Turn * 4.0 * PI));
		auto Away = [&View](const FPlanetKey& Key)
		{
			const double Size = 1.0 / (1 << Key.Level);
			const FVector2D Low(Key.X * Size, Key.Y * Size), High = Low + FVector2D(Size, Size);
			return FVector2D(FMath::Max3(Low.X - View.X, 0.0, View.X - High.X), FMath::Max3(Low.Y - View.Y, 0.0, View.Y - High.Y)).Size() / (1.4 * Size);
		};
		auto Want = [&](const FPlanetKey& Key, FPlanetCover::ENow Now)
		{
			using EWant = FPlanetCover::EWant;
			if (Key.Level >= Finest) return EWant::Whole;
			const bool bNear = Away(Key) < 1.0;
			if (Now == FPlanetCover::ENow::Finer) return bNear || !Blend.MayMerge(Key) ? EWant::Split : EWant::Whole;
			return bNear && (Now == FPlanetCover::ENow::Absent || Blend.MaySplit(Key)) ? EWant::Split : EWant::Whole;
		};
		auto Ready = [&](const FPlanetKey& Key) { return ReadyAt.FindOrAdd(Key, Frame + 4 + int32(GetTypeHash(Key) % 13)) <= Frame; };
		FPlanetCover Cover(Want, Ready, Shown);
		TArray<FPlanetKey> Visible;
		Cover.Resolve(FPlanetKey{}, Visible);
		const FPlanetBlend Was = Blend;
		Blend.Update(Shown, Visible, Away, 1.0 / 60.0);
		const TSet<FPlanetKey> Before(Shown), Now(Visible);
		for (const FPlanetKey& Key : Visible)
		{
			const double Share = Blend.Of(Key);
			Blended += Share > 0.0 && Share < 1.0;
			if (Before.Contains(Key))
			{
				Fastest = FMath::Max(Fastest, FMath::Abs(Share - Was.Of(Key)));
				continue;
			}
			if (Key.Level > 0 && Before.Contains(Key.Parent()))
			{
				++Splits;
				Unlike += Share != 1.0 || Was.Of(Key.Parent()) != 0.0;
			}
			else if (Before.Contains(Key.Child(0)))
			{
				++Merges;
				Unlike += Was.Of(Key.Child(0)) != 1.0 || Share > FPlanetBlend::MostPerSecond / 60.0 + 1.0e-9;
			}
			else for (FPlanetKey Up = Key; Up.Level > 0;)
			{
				// Two levels at once.
				Up = Up.Parent();
				Unlike += Before.Contains(Up);
			}
		}
		Shown = Visible;
	}
	TestTrue(FString::Printf(TEXT("squares split (%d) and merge (%d)"), Splits, Merges), Splits > 200 && Merges > 50);
	TestEqual(TEXT("squares swapped for others that look different"), Unlike, 0);
	TestTrue(TEXT("some are on the way"), Blended > 1000);
	TestTrue(FString::Printf(TEXT("none faster than a second for the whole way (%.4f a frame)"), Fastest), Fastest <= FPlanetBlend::MostPerSecond / 60.0 + 1.0e-9);
	return true;
}

#endif
