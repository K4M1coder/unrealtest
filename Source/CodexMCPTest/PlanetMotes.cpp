#include "PlanetMotes.h"
#include "PlanetRandom.h"

namespace PlanetMotes
{
	EKind KindFor(EPlanetBiome Biome)
	{
		switch (Biome)
		{
		case EPlanetBiome::Grassland:
		case EPlanetBiome::HighPlains:
		case EPlanetBiome::Savanna:
		case EPlanetBiome::Marsh: return EKind::Pollen;
		case EPlanetBiome::Forest:
		case EPlanetBiome::TropicalForest:
		case EPlanetBiome::MountainForest: return EKind::Leaves;
		case EPlanetBiome::Snow:
		case EPlanetBiome::Glacier: return EKind::Snow;
		default: return EKind::None;
		}
	}

	double FallSpeed(EKind Kind)
	{
		return Kind == EKind::Rain ? 850.0 : Kind == EKind::Snow ? 70.0 : Kind == EKind::Leaves ? 90.0 : Kind == EKind::Marine ? 0.8 : 6.0;
	}

	double FSkyline::Over(const FVector& Place) const
	{
		const FIntPoint C = Which(Place);
		const FColumn& Found = Columns[Slot(C)];
		return Found.At == C ? Found.Top : UE_BIG_NUMBER;
	}

	void FSkyline::Refresh(const FVector& Eye, TFunctionRef<double(const FVector&)> Measure)
	{
		Middle = Which(Eye);
		int32 Left = Columns[Slot(Middle)].At == FIntPoint(MAX_int32, MAX_int32) ? Side * Side : PerFrame;
		auto Take = [&](int32 Index, bool bOnlyNew)
		{
			// The nearest first: at speed the far ones wait.
			static const TArray<FIntPoint> Order = []
			{
				TArray<FIntPoint> All;
				for (int32 i = 0; i < Side * Side; ++i) All.Emplace(i / Side - Side / 2, i % Side - Side / 2);
				All.StableSort([](const FIntPoint& A, const FIntPoint& B) { return A.SizeSquared() < B.SizeSquared(); });
				return All;
			}();
			const FIntPoint C = Middle + Order[Index];
			FColumn& Here = Columns[Slot(C)];
			if (bOnlyNew && Here.At == C) return;
			Here.Top = Measure(FVector((C.X + 0.5) * Column, (C.Y + 0.5) * Column, Eye.Z));
			Here.At = C;
			--Left;
		};
		for (int32 i = 0; i < Side * Side && Left > 0; ++i) Take(i, true);
		// The world turns under the player: no measure is kept for long.
		for (; Left > 0 && Left <= PerFrame; Next = (Next + 1) % (Side * Side)) Take(Next, false);
	}

	void FSkyline::Tops(TArrayView<float> Out) const
	{
		for (int32 i = 0; i < Side * Side; ++i)
		{
			const FIntPoint C = Columns[i].At, Off = C - Middle;
			const bool bKnown = C.X != MAX_int32 && Off.X >= -Side / 2 && Off.X < Side / 2 && Off.Y >= -Side / 2 && Off.Y < Side / 2;
			Out[i] = bKnown ? float(Columns[i].Top) : 1.0e9f;
		}
	}

	FVector Position(EKind Kind, int32 Index, double Time, const FVector& Eye, const FVector& Carried)
	{
		FRandomStream Rng(PlanetRandom::Numbered(Index, 13));
		// Water hides what is small beyond a few metres: the debris of the sea keeps close to the eye.
		const FVector Box = FVector(HalfWidth * 2.0, HalfWidth * 2.0, HalfHeight * 2.0) * (Kind == EKind::Marine ? MarineReach : 1.0);
		const FVector Start(Rng.FRand() * Box.X, Rng.FRand() * Box.Y, Rng.FRand() * Box.Z);
		const double Own = 0.7 + 0.6 * Rng.FRand();
		const double Turn = Rng.FRand() * 2.0 * PI;

		// How fast each kind falls and how much it flutters, cm/s and cm.
		const double Fall = FallSpeed(Kind);
		const double Flutter = Kind == EKind::Rain ? 0.0 : Kind == EKind::Snow ? 14.0 : Kind == EKind::Leaves ? 35.0 : Kind == EKind::Marine ? 9.0 : 22.0;
		const FVector Drift = (Carried - FVector(0.0, 0.0, Fall * Time)) * Own;
		const FVector Sway(FMath::Sin(Time * Own * 1.3 + Turn), FMath::Cos(Time * Own * 0.9 + Turn), 0.4 * FMath::Sin(Time * 2.1 * Own + Turn));

		FVector Local = Start + Drift + Sway * Flutter - Eye;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			Local[Axis] -= Box[Axis] * FMath::FloorToDouble(Local[Axis] / Box[Axis] + 0.5);
		}
		return Eye + Local;
	}
}
