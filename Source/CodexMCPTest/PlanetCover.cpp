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
		// One level at a time: the finer squares start from the look of the one they replace, which is Key when Key is on the screen.
		const bool bWhole = Shown.Contains(Key) && !bFinerShown;
		for (int32 i = 0; i < 4; ++i)
		{
			const FPlanetKey Child = Key.Child(i);
			if (!bWhole) Missing += Resolve(Child, Visible) ? 0 : 1;
			else if (Want(Child, ENow::Absent) == EWant::Nothing) continue;
			else if (Ready(Child)) Visible.Add(Child);
			else ++Missing;
		}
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

double FPlanetBlend::Target(double Away)
{
	return FMath::SmoothStep(Own, Coarse, Away);
}

bool FPlanetBlend::MayMerge(const FPlanetKey& Key) const
{
	const double* Share = Shares.Find(Key);
	if (Share && *Share < 1.0) return false;
	for (int32 i = 0; i < 4; ++i)
	{
		if (Shares.Contains(Key.Child(i))) return false;
	}
	return true;
}

bool FPlanetBlend::MaySplit(const FPlanetKey& Key) const
{
	return Of(Key) <= 0.0;
}

double FPlanetBlend::Of(const FPlanetKey& Key) const
{
	const double* Share = Key.Level > 0 ? Shares.Find(Key.Parent()) : nullptr;
	return Share ? *Share : 0.0;
}

void FPlanetBlend::Update(const TArray<FPlanetKey>& Before, const TArray<FPlanetKey>& Now, TFunctionRef<double(const FPlanetKey&)> Away, double Dt)
{
	TSet<FPlanetKey> Groups;
	for (const FPlanetKey& Key : Now)
	{
		if (Key.Level > 0) Groups.Add(Key.Parent());
	}
	for (auto It = Shares.CreateIterator(); It; ++It)
	{
		if (!Groups.Contains(It->Key)) It.RemoveCurrent();
	}
	TSet<FPlanetKey> Was;
	for (const FPlanetKey& Group : Groups)
	{
		// Over a group that hides finer squares, the shape these end on is its own.
		bool bFiner = false;
		for (int32 i = 0; i < 4 && !bFiner; ++i) bFiner = Groups.Contains(Group.Child(i));
		const double Want = bFiner ? 0.0 : Target(Away(Group));
		if (double* Share = Shares.Find(Group))
		{
			const double Most = MostPerSecond * Dt;
			*Share = FMath::Clamp(Want, *Share - Most, *Share + Most);
			// Exact at both ends: the change of square waits for it.
			if (FMath::Abs(*Share - Want) < 1.0e-6) *Share = Want;
			continue;
		}
		if (Was.Num() == 0) Was.Append(Before);
		bool bMerged = false;
		for (const FPlanetKey& Key : Before)
		{
			// One of the four has just taken the place of finer squares: they left it at its own look.
			if (Key.Level < Group.Level + 2) continue;
			FPlanetKey Up = Key;
			while (Up.Level > Group.Level) Up = Up.Parent();
			if (Up == Group)
			{
				bMerged = true;
				break;
			}
		}
		Shares.Add(Group, Was.Contains(Group) ? 1.0 : bMerged ? 0.0 : Want);
	}
}
