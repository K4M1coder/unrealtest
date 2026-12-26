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

	/** A point of the helmet: Turn from the front, Tilt from level, Out of its skin. */
	FVector OnHelmet(double Turn, double Tilt, double Out)
	{
		const FVector Half(17.5 + Out, 19.0 + Out, 18.5 + Out);
		return FVector(0.0, HeadY + 1.0, 168.5) + Half * FVector(FMath::Cos(Tilt) * FMath::Sin(Turn), FMath::Cos(Tilt) * FMath::Cos(Turn), FMath::Sin(Tilt));
	}
	/** Edge of the visor, seen from the front: wider than high, round corners. */
	FVector2D VisorEdge(double T)
	{
		auto Round = [](double V) { return FMath::Sign(V) * FMath::Pow(FMath::Abs(V), 0.72); };
		return FVector2D(FMath::DegreesToRadians(66.0) * Round(FMath::Cos(T)), FMath::DegreesToRadians(4.0 + 33.0 * Round(FMath::Sin(T))));
	}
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
		{ TEXT("Combinaison spatiale"), true, F(0.62f, 0.62f, 0.6f), F(0.7f, 0.7f, 0.68f), F(0.6f, 0.6f, 0.58f), F(0.2f, 0.2f, 0.21f), F(0.72f, 0.72f, 0.7f), F(0.62f, 0.13f, 0.03f), { EAccessory::Helmet, EAccessory::Visor, EAccessory::LifePack } },
	};
	return Outfits;
}

int32 PlanetOutfit::Suit()
{
	return All().Num() - 1;
}

