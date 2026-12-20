#include "PlanetOutfit.h"

namespace PlanetOutfit
{
	/** Rings of points swept into a skin; the ends are closed unless the rings come back to the first. */
	void Sweep(FPlanetSection& Out, int32 Rings, int32 Sides, bool bLoop, TFunctionRef<FVector(int32 Ring, double Turn)> At, TFunctionRef<FLinearColor(int32 Ring)> Colour)
	{
		const int32 First = Out.Vertices.Num(), FirstTriangle = Out.Triangles.Num();
		auto Add = [&Out](const FVector& P, const FLinearColor& C, const FVector2D& Uv)
		{
			Out.Vertices.Add(P);
			Out.Normals.Add(FVector::ZeroVector);
			Out.Colors.Add(C);
			Out.TintRG.Add(Uv);
			Out.TintB.Add(FVector2D::ZeroVector);
		};
		double Along = 0.0;
		FVector Last = At(0, 0.0);
		for (int32 r = 0; r < Rings; ++r)
		{
			Along += FVector::Dist(Last, At(r, 0.0));
			Last = At(r, 0.0);
			for (int32 s = 0; s < Sides; ++s) Add(At(r, 2.0 * PI * s / Sides), Colour(r), FVector2D(30.0 * s / Sides, Along));
		}
		auto Skin = [&](int32 R0, int32 R1)
		{
			for (int32 s = 0; s < Sides; ++s)
			{
				const int32 A = First + R0 * Sides + s, B = First + R0 * Sides + (s + 1) % Sides, C = First + R1 * Sides + s, D = First + R1 * Sides + (s + 1) % Sides;
				Out.Triangles.Append({ A, B, C, B, D, C });
			}
		};
		for (int32 r = 0; r + 1 < Rings; ++r) Skin(r, r + 1);
		if (bLoop) Skin(Rings - 1, 0);
		else
		{
			for (const int32 R : { 0, Rings - 1 })
			{
				FVector Middle = FVector::ZeroVector;
				for (int32 s = 0; s < Sides; ++s) Middle += Out.Vertices[First + R * Sides + s] / Sides;
				const int32 Tip = Out.Vertices.Num();
				Add(Middle, Colour(R), FVector2D::ZeroVector);
				for (int32 s = 0; s < Sides; ++s)
				{
					const int32 A = First + R * Sides + s, B = First + R * Sides + (s + 1) % Sides;
					if (R == 0) Out.Triangles.Append({ B, A, Tip });
					else Out.Triangles.Append({ A, B, Tip });
				}
			}
		}
		// Turned outwards, whatever way the rings run.
		const FVector Inside = Out.Vertices[First];
		double Volume = 0.0;
		for (int32 t = FirstTriangle; t < Out.Triangles.Num(); t += 3)
		{
			const FVector A = Out.Vertices[Out.Triangles[t]] - Inside, B = Out.Vertices[Out.Triangles[t + 1]] - Inside, C = Out.Vertices[Out.Triangles[t + 2]] - Inside;
			Volume += FVector::DotProduct(A, FVector::CrossProduct(C, B));
		}
		for (int32 t = FirstTriangle; t < Out.Triangles.Num(); t += 3)
		{
			if (Volume < 0.0) Swap(Out.Triangles[t + 1], Out.Triangles[t + 2]);
			const int32 A = Out.Triangles[t], B = Out.Triangles[t + 1], C = Out.Triangles[t + 2];
			const FVector Face = FVector::CrossProduct(Out.Vertices[C] - Out.Vertices[A], Out.Vertices[B] - Out.Vertices[A]);
			for (const int32 V : { A, B, C }) Out.Normals[V] += Face;
		}
		for (int32 v = First; v < Out.Vertices.Num(); ++v)
		{
			if (!Out.Normals[v].Normalize()) Out.Normals[v] = FVector::UpVector;
		}
	}

