#include "PlanetSeaFlora.h"
#include "PlanetSkin.h"
#include "Engine/StaticMesh.h"

namespace PlanetSeaFlora
{
	namespace
	{
		using namespace PlanetSkin;

		// Name, biome; depth (cm): from, full to, gone by; water (C): from, full from, gone by; per 100 m2, scales, tier.
		const FPlant GPlants[] = {
			{ TEXT("Posidonia"),   TEXT("Underwater"), { 60.0, 1400.0, 3000.0 },     { 6.0, 11.0, 34.0 },  60.f, 0.8f, 1.5f, 0 },
			{ TEXT("Kelp"),        TEXT("Underwater"), { 450.0, 2200.0, 3600.0 },    { 1.0, 4.0, 18.0 },   3.0f, 0.7f, 1.3f, 1 },
			{ TEXT("StagCoral"),   TEXT("Underwater"), { 150.0, 2000.0, 4500.0 },    { 20.0, 23.0, 35.0 }, 5.0f, 0.7f, 1.9f, 1 },
			{ TEXT("BrainCoral"),  TEXT("Underwater"), { 120.0, 2500.0, 4500.0 },    { 19.0, 22.0, 35.0 }, 1.6f, 0.5f, 2.0f, 1 },
			{ TEXT("SeaFan"),      TEXT("Underwater"), { 900.0, 6000.0, 22000.0 },   { 7.0, 12.0, 35.0 },  2.0f, 0.6f, 1.6f, 1 },
			{ TEXT("TubeSponge"),  TEXT("Underwater"), { 800.0, 20000.0, 90000.0 },  { 0.5, 2.0, 35.0 },   1.0f, 0.6f, 1.5f, 1 },
			{ TEXT("TubeWorms"),   TEXT("Trench"),     { 20000.0, 2.0e6, 4.0e6 },    { -3.0, -2.0, 14.0 }, 2.0f, 0.7f, 1.6f, 1 },
		};

		float Chance(FRandomStream& R, float A, float B) { return R.FRandRange(A, B); }