FName PlanetOutfit::Bone(EAccessory Kind)
{
	switch (Kind)
	{
	case EAccessory::Hat:
	case EAccessory::Beanie:
	case EAccessory::Helmet:
	case EAccessory::Visor: return TEXT("head");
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
	case EAccessory::Helmet:
	{
		// The shell, closed: the visor lies over its front.
		Sweep(Out, 20, 40, false, [&](int32 r, double T) { return OnHelmet(T, PI * ((r + 0.15) / 19.3 - 0.5), 0.0); }, [&](int32 r) { return r < 4 ? Trim * 0.25f : Main; });
		// The frame of the visor.
		TArray<FVector> Frame;
		for (int32 i = 0; i < 48; ++i)
		{
			const FVector2D E = VisorEdge(2.0 * PI * i / 48.0);
			Frame.Add(OnHelmet(E.X, E.Y, 0.3));
		}
		Band(Out, Frame, true, 1.1, 1.1, [](int32) { return FVector::ForwardVector; }, [&](int32) { return Main * 0.25f; });
		// The locking ring at the neck, and a lamp on each side.
		TArray<FVector> Ring;
		for (int32 i = 0; i < 40; ++i) Ring.Add(FVector(14.5 * FMath::Cos(2.0 * PI * i / 40.0), HeadY - 1.0 + 15.0 * FMath::Sin(2.0 * PI * i / 40.0), 152.5));
		Band(Out, Ring, true, 1.6, 1.6, [](int32) { return FVector::UpVector; }, [&](int32) { return FLinearColor(0.3f, 0.31f, 0.33f); });
		for (const double Edge : { -1.0, 1.0 }) Cushion(Out, OnHelmet(Edge * 1.32, 0.35, 1.2), FVector(1.6, 4.0, 2.2), 3.0, Trim);
		break;
	}
	case EAccessory::Visor:
	{
		// A lens a little proud of the shell: its middle bulges, its edge sinks under the frame.
		Sweep(Out, 12, 48, false, [&](int32 r, double T)
		{
			const double R = FMath::Max(0.02, double(r) / 11.0);
			const FVector2D E = VisorEdge(T), Middle(0.0, FMath::DegreesToRadians(4.0));
			const FVector2D At = Middle + (E - Middle) * R;
			return OnHelmet(At.X, At.Y, 0.9 * (1.0 - R * R * R) - 0.1);
		}, Plain);
		break;
	}
	case EAccessory::LifePack:
	{
		// The life support on the back, its two bottles, the thrusters at its corners, the control box on the chest.
		Cushion(Out, FVector(0.0, -27.0, 124.0), FVector(21.0, 11.0, 29.0), 5.0, Main);
		Cushion(Out, FVector(0.0, -38.0, 133.0), FVector(13.0, 2.4, 10.0), 5.0, Main * 0.8f);
		Cushion(Out, FVector(0.0, -38.6, 114.0), FVector(13.0, 2.0, 2.2), 4.0, Trim);
		for (const double Edge : { -1.0, 1.0 })
		{
			TArray<FVector> Bottle;
			for (int32 i = 0; i <= 12; ++i) Bottle.Add(FVector(9.5 * Edge, -25.0, 78.0 + 18.0 * i / 12.0));
			Band(Out, Bottle, false, 6.5, 6.5, [](int32) { return FVector::ForwardVector; }, [&](int32 i) { return i == 2 || i == 10 ? Trim : FLinearColor(0.35f, 0.36f, 0.38f); });
			for (const double Up : { 99.0, 150.0 }) Cushion(Out, FVector(22.5 * Edge, -27.0, Up), FVector(3.4, 4.0, 3.4), 3.0, FLinearColor(0.12f, 0.12f, 0.13f));
			// Over the shoulder and under the arm.
			const FVector Strap[] = { { 10.0 * Edge, -17.0, 140.0 }, { 11.0 * Edge, -9.0, 149.0 }, { 12.0 * Edge, 2.0, 150.0 }, { 12.5 * Edge, 12.0, 140.0 }, { 13.0 * Edge, 14.5, 126.0 }, { 16.0 * Edge, 9.0, 112.0 }, { 17.0 * Edge, -4.0, 106.0 }, { 14.0 * Edge, -18.0, 104.0 } };
			const TArray<FVector> Path = Smooth(Strap, 5);
			Band(Out, Path, false, 2.6, 0.9, [](int32) { return FVector(1.0, 0.0, 0.15); }, [&](int32) { return FLinearColor(0.16f, 0.16f, 0.17f); });
			// A hose from the pack to the box.
			const FVector Hose[] = { { 18.0 * Edge, -20.0, 116.0 }, { 23.0 * Edge, -6.0, 113.0 }, { 20.0 * Edge, 12.0, 116.0 }, { 8.0 * Edge, 19.0, 121.0 } };
			const TArray<FVector> Tube = Smooth(Hose, 8);
			Band(Out, Tube, false, 1.5, 1.5, [](int32) { return FVector::UpVector; }, [&](int32 i) { return i % 2 ? Trim * 0.7f : Main * 0.7f; });
		}
		Cushion(Out, FVector(0.0, 18.5, 122.0), FVector(10.5, 4.5, 8.0), 5.0, Main);
		Cushion(Out, FVector(0.0, 22.6, 124.5), FVector(6.5, 0.9, 2.8), 5.0, FLinearColor(0.02f, 0.05f, 0.07f));
		for (int32 i = -1; i <= 1; ++i) Cushion(Out, FVector(4.0 * i, 22.8, 118.0), FVector(1.2, 1.2, 1.2), 2.0, i ? Trim : FLinearColor(0.08f, 0.3f, 0.1f));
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
			Out.Top.Add(FVector(17.6 * FMath::Sin(A), -0.5 - 17.0 * FMath::Cos(A), 146.0 - 1.5 * FMath::Square(FMath::Sin(A))));
		}
		Out.Length = 92.0;
		Out.Flare = 1.7;
		Out.Rows = 20;
	}
	else if (Kind == EAccessory::Scarf)
	{
		// Over the chest: behind, it would run into a pack or a cape.
		for (int32 i = 0; i < 5; ++i) Out.Top.Add(FVector(11.0 - 3.2 * i, 11.5 + 0.25 * i, 147.0));
		Out.Length = 62.0;
		Out.Flare = 1.0;
		Out.Rows = 16;
	}
	return Out;
}