	/** A shape turned around the upright axis at Centre, longer from front to back like a head. */
	void Turned(FPlanetSection& Out, const FVector& Centre, TConstArrayView<FVector2D> Profile, double Long, double BrimRise, const FLinearColor& Main, const FLinearColor& Trim, int32 TrimFrom, int32 TrimTo)
	{
		Sweep(Out, Profile.Num(), 32, false, [&](int32 r, double T)
		{
			const double R = Profile[r].X, X = FMath::Cos(T);
			const double Rise = BrimRise * FMath::Square(X) * FMath::SmoothStep(12.0, 24.0, R);
			return Centre + FVector(R * X, R * FMath::Sin(T) * Long, Profile[r].Y + Rise);
		}, [&](int32 r) { return r >= TrimFrom && r <= TrimTo ? Trim : Main; });
	}

	/** A cushion: a box with round edges. */
	void Cushion(FPlanetSection& Out, const FVector& Centre, const FVector& Half, double Squareness, const FLinearColor& Colour)
	{
		constexpr int32 Rings = 18;
		auto Round = [Squareness](double V) { return FMath::Sign(V) * FMath::Pow(FMath::Abs(V), 2.0 / Squareness); };
		Sweep(Out, Rings, 32, false, [&](int32 r, double T)
		{
			const double Tilt = PI * (double(r + 0.15) / (Rings - 0.7) - 0.5);
			const double Wide = Round(FMath::Cos(Tilt));
			return Centre + Half * FVector(Wide * Round(FMath::Cos(T)), Wide * Round(FMath::Sin(T)), Round(FMath::Sin(Tilt)));
		}, [&](int32) { return Colour; });
	}

	/** A band or a rope along a path. Across: its width along the direction Side, Thick: the other way. */
	void Band(FPlanetSection& Out, TConstArrayView<FVector> Path, bool bLoop, double Across, double Thick, TFunctionRef<FVector(int32)> Side, TFunctionRef<FLinearColor(int32)> Colour)
	{
		const int32 N = Path.Num();
		Sweep(Out, N, 12, bLoop, [&](int32 r, double T)
		{
			const FVector Along = (Path[bLoop ? (r + 1) % N : FMath::Min(r + 1, N - 1)] - Path[bLoop ? (r + N - 1) % N : FMath::Max(r - 1, 0)]).GetSafeNormal();
			const FVector U = FVector::VectorPlaneProject(Side(r), Along).GetSafeNormal(), V = FVector::CrossProduct(Along, U);
			return Path[r] + U * (Across * FMath::Cos(T)) + V * (Thick * FMath::Sin(T));
		}, Colour);
	}

	TArray<FVector> Smooth(TConstArrayView<FVector> Knots, int32 PerSpan)
	{
		TArray<FVector> Out;
		for (int32 k = 0; k + 1 < Knots.Num(); ++k)
		{
			const FVector P0 = Knots[FMath::Max(k - 1, 0)], P1 = Knots[k], P2 = Knots[k + 1], P3 = Knots[FMath::Min(k + 2, Knots.Num() - 1)];
			for (int32 i = 0; i < PerSpan; ++i) Out.Add(FMath::CubicInterp(P1, (P2 - P0) * 0.5, P2, (P3 - P1) * 0.5, double(i) / PerSpan));
		}
		Out.Add(Knots.Last());
		return Out;
	}

	constexpr double HeadY = 2.0;      // middle of the head, in front of the spine
}