		/** A ribbon along Path, Width wide at its middle, facing Face; the share of its sway grows with the distance run. */
		void Ribbon(FMesh& M, TArrayView<const V3> Path, float Width, V3 Face, Rgb Base, Rgb Tip, float SwayFrom, float SwayTo, float Phase, float Frill = 0.f)
		{
			const int32 First = M.Vertices.Num();
			for (int32 i = 0; i < Path.Num(); ++i)
			{
				const float T = float(i) / (Path.Num() - 1);
				const V3 Along = (Path[FMath::Min(i + 1, Path.Num() - 1)] - Path[FMath::Max(i - 1, 0)]).GetSafeNormal();
				V3 Side = V3::CrossProduct(Along, Face).GetSafeNormal();
				if (Side.IsNearlyZero()) Side = V3::RightVector;
				const V3 Up = V3::CrossProduct(Side, Along).GetSafeNormal();
				const float Half = 0.5f * Width * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Pow(FMath::Abs(2.f * T - 0.9f) / 1.1f, 3.f))) + 0.0008f;
				for (int32 s = -1; s <= 1; ++s)
				{
					FVertex V;
					V.Position = Path[i] + Side * (Half * s) + Up * (s == 0 ? 0.f : Half * 0.25f + Frill * FMath::Sin(T * 34.f + (s > 0 ? 0.f : 1.7f)));
					V.Normal = (Up + Side * (0.35f * s)).GetSafeNormal();
					V.Color = FMath::Lerp(Base, Tip, T) * (s == 0 ? 0.85f : 1.f);
					V.Color.A = FMath::Lerp(Base.A, Tip.A, T);
					V.Motion = EMotion::Sway;
					V.Phase = Phase;
					V.Weight = V2(FMath::Lerp(SwayFrom, SwayTo, T * T), 0.f);
					M.Vertices.Add(V);
				}
			}
			for (uint32 i = 0; i + 1 < uint32(Path.Num()); ++i)
			for (uint32 s = 0; s < 2; ++s)
			{
				const uint32 A = First + i * 3 + s, B = A + 1, C = A + 3, D = A + 4;
				M.Triangles.Append({ A, C, B, B, C, D });
			}
		}

		FMesh Posidonia(int32 Detail)
		{
			FMesh M;
			FRandomStream R(11);
			const int32 Blades = Detail == 0 ? 44 : Detail == 1 ? 22 : 10, Steps = Detail == 0 ? 7 : Detail == 1 ? 4 : 3;
			for (int32 b = 0; b < Blades; ++b)
			{
				const float A = Chance(R, 0.f, 2.f * PI), Out = 0.26f * FMath::Sqrt(Chance(R, 0.f, 1.f));
				const V3 Root(FMath::Cos(A) * Out, FMath::Sin(A) * Out, -0.02f);
				const float Long = Chance(R, 0.34f, 0.78f), Lean = Chance(R, 0.05f, 0.45f), Turn = A + Chance(R, -0.9f, 0.9f);
				const V3 Dir(FMath::Cos(Turn), FMath::Sin(Turn), 0.f);
				TArray<V3> Path;
				for (int32 i = 0; i < Steps; ++i)
				{
					const float T = float(i) / (Steps - 1);
					Path.Add(Root + Dir * (Long * Lean * T * T) + V3(0, 0, Long * (T - 0.22f * Lean * T * T)));
				}
				const float Old = Chance(R, 0.f, 1.f);
				const Rgb Green = FMath::Lerp(Rgb(0.035f, 0.115f, 0.022f, 0.5f), Rgb(0.075f, 0.15f, 0.03f, 0.5f), Chance(R, 0.f, 1.f));
				const Rgb End = Old > 0.7f ? Rgb(0.20f, 0.13f, 0.045f, 0.35f) : Green * 1.5f;
				Ribbon(M, Path, Detail == 0 ? 0.013f : Detail == 1 ? 0.024f : 0.05f, Dir, Green * 0.55f, End, 0.f, 0.16f * Long, 0.12f * FMath::Cos(A) + 0.1f * Chance(R, 0.f, 1.f));
			}
			return M;
		}

		FMesh Kelp(int32 Detail)
		{
			FMesh M;
			FRandomStream R(23);
			const Rgb Stipe(0.085f, 0.055f, 0.016f, 0.6f), Leaf(0.16f, 0.105f, 0.022f, 0.6f), Edge(0.24f, 0.17f, 0.035f, 0.6f);
			for (int32 s = 0; s < 5; ++s)
			{
				const float A = s * 2.f * PI / 5.f + Chance(R, -0.4f, 0.4f), Tall = Chance(R, 3.4f, 5.4f), Phase = Chance(R, 0.f, 0.12f);
				const V3 Dir(FMath::Cos(A), FMath::Sin(A), 0.f);
				const int32 Steps = Detail == 0 ? 14 : Detail == 1 ? 8 : 5;
				auto At = [&](float T) { return Dir * (0.10f + 0.34f * T + 0.10f * FMath::Sin(T * 6.f + s)) + V3(0.07f * FMath::Sin(T * 9.f + 2.f * s), 0.07f * FMath::Cos(T * 8.f + s), Tall * T - 0.03f); };
				auto Sway = [&](float T) { return 0.42f * T * T; };
				TArray<V3> Stem;
				for (int32 i = 0; i < Steps; ++i) Stem.Add(At(float(i) / (Steps - 1)));
				// Two crossed strips make a stalk seen from every side.
				Ribbon(M, Stem, 0.026f, V3(1, 0, 0), Stipe, Leaf, 0.f, Sway(1.f), Phase);
				Ribbon(M, Stem, 0.026f, V3(0, 1, 0), Stipe, Leaf, 0.f, Sway(1.f), Phase);
				const int32 Blades = Detail == 0 ? 20 : Detail == 1 ? 12 : 7;
				for (int32 b = 0; b < Blades; ++b)
				{
					const float T = 0.12f + 0.88f * (b + 0.5f) / Blades, Turn = b * 2.4f + s;
					const V3 Root = At(T), Out(FMath::Cos(Turn), FMath::Sin(Turn), 0.f);
					const float Long = Chance(R, 0.45f, 0.85f) * (1.1f - 0.35f * T);
					TArray<V3> Path;
					const int32 N = Detail == 0 ? 8 : Detail == 1 ? 5 : 3;
					for (int32 i = 0; i < N; ++i)
					{
						const float U = float(i) / (N - 1);
						Path.Add(Root + Out * (Long * 0.75f * U) + V3(0, 0, Long * (0.55f * U - 0.75f * U * U)));
					}
					Ribbon(M, Path, (Detail == 2 ? 0.17f : 0.105f) * (1.15f - 0.4f * T), V3(0, 0, 1), Leaf, Edge, Sway(T), Sway(T) + 0.12f, Phase + 0.02f * b, Detail == 0 ? 0.011f : 0.f);
				}
			}
			return M;
		}

		void Branch(FBody& B, FRandomStream& R, V3 From, V3 Dir, float Long, float Radius, int32 Left, bool bFlat, Rgb C, Rgb Tip)
		{
			const V3 To = From + Dir * Long;
			B.Cone(From, To, Radius, Radius * 0.78f, Left > 0 ? C : FMath::Lerp(C, Tip, 0.5f), Radius * 0.9f);
			if (Left == 0)
			{
				B.Cone(To, To + Dir * Long * 0.55f, Radius * 0.76f, Radius * 0.42f, Tip, Radius * 0.6f);
				return;
			}
			const int32 Forks = Left >= 2 && !bFlat ? 3 : 2;
			for (int32 f = 0; f < Forks; ++f)
			{
				V3 Aside = bFlat ? V3(Dir.Z, 0.f, -Dir.X) * (f ? 1.f : -1.f) + V3(0, Chance(R, -0.08f, 0.08f), 0)
					: V3(FMath::Cos(f * 2.f * PI / Forks + Left * 1.3f), FMath::Sin(f * 2.f * PI / Forks + Left * 1.3f), 0.f) * 1.f;
				const float Open = bFlat ? Chance(R, 0.28f, 0.62f) : Chance(R, 0.45f, 0.85f);
				V3 Next = (Dir + Aside * Open + V3(0, 0, bFlat ? 0.10f : 0.28f)).GetSafeNormal();
				Branch(B, R, To, Next, Long * Chance(R, 0.72f, 0.95f), Radius * (bFlat ? 0.74f : 0.82f), Left - 1, bFlat, C, Tip);
			}
		}

		FMesh StagCoral(float Cell)
		{
			FBody B;
			FRandomStream R(37);
			const Rgb C(0.34f, 0.18f, 0.075f, 0.25f), Tip(0.62f, 0.52f, 0.42f, 0.25f);
			B.Ball(V3(0, 0, 0.0f), V3(0.16f, 0.15f, 0.07f), C * 0.7f, 0.04f);
			for (int32 i = 0; i < 6; ++i)
			{
				const float A = i * 1.05f + 0.2f;
				Branch(B, R, V3(FMath::Cos(A) * 0.07f, FMath::Sin(A) * 0.07f, 0.02f), V3(FMath::Cos(A) * 0.75f, FMath::Sin(A) * 0.75f, 0.9f).GetSafeNormal(), 0.13f, 0.024f, 2, false, C, Tip);
			}
			B.Hair = [](const V3& P) { return 0.0045f * (Grain(P * 130.f) - 0.5f); };
			return PlanetSkin::MakeMesh(B, Cell);
		}

		FMesh BrainCoral(float Cell)
		{
			FBody B;
			B.Ball(V3(0, 0, 0.14f), V3(0.36f, 0.34f, 0.27f), Rgb(0.24f, 0.20f, 0.075f, 0.3f), 0.05f);
			B.Ball(V3(0.20f, 0.15f, 0.08f), V3(0.21f, 0.20f, 0.16f), Rgb(0.24f, 0.20f, 0.075f, 0.3f), 0.05f);
			auto Maze = [](const V3& P) { return FMath::Sin(40.f * (Grain(P * 7.f) + 0.45f * Grain(P * 15.f + V3(3.f)))); };
			B.Hair = [Maze](const V3& P) { return 0.010f * Maze(P); };
			B.Paint = [Maze](const V3& P, const V3& N, Rgb& C) { C = FMath::Lerp(Rgb(0.085f, 0.10f, 0.035f, 0.3f), Rgb(0.38f, 0.31f, 0.13f, 0.3f), Smooth01(0.5f + 0.6f * Maze(P))); };
			return PlanetSkin::MakeMesh(B, Cell);
		}

		FMesh SeaFan(float Cell)
		{
			FBody B;
			FRandomStream R(53);
			const Rgb C(0.24f, 0.030f, 0.12f, 0.2f), Tip(0.42f, 0.07f, 0.20f, 0.2f);
			B.bTrunkMoves = false;
			B.Ball(V3(0, 0, 0), V3(0.06f, 0.05f, 0.03f), C * 0.5f, 0.03f);
			for (int32 i = 0; i < 4; ++i)
			{
				const float A = (i - 1.5f) * 0.42f;
				Branch(B, R, V3(0, 0, 0.02f), V3(FMath::Sin(A), 0.f, FMath::Cos(A)), 0.17f, 0.0150f, 4, true, C, Tip);
			}
			FMesh M = PlanetSkin::MakeMesh(B, Cell);
			for (FVertex& V : M.Vertices) { V.Motion = EMotion::Sway; V.Weight = V2(0.05f * FMath::Square(FMath::Max(0.f, V.Position.Z)), 0.f); }
			return M;
		}

		FMesh TubeSponge(float Cell)
		{
			FBody B;
			FRandomStream R(71);
			const Rgb C(0.46f, 0.30f, 0.045f, 0.15f);
			struct FTube { V3 A, Top; float R; };
			TArray<FTube> Tubes;
			for (int32 i = 0; i < 7; ++i)
			{
				const float A = i * 0.9f, Out = i == 0 ? 0.f : Chance(R, 0.10f, 0.16f), Tall = Chance(R, 0.22f, 0.62f), Rad = Chance(R, 0.042f, 0.062f);
				const V3 Root(FMath::Cos(A) * Out, FMath::Sin(A) * Out, 0.f), Top = Root + V3(FMath::Cos(A) * 0.12f, FMath::Sin(A) * 0.12f, Tall);
				B.Cone(Root, Top, Rad * 0.72f, Rad, C, 0.035f);
				Tubes.Add({ Root, Top, Rad });
			}
			B.Hair = [Tubes](const V3& P)
			{
				float Hollow = 0.f;
				for (const FTube& T : Tubes)
				{
					// Hollow from the top down.
					const V3 Axis = (T.Top - T.A).GetSafeNormal();
					const float Along = V3::DotProduct(P - T.Top, Axis), Off = (P - T.Top - Axis * Along).Size();
					Hollow = FMath::Max(Hollow, Smooth01((T.R * 0.68f - Off) / (T.R * 0.2f)) * Smooth01((Along + T.R * 1.2f) / (T.R * 0.6f)));
				}
				return 0.010f * (Grain(V3(P.X * 26.f, P.Y * 26.f, P.Z * 11.f)) - 0.5f) - 0.12f * Hollow;
			};
			B.Paint = [Tubes](const V3& P, const V3& N, Rgb& K)
			{
				for (const FTube& T : Tubes)
				{
					const V3 Axis = (T.Top - T.A).GetSafeNormal();
					const float Along = V3::DotProduct(P - T.Top, Axis), Off = (P - T.Top - Axis * Along).Size();
					if (Along > -T.R * 1.6f) K = FMath::Lerp(K, K * 0.15f, Smooth01((T.R * 0.8f - Off) / (T.R * 0.2f)));
				}
				K *= 0.8f + 0.4f * Grain(P * 40.f);
				K.A = 0.15f;
			};
			return PlanetSkin::MakeMesh(B, Cell);
		}

		FMesh TubeWorms(float Cell)
		{
			FBody B;
			FRandomStream R(89);
			const Rgb Tube(0.50f, 0.48f, 0.42f, 0.35f), Plume(0.46f, 0.018f, 0.014f, 0.6f);
			for (int32 i = 0; i < 16; ++i)
			{
				const float A = i * 2.4f, Out = 0.30f * FMath::Sqrt((i + 0.5f) / 16.f), Tall = Chance(R, 0.45f, 1.05f);
				const V3 Root(FMath::Cos(A) * Out, FMath::Sin(A) * Out, -0.03f);
				const V3 Lean(FMath::Cos(A) * 0.18f, FMath::Sin(A) * 0.18f, 0.f);
				const V3 Mid = Root + Lean * 0.4f + V3(Chance(R, -0.05f, 0.05f), Chance(R, -0.05f, 0.05f), Tall * 0.5f), Top = Root + Lean + V3(0, 0, Tall);
				B.Cone(Root, Mid, 0.018f, 0.021f, Tube, 0.02f);
				B.Cone(Mid, Top, 0.021f, 0.025f, Tube, 0.02f);
				B.Cone(Top + V3(0, 0, 0.005f), Top + V3(0, 0, 0.10f), 0.019f, 0.030f, Plume, 0.006f);
				B.Ball(Top + V3(0, 0, 0.115f), V3(0.034f, 0.034f, 0.028f), Plume, 0.010f);
			}
			B.Hair = [](const V3& P) { return 0.003f * FMath::Sin(P.Z * 170.f + 3.f * Grain(P * 12.f)); };
			FMesh M = PlanetSkin::MakeMesh(B, Cell);
			for (FVertex& V : M.Vertices) { V.Motion = EMotion::Sway; V.Weight = V2(0.03f * FMath::Square(FMath::Max(0.f, V.Position.Z)), 0.f); }
			return M;
		}
	}

	int32 Num() { return UE_ARRAY_COUNT(GPlants); }
	const FPlant& Get(int32 Index) { return GPlants[FMath::Clamp(Index, 0, Num() - 1)]; }
	FString AssetName(int32 Index) { return FString(TEXT("SM_Sea_")) + Get(Index).Name; }

	double Share(const FPlant& P, double DepthCm, double TemperatureC)
	{
		auto Band = [](double V, const double (&B)[3], double In, double Out)
		{
			const double Rise = FMath::Clamp((V - B[0]) / FMath::Max(1.0e-3, In), 0.0, 1.0);
			return FMath::Min(Rise, FMath::Clamp((B[2] - V) / FMath::Max(1.0e-3, Out), 0.0, 1.0));
		};
		return Band(DepthCm, P.Depth, P.Depth[0] * 0.5 + 1.0, P.Depth[2] - P.Depth[1]) * Band(TemperatureC, P.Water, P.Water[1] - P.Water[0], 2.0);
	}

	double Patch(int32 Index, const FVector& Place)
	{
		// Corals, sponges and fans share their reefs; grass and kelp have their own grounds.
		const bool bReef = Index >= 2;
		const FVector P = Place / (Index == 1 ? 4200.0 : 2600.0) + (bReef ? FVector(31.7, 7.3, 11.9) : FVector(0.0, Index * 17.3, 0.0));
		const double N = FMath::PerlinNoise3D(P) + 0.5 * FMath::PerlinNoise3D(P * 2.7 + FVector(5.1));
		return FMath::SmoothStep(-0.12, 0.22, N);
	}

	PlanetSkin::FMesh Build(int32 Index, int32 Detail)
	{
		const float Coarse = Detail == 0 ? 1.f : Detail == 1 ? 2.f : 3.6f;
		switch (Index)
		{
		case 0: return Posidonia(Detail);
		case 1: return Kelp(Detail);
		case 2: return StagCoral(0.0085f * Coarse);
		case 3: return BrainCoral(0.0130f * Coarse);
		case 4: return SeaFan(0.0080f * Coarse);
		case 5: return TubeSponge(0.0110f * Coarse);
		default: return TubeWorms(0.0130f * Coarse);
		}
	}
}

UStaticMesh* UPlanetSeaFloraLibrary::BuildAsset(int32 Index, const FString& Folder, UMaterialInterface* Material)
{
	const float Screens[] = { 1.f, 0.14f, 0.045f };
	TArray<PlanetSkin::FMesh> Levels;
	for (int32 Detail = 0; Detail < 3; ++Detail) Levels.Add(PlanetSeaFlora::Build(Index, Detail));
	return PlanetSkin::WriteAsset(Folder, PlanetSeaFlora::AssetName(Index), Levels, Screens, Material, FVector(40.0, 40.0, 5.0));
}

int32 UPlanetSeaFloraLibrary::PlantCount()
{
	return PlanetSeaFlora::Num();
}
