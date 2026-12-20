#include "Misc/AutomationTest.h"
#include "PlanetCover.h"

#if WITH_DEV_AUTOMATION_TESTS

/** A viewer flies over one face; squares take some frames to be made, and are forgotten soon after they stop being drawn. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCoverTest, "CodexMCPTest.Cover.NothingDrawnLeavesBeforeItsReplacement",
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

#endif