const TArray<PlanetOutfit::FOutfit>& PlanetOutfit::All()
{
	using F = FLinearColor;
	static const TArray<FOutfit> Outfits = {
		{ TEXT("Randonnée"), false, F::White, F::White, F::White, F::White, F::White, F::White, {} },
		{ TEXT("Explorateur"), true, F(0.23f, 0.16f, 0.075f), F(0.42f, 0.35f, 0.23f), F(0.16f, 0.13f, 0.085f), F(0.12f, 0.06f, 0.03f), F(0.17f, 0.115f, 0.055f), F(0.07f, 0.035f, 0.018f), { EAccessory::Hat, EAccessory::Pack } },
		{ TEXT("Nomade"), true, F(0.2f, 0.07f, 0.03f), F(0.5f, 0.42f, 0.3f), F(0.09f, 0.07f, 0.055f), F(0.07f, 0.04f, 0.025f), F(0.28f, 0.05f, 0.025f), F(0.55f, 0.36f, 0.12f), { EAccessory::Scarf, EAccessory::Cape } },
		{ TEXT("Polaire"), true, F(0.05f, 0.16f, 0.34f), F(0.62f, 0.68f, 0.74f), F(0.045f, 0.06f, 0.09f), F(0.12f, 0.13f, 0.15f), F(0.55f, 0.07f, 0.05f), F(0.75f, 0.75f, 0.72f), { EAccessory::Beanie, EAccessory::Scarf, EAccessory::Pack } },
		{ TEXT("Forestier"), true, F(0.045f, 0.085f, 0.035f), F(0.12f, 0.13f, 0.07f), F(0.06f, 0.05f, 0.035f), F(0.05f, 0.03f, 0.02f), F(0.035f, 0.075f, 0.04f), F(0.2f, 0.13f, 0.05f), { EAccessory::Hat, EAccessory::Cape } },
	};
	return Outfits;
}

FName PlanetOutfit::Bone(EAccessory Kind)
{
	switch (Kind)
	{
	case EAccessory::Hat:
	case EAccessory::Beanie: return TEXT("head");
	case EAccessory::Scarf: return TEXT("neck_01");
	default: return TEXT("spine_05");
	}
}

