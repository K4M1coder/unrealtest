#include "PlanetCover.h"

FPlanetCover::FPlanetCover(TFunctionRef<EWant(const FPlanetKey&, ENow)> InWant, TFunctionRef<bool(const FPlanetKey&)> InReady, const TArray<FPlanetKey>& InShown)
	: Want(InWant), Ready(InReady), Shown(InShown)
{
	for (FPlanetKey Key : InShown)
	{
		while (Key.Level > 0)
		{
			Key = Key.Parent();
			bool bKnown = false;
			Above.Add(Key, &bKnown);
			if (bKnown) break;
		}
	}
}

void FPlanetCover::Keep(const FPlanetKey& Key, TArray<FPlanetKey>& Visible) const
{
	for (int32 i = 0; i < 4; ++i)
	{
		const FPlanetKey Child = Key.Child(i);
		if (Shown.Contains(Child)) Visible.Add(Child);
		else if (Above.Contains(Child)) Keep(Child, Visible);
	}
}

bool FPlanetCover::Resolve(const FPlanetKey& Key, TArray<FPlanetKey>& Visible)
{
	const bool bFinerShown = Above.Contains(Key);
	const EWant Wanted = Want(Key, bFinerShown ? ENow::Finer : Shown.Contains(Key) ? ENow::Whole : ENow::Absent);
	if (Wanted == EWant::Nothing) return true;
	if (Wanted == EWant::Split)
	{
		const int32 Start = Visible.Num();
		const int32 GapsBefore = Gaps;
		int32 Missing = 0;
		for (int32 i = 0; i < 4; ++i) Missing += Resolve(Key.Child(i), Visible) ? 0 : 1;
		if (Missing == 0) return true;
		// The squares around the missing one stay: where it goes, nothing was drawn either.
		if (bFinerShown)
		{
			Gaps += Missing;
			return true;
		}
		// The coarser square stays until its four children exist.
		Visible.SetNum(Start);
		Gaps = GapsBefore;
	}
	if (Ready(Key)) Visible.Add(Key);
	else if (bFinerShown) Keep(Key, Visible);
	else return false;
	return true;
}
