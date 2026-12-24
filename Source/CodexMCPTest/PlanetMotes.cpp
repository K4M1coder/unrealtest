#include "PlanetMotes.h"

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

	FVector Position(EKind Kind, int32 Index, double Time, const FVector& Eye, const FVector& Wind)
	{
		FRandomStream Rng(Index * 7919 + 13);
		// Water hides what is small beyond a few metres: the debris of the sea keeps close to the eye.
		const FVector Box = FVector(HalfWidth * 2.0, HalfWidth * 2.0, HalfHeight * 2.0) * (Kind == EKind::Marine ? MarineReach : 1.0);
		const FVector Start(Rng.FRand() * Box.X, Rng.FRand() * Box.Y, Rng.FRand() * Box.Z);
		const double Own = 0.7 + 0.6 * Rng.FRand();
		const double Turn = Rng.FRand() * 2.0 * PI;

		// How fast each kind falls and how much it flutters, cm/s and cm.
		const double Fall = FallSpeed(Kind);
		const double Flutter = Kind == EKind::Rain ? 0.0 : Kind == EKind::Snow ? 14.0 : Kind == EKind::Leaves ? 35.0 : Kind == EKind::Marine ? 9.0 : 22.0;
		const FVector Drift = (Wind * WindDrag - FVector(0.0, 0.0, Fall)) * (Own * Time);
		const FVector Sway(FMath::Sin(Time * Own * 1.3 + Turn), FMath::Cos(Time * Own * 0.9 + Turn), 0.4 * FMath::Sin(Time * 2.1 * Own + Turn));

		FVector Local = Start + Drift + Sway * Flutter - Eye;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			Local[Axis] -= Box[Axis] * FMath::FloorToDouble(Local[Axis] / Box[Axis] + 0.5);
		}
		return Eye + Local;
	}
}