void PlanetOutfit::Build(EAccessory Kind, const FLinearColor& Main, const FLinearColor& Trim, FPlanetSection& Out)
{
	auto Plain = [&](int32) { return Main; };
	switch (Kind)
	{
	case EAccessory::Hat:
	{
		// Felt: crown, band, brim over and under, then back up inside.
		static const FVector2D Profile[] = { { 1.0, 183.0 }, { 5.0, 184.2 }, { 8.2, 184.0 }, { 9.8, 182.0 }, { 10.6, 178.0 }, { 11.0, 174.6 }, { 11.5, 174.4 }, { 11.7, 171.4 }, { 11.4, 171.0 },
			{ 13.0, 170.3 }, { 17.0, 170.2 }, { 21.0, 170.6 }, { 23.6, 171.2 }, { 24.0, 170.8 }, { 23.5, 170.4 }, { 21.0, 169.8 }, { 17.0, 169.4 }, { 12.0, 169.6 }, { 10.8, 171.0 }, { 10.4, 177.0 }, { 8.0, 181.5 }, { 1.0, 182.0 } };
		Turned(Out, FVector(0.0, HeadY, -3.0), Profile, 1.14, 4.0, Main, Trim, 6, 7);
		break;
	}
	case EAccessory::Beanie:
	{
		static const FVector2D Profile[] = { { 1.0, 188.0 }, { 5.0, 187.0 }, { 8.4, 184.0 }, { 10.4, 180.0 }, { 11.2, 175.5 }, { 11.4, 173.6 }, { 12.3, 173.2 }, { 12.6, 170.5 }, { 12.3, 167.8 },
			{ 11.2, 167.4 }, { 10.8, 172.0 }, { 9.8, 180.0 }, { 1.0, 186.0 } };
		Turned(Out, FVector(0.0, HeadY, -4.0), Profile, 1.12, 0.0, Main, Trim, 6, 8);
		Cushion(Out, FVector(0.0, HeadY, 186.0), FVector(3.6), 2.0, Trim);
		break;
	}
	case EAccessory::Pack:
	{
		Cushion(Out, FVector(0.0, -25.0, 118.0), FVector(15.0, 9.0, 21.0), 4.0, Main);
		Cushion(Out, FVector(0.0, -25.5, 139.0), FVector(15.6, 10.0, 5.0), 3.2, Trim);
		Cushion(Out, FVector(0.0, -34.5, 111.0), FVector(11.0, 5.0, 11.5), 3.2, Main * 0.8f);
		for (const double Edge : { -1.0, 1.0 })
		{
			const FVector Knots[] = { { 8.0 * Edge, -17.0, 136.0 }, { 9.0 * Edge, -10.0, 146.0 }, { 10.0 * Edge, 1.0, 148.0 }, { 11.0 * Edge, 10.5, 139.0 }, { 12.0 * Edge, 13.0, 126.0 }, { 14.5 * Edge, 8.0, 112.0 }, { 15.5 * Edge, -4.0, 104.0 }, { 12.0 * Edge, -18.0, 101.0 } };
			const TArray<FVector> Path = Smooth(Knots, 5);
			Band(Out, Path, false, 2.8, 0.8, [](int32) { return FVector(1.0, 0.0, 0.15); }, [&](int32) { return Trim; });
		}
		// The bedroll under it.
		TArray<FVector> Roll;
		for (int32 i = 0; i <= 14; ++i) Roll.Add(FVector(-19.0 + 38.0 * i / 14.0, -25.0, 91.5));
		Band(Out, Roll, false, 6.2, 6.2, [](int32) { return FVector::UpVector; }, [&](int32 i) { return i == 3 || i == 11 ? Trim * 0.5f : FMath::Lerp(Main, FLinearColor(0.3f, 0.3f, 0.28f), 0.5f); });
		break;
	}
	case EAccessory::Scarf:
	{
		for (int32 Coil = 0; Coil < 2; ++Coil)
		{
			TArray<FVector> Loop;
			for (int32 i = 0; i < 48; ++i)
			{
				const double T = 2.0 * PI * i / 48.0, Fold = 0.6 * FMath::Sin(T * 5.0 + Coil * 2.0);
				Loop.Add(FVector((9.6 - Coil * 0.9 + Fold) * FMath::Cos(T), 1.0 + (10.2 - Coil * 0.9 + Fold) * FMath::Sin(T), 146.0 + Coil * 4.6 - 2.2 * FMath::Sin(T + Coil * 0.6)));
			}
			Band(Out, Loop, true, 3.1, 2.5, [](int32) { return FVector::UpVector; }, [&](int32 i) { return i % 12 < 2 ? Trim : Main; });
		}
		break;
	}
	case EAccessory::Cape:
	{
		TArray<FVector> Collar;
		for (int32 i = 0; i < 48; ++i)
		{
			const double T = 2.0 * PI * i / 48.0;
			Collar.Add(FVector(16.8 * FMath::Cos(T), -0.5 + 13.2 * FMath::Sin(T), 146.0 - 4.5 * FMath::Max(0.0, FMath::Sin(T)) - 1.5 * FMath::Square(FMath::Cos(T))));
		}
		Band(Out, Collar, true, 2.6, 1.6, [](int32) { return FVector::UpVector; }, Plain);
		Cushion(Out, FVector(0.0, 14.2, 141.5), FVector(2.4, 1.2, 2.4), 2.4, Trim);
		break;
	}
	default: break;
	}
}

PlanetOutfit::FHanging PlanetOutfit::Hanging(EAccessory Kind)
{
	FHanging Out;
	if (Kind == EAccessory::Cape)
	{
		for (int32 i = 0; i < 15; ++i)
		{
			const double A = FMath::DegreesToRadians(-105.0 + 15.0 * i);
			Out.Top.Add(FVector(17.6 * FMath::Sin(A), -0.5 - 14.0 * FMath::Cos(A), 146.0 - 1.5 * FMath::Square(FMath::Sin(A))));
		}
		Out.Length = 92.0;
		Out.Flare = 1.7;
		Out.Rows = 20;
	}
	else if (Kind == EAccessory::Scarf)
	{
		for (int32 i = 0; i < 5; ++i) Out.Top.Add(FVector(-11.0 + 3.2 * i, -11.5 - 0.25 * i, 147.0));
		Out.Length = 62.0;
		Out.Flare = 1.0;
		Out.Rows = 16;
	}
	return Out;
}
