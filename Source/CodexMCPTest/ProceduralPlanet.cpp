#include "ProceduralPlanet.h"
#include "GeometryCollection/GeometryCollectionActor.h"
#include "GeometryCollection/GeometryCollectionComponent.h"
#include "GeometryCollection/GeometryCollectionObject.h"
#include "GeometryCollection/GeometryCollectionSimulationTypes.h"
#include "PlanetSeaFlora.h"
#include "PlanetWetness.h"
#include "PlanetQuality.h"
#include "PlanetRandom.h"
#include "PlanetExposure.h"
#include "PlanetReentry.h"
#include "PlanetVehicleFx.h"
#include "GameFramework/WorldSettings.h"
#include "PlanetWaves.h"
#include "PlanetSurge.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "PlanetCurl.h"
#include "Components/DecalComponent.h"
#include "PlanetCharacterComponent.h"
#include "PlanetCraft.h"
#include "PlanetFleet.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/ChildActorComponent.h"
#include "ProceduralMeshComponent.h"
#include "PlanetMoves.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Async/Async.h"
#include "ProfilingDebugging/ScopedTimers.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "PlanetAir.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "PlanetUniverse.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "PlanetFaunaView.h"
#include "PlanetHighClouds.h"
#include "PlanetCaves.h"
#include "PlanetGroundMesh.h"
#include "PlanetRollers.h"
#include "PlanetSites.h"
#include "PlanetSitesView.h"
#include "PlanetSky.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Camera/PlayerCameraManager.h"
#include "PlanetView.h"
#include "PlanetSystemView.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"

namespace
{
	constexpr int32 LandQuads = 32;
	constexpr double ThinShoreSpacing = 2000.0;
	constexpr double CoarseSpacing = 10000.0;   // beyond 100 m between two vertices, each stands for the ground around it
	constexpr int32 WaterQuads = 32;   // waves down to 10 m need vertices every 2-3 m
	constexpr double SurfDepth = PlanetSurf::FadeDepth;   // the bed under the rollers is read down to here
	constexpr int32 MaxInFlight = 24;
	// Ground cover, bushes, trees, then grass in rings: a dense carpet around the viewer (small cells)
	// and broad sparse clumps to the horizon (same cells as the ground cover).
	// Far trees: a share of the tree tier on big cells, seen from afar or from a plane.
	constexpr int32 TierCount = 6;
	constexpr int32 TreeTier = 2;
	constexpr int32 CarpetTier = 3;
	constexpr int32 FarGrassTier = 4;
	constexpr int32 FarTreeTier = 5;
	const int32 TierLevel[TierCount] = { 7, 6, 5, 8, 7, 2 };

	bool IsGrassTier(int32 Tier) { return Tier == 0 || Tier == CarpetTier || Tier == FarGrassTier; }

	const FVector FaceN[6] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
	const FVector FaceU[6] = { {0,1,0}, {0,-1,0}, {-1,0,0}, {1,0,0}, {0,1,0}, {0,1,0} };
	const FVector FaceV[6] = { {0,0,1}, {0,0,1}, {0,0,1}, {0,0,1}, {-1,0,0}, {1,0,0} };

	/** U,V in [-1,1]. The tangent warp keeps squares close to equal size. */
	FVector FaceDir(int32 Face, double U, double V)
	{
		const double A = FMath::Tan(U * PI / 4.0), B = FMath::Tan(V * PI / 4.0);
		return (FaceN[Face] + FaceU[Face] * A + FaceV[Face] * B).GetSafeNormal();
	}

	FVector KeyDir(const FPlanetKey& K, double S, double T)
	{
		const double Size = 2.0 / double(1 << K.Level);
		return FaceDir(K.Face, -1.0 + (K.X + S) * Size, -1.0 + (K.Y + T) * Size);
	}

	double KeySize(const FPlanetKey& K, double Radius) { return Radius * (PI / 2.0) / double(1 << K.Level); }

	/** Adds a grid plus a skirt that hides the cracks between levels of detail. With a SkirtReach the skirt
	 *  is a flap slid under the neighbour instead of a wall (a wall of water shows when seen from below). */
	void BuildGrid(FPlanetSection& S, int32 Quads, double SkirtDepth, double SkirtReach, const FVector& Center,
		TFunctionRef<void(int32, int32, FVector&, FVector&, FLinearColor&, FLinearColor&)> Vertex)
	{
		const int32 N = Quads + 1;
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				FVector P, Nm;
				FLinearColor C, Tint = FLinearColor::White;
				Vertex(i, j, P, Nm, C, Tint);
				// The biome tint travels in two texture coordinates; the vertex colour holds the weights.
				S.TintRG.Emplace(Tint.R, Tint.G);
				S.TintB.Emplace(Tint.B, Tint.A);
				S.Vertices.Add(P - Center);
				S.Normals.Add(Nm);
				S.Colors.Add(C);
			}
		}

		// Unreal's front face normal is (V1-V2)x(V0-V2).
		auto AddTri = [&S](int32 A, int32 B, int32 C, const FVector& Outward)
		{
			const FVector Face = FVector::CrossProduct(S.Vertices[B] - S.Vertices[C], S.Vertices[A] - S.Vertices[C]);
			if (FVector::DotProduct(Face, Outward) < 0.0) Swap(B, C);
			S.Triangles.Add(A);
			S.Triangles.Add(B);
			S.Triangles.Add(C);
		};

		for (int32 j = 0; j < Quads; ++j)
		{
			for (int32 i = 0; i < Quads; ++i)
			{
				const int32 A = j * N + i;
				const FVector Up = (S.Vertices[A] + Center).GetSafeNormal();
				AddTri(A, A + 1, A + N, Up);
				AddTri(A + 1, A + N + 1, A + N, Up);
			}
		}

		// Skirt, one edge at a time, facing away from the square.
		const FVector Middle = S.Vertices[(Quads / 2) * N + Quads / 2];
		for (int32 Edge = 0; Edge < 4; ++Edge)
		{
			auto Index = [N, Quads, Edge](int32 k)
			{
				switch (Edge)
				{
				case 0: return k;
				case 1: return Quads * N + k;
				case 2: return k * N;
				default: return k * N + Quads;
				}
			};
			const int32 First = S.Vertices.Num();
			for (int32 k = 0; k < N; ++k)
			{
				const int32 Src = Index(k);
				const FVector P = S.Vertices[Src];
				const FVector Down = -(P + Center).GetSafeNormal();
				const FVector Nm = S.Normals[Src];
				const FLinearColor C = S.Colors[Src];
				S.Vertices.Add(P + Down * SkirtDepth + FVector::VectorPlaneProject(P - Middle, Down).GetSafeNormal() * SkirtReach);
				S.Normals.Add(Nm);
				S.Colors.Add(C);
				S.TintRG.Add(FVector2D(S.TintRG[Src]));
				S.TintB.Add(FVector2D(S.TintB[Src]));
				if (S.Surf.IsValidIndex(Src)) S.Surf.Add(FVector2D(S.Surf[Src]));
				if (S.Crest.IsValidIndex(Src)) S.Crest.Add(FVector2D(S.Crest[Src]));
			}
			for (int32 k = 0; k < Quads; ++k)
			{
				const int32 A = Index(k), B = Index(k + 1);
				// A flap faces the sky like the sea it extends; a wall faces away from the square.
					const FVector Out = SkirtReach > 0.0 ? (S.Vertices[A] + Center).GetSafeNormal()
						: (S.Vertices[A] + S.Vertices[B]) * 0.5 - Middle;
				AddTri(A, B, First + k, Out);
				AddTri(B, First + k + 1, First + k, Out);
			}
		}
	}

	/** Opens a fine square of ground over the mouths of the caves: the quads that reach into the hollow go, and the
	 *  walls of the skirt that would hang into it (PlanetCaves::FMesh::Patch fills in around the hole). */
	/** Before: what each vertex is at the coarser level, kept in step with the vertices. */
	void OpenCaves(FPlanetSection& Land, TArray<FPlanetGroundBefore>& Before, const FPlanetShape& Shape, const FPlanetKey& Key, const FVector& Center, double SkirtDepth, PlanetSites::FAtlas& Atlas)
	{
		const double Size = KeySize(Key, Shape.Radius);
		if (Size / LandQuads > PlanetCaves::LargestQuad) return;
		TArray<PlanetSites::FSite> Sites;
		Atlas.Near(KeyDir(Key, 0.5, 0.5), Size * 0.75 + PlanetSites::Reach(PlanetSites::EKind::Cave), Sites);
		Sites.RemoveAll([](const PlanetSites::FSite& S) { return S.Kind != PlanetSites::EKind::Cave; });
		if (Sites.Num() == 0) return;
		const int32 Grid = (LandQuads + 1) * (LandQuads + 1);
		TArray<int32> Kept;
		Kept.Reserve(Land.Triangles.Num());
		TArray<FIntPoint> Cut;
		for (int32 t = 0; t + 2 < Land.Triangles.Num(); t += 3)
		{
			const FVector A = Land.Vertices[Land.Triangles[t]] + Center, B = Land.Vertices[Land.Triangles[t + 1]] + Center, C = Land.Vertices[Land.Triangles[t + 2]] + Center;
			const bool bSkirt = Land.Triangles[t] >= Grid || Land.Triangles[t + 1] >= Grid || Land.Triangles[t + 2] >= Grid;
			bool bOpen = false;
			for (const PlanetSites::FSite& Site : Sites)
			{
				if (FVector::DistSquared(A, Shape.Surface(Site.Dir)) > FMath::Square(PlanetSites::Reach(Site.Kind) + SkirtDepth)) continue;
				constexpr int32 Cuts = 8;
				for (int32 i = 0; i <= Cuts && !bOpen; ++i)
				{
					for (int32 j = 0; i + j <= Cuts && !bOpen; ++j)
					{
						const FVector P = (A * i + B * j + C * (Cuts - i - j)) / double(Cuts);
						bOpen = PlanetCaves::Inside(Site, Shape.Radius, P.GetSafeNormal(), P.Size() - Shape.Radius, bSkirt ? 10.0 : 30.0);
					}
				}
			}
			if (!bOpen) Kept.Append({ Land.Triangles[t], Land.Triangles[t + 1], Land.Triangles[t + 2] });
			else for (int32 e = 0; e < 3; ++e) Cut.Emplace(Land.Triangles[t + e], Land.Triangles[t + (e + 1) % 3]);
		}
		// A hem along the cut: wide squares lie a few centimetres over the fine ground, and one saw under them.
		constexpr double Hem = 15.0;
		TSet<FIntPoint> Left;
		for (int32 t = 0; t + 2 < Kept.Num(); t += 3)
		{
			for (int32 e = 0; e < 3; ++e) Left.Add(FIntPoint(Kept[t + e], Kept[t + (e + 1) % 3]));
		}
		TMap<int32, int32> Below;
		auto Lower = [&](int32 V)
		{
			if (const int32* Known = Below.Find(V)) return *Known;
			const FVector P = Land.Vertices[V], N = Land.Normals[V], Down = -Hem * (P + Center).GetSafeNormal();
			const FLinearColor C = Land.Colors[V];
			const FVector2D RG = Land.TintRG[V], B = Land.TintB[V];
			Land.Normals.Add(N);
			Land.Colors.Add(C);
			Land.TintRG.Add(RG);
			Land.TintB.Add(B);
			if (Before.Num() > 0) Before.Add(FPlanetGroundBefore(Before[V]));
			return Below.Add(V, Land.Vertices.Add(P + Down));
		};
		for (const FIntPoint& E : Cut)
		{
			if (!Left.Contains(FIntPoint(E.Y, E.X))) continue;
			const int32 A = Lower(E.X), B = Lower(E.Y);
			Kept.Append({ E.X, E.Y, A, E.Y, B, A });
		}
		Land.Triangles = MoveTemp(Kept);
	}

	/** The ground at the points of a square, or of a part of one: where it stands and what it looks like at the fineness of that square. */
	struct FGroundGrid
	{
		const FPlanetShape& Shape;
		const FPlanetKey Key;
		const FIntPoint First;
		const int32 N;   // one extra ring so normals agree across neighbouring squares
		const double Size;
		const bool bCoarse, bThinShore;
		TArray<FVector> Dirs, Pos, Around;
		TArray<double> Heights, Bare, AroundHeights;

		/** Known: the height at a point when it has already been worked out. */
		FGroundGrid(const FPlanetShape& InShape, const FPlanetKey& InKey, FIntPoint InFirst, int32 Quads, TFunctionRef<TOptional<double>(int32, int32)> Known)
			: Shape(InShape), Key(InKey), First(InFirst), N(Quads + 3), Size(KeySize(InKey, InShape.Radius))
			, bCoarse(Size / LandQuads > CoarseSpacing), bThinShore(Size / LandQuads > ThinShoreSpacing)
		{
			Dirs.SetNumUninitialized(N * N);
			Pos.SetNumUninitialized(N * N);
			Heights.SetNumUninitialized(N * N);
			for (int32 j = 0; j < N; ++j)
			{
				for (int32 i = 0; i < N; ++i)
				{
					const int32 I = j * N + i;
					Dirs[I] = KeyDir(Key, double(First.X + i - 1) / LandQuads, double(First.Y + j - 1) / LandQuads);
					const TOptional<double> Told = Known(i - 1, j - 1);
					Heights[I] = Told ? *Told : Shape.Height(Dirs[I]);
					Pos[I] = Dirs[I] * (Shape.Radius + Heights[I]);
				}
			}
			Bare = Heights;
			if (!bCoarse) return;

			// Seen from far away a square holds many ponds, crags and groves: one height per vertex would draw each pond it
			// meets as a hexagon of sand. Four more places around it tell what most of its ground is.
			Around.SetNumUninitialized(4 * N * N);
			AroundHeights.SetNumUninitialized(4 * N * N);
			for (int32 I = 0; I < N * N; ++I)
			{
				const int32 i = First.X + I % N, j = First.Y + I / N;
				int32 Wet = Heights[I] < 0.0;
				double Sum[2] = { 0.0, 0.0 };
				for (int32 k = 0; k < 4; ++k)
				{
					const FVector Dir = KeyDir(Key, (i - 1 + (k & 1 ? 0.3 : -0.3)) / LandQuads, (j - 1 + (k & 2 ? 0.3 : -0.3)) / LandQuads);
					const double H = Shape.Height(Dir);
					Around[4 * I + k] = Dir;
					AroundHeights[4 * I + k] = H;
					Sum[H < 0.0] += H;
					Wet += H < 0.0;
				}
				// A lone pond is filled in, a lone islet sinks: the coasts and the large lakes keep their shape.
				const bool bMostWet = Wet > 2;
				if ((Heights[I] < 0.0) != bMostWet)
				{
					Heights[I] = Sum[bMostWet] / (bMostWet ? Wet : 5 - Wet);
					Pos[I] = Dirs[I] * (Shape.Radius + Heights[I]);
				}
			}
		}

		// Inland, the sand along the water is a metre or two wide: a mesh coarser than that would spread it over a whole
		// quad, a pale halo around each pond. The ground is then looked at a little above the water.
		double Dry(const FVector& Dir, double H) const
		{
			if (!bThinShore) return H;
			const double Water = Shape.WaterLevel(Dir);
			if (H > Water + 300.0) return H;
			return FMath::Lerp(H, Water + 300.0, FMath::SmoothStep(15000.0, 50000.0, Shape.Continent(Dir) * Shape.Radius / 2.2));
		}

		void Look(int32 i, int32 j, FVector& P, FVector& Nm, FLinearColor& C, FLinearColor& Tint) const
		{
			const int32 I = (j + 1) * N + i + 1;
			P = Pos[I];
			Nm = FVector::CrossProduct(Pos[I + 1] - Pos[I - 1], Pos[I + N] - Pos[I - N]).GetSafeNormal();
			if (FVector::DotProduct(Nm, Dirs[I]) < 0.0) Nm = -Nm;
			const double Slope = FVector::DotProduct(Nm, Dirs[I]);
			const double Seen = Dry(Dirs[I], Heights[I]);
			C = Shape.Weights(Dirs[I], Seen, Slope);
			Tint = Shape.GroundLook(Dirs[I], Seen, C, Slope);
			// The damp of the bank goes by the true height, not by the one looked at.
			const float Damp = Seen == Heights[I] ? Tint.A : Shape.GroundLook(Dirs[I], Heights[I], C, Slope).A;
			if (bCoarse)
			{
				// The mean look of the ground around, leaving out the water of a dry place and the other way round.
				const bool bWet = Heights[I] < 0.0;
				int32 Count = 1;
				for (int32 k = 4 * I; k < 4 * I + 4; ++k)
				{
					const double H = AroundHeights[k];
					if ((H < Shape.WaterLevel(Around[k]) + 20.0) != bWet) continue;
					const double Seen4 = Dry(Around[k], H);
					const FLinearColor W = Shape.Weights(Around[k], Seen4, Slope);
					C += W;
					Tint += Shape.GroundLook(Around[k], Seen4, W, Slope);
					++Count;
				}
				C *= 1.f / Count;
				Tint *= 1.f / Count;
			}
			Tint.A = Damp;
		}
	};

	/** What each vertex of a square is in the square it was cut from: that one has half the points, and draws straight lines between them. */
	FGroundGrid CoarserGrid(const FPlanetShape& Shape, const FPlanetKey& Key, const FGroundGrid& Own)
	{
		constexpr int32 Half = LandQuads / 2;
		return FGroundGrid(Shape, Key.Parent(), FIntPoint((Key.X & 1) * Half, (Key.Y & 1) * Half), Half, [&Own](int32 i, int32 j) -> TOptional<double>
		{
			if (i < 0 || j < 0 || i > Half || j > Half) return {};
			return Own.Bare[(2 * j + 1) * Own.N + 2 * i + 1];
		});
	}

	/** Spreads what is known at the points of the coarser square over a finer one. An odd point lies in the middle of an edge, or of the diagonal
	 *  its quad was cut along: from (1,0) to (0,1). The skirts hang under their edges, in the order of BuildGrid. */
	template <typename T>
	TArray<T> SpreadBefore(TFunctionRef<T(int32 A, int32 B, int32 I)> Between)
	{
		constexpr int32 N = LandQuads + 1, Half = LandQuads / 2;
		TArray<T> Out;
		Out.Reserve(N * N + 4 * N);
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i) Out.Add(Between((j / 2) * (Half + 1) + (i + 1) / 2, ((j + 1) / 2) * (Half + 1) + i / 2, j * N + i));
		}
		for (int32 Edge = 0; Edge < 4; ++Edge)
		{
			for (int32 k = 0; k < N; ++k) Out.Add(T(Out[Edge == 0 ? k : Edge == 1 ? LandQuads * N + k : Edge == 2 ? k * N : k * N + LandQuads]));
		}
		return Out;
	}

	TArray<FPlanetGroundBefore> LookBefore(const FGroundGrid& Grid, const FPlanetSection& Land, const FVector& Center)
	{
		constexpr int32 Half = LandQuads / 2;
		struct FPoint { FVector P, Nm; FLinearColor C, Tint; };
		TArray<FPoint> Points;
		Points.SetNum((Half + 1) * (Half + 1));
		for (int32 j = 0; j <= Half; ++j)
		{
			for (int32 i = 0; i <= Half; ++i)
			{
				FPoint& At = Points[j * (Half + 1) + i];
				Grid.Look(i, j, At.P, At.Nm, At.C, At.Tint);
			}
		}
		return SpreadBefore<FPlanetGroundBefore>([&](int32 IA, int32 IB, int32 I)
		{
			const FPoint& A = Points[IA];
			const FPoint& B = Points[IB];
			FPlanetGroundBefore To;
			const FVector Place = Land.Vertices[I] + Center;
			To.Rise = float(((A.P + B.P) * 0.5 - Place) | Place.GetSafeNormal());
			To.Normal = FVector3f((A.Nm + B.Nm) * 0.5);
			To.Weights = (A.C + B.C) * 0.5f;
			To.Tint = (A.Tint + B.Tint) * 0.5f;
			return To;
		});
	}

	/** What the sea is at the points of a square of the ground: the bed under it, the rollers, the water. */
	struct FSeaGrid
	{
		const FGroundGrid& Grid;
		const double Cell;
		/** The waves of the shores, the same on both sides of an edge between two squares. */
		TOptional<PlanetRollers::FField> Rollers;
		/** Slope of the bed at the points of the square and one beyond, so that both sides of an edge see the same crests. */
		TArray<double> BedSlopes;

		explicit FSeaGrid(const FGroundGrid& In) : Grid(In), Cell(In.Size / WaterQuads)
		{
			if (!Grid.Heights.ContainsByPredicate([](double H) { return H > -SurfDepth && H < 150.0; })) return;
			Rollers.Emplace(Grid.Shape, Grid.Key);
			const int32 N = Grid.N;
			auto HeightOf = [&](int32 i, int32 j)
			{
				return i >= -1 && j >= -1 && i <= N - 2 && j <= N - 2 ? Grid.Heights[(j + 1) * N + i + 1]
					: Grid.Shape.Height(KeyDir(Grid.Key, double(Grid.First.X + i) / WaterQuads, double(Grid.First.Y + j) / WaterQuads));
			};
			BedSlopes.Reserve(N * N);
			for (int32 j = -1; j <= N - 2; ++j)
			{
				for (int32 i = -1; i <= N - 2; ++i)
					BedSlopes.Add(FVector2D(HeightOf(i + 1, j) - HeightOf(i - 1, j), HeightOf(i, j + 1) - HeightOf(i, j - 1)).Size() / (2.0 * Cell));
			}
		}

		FPlanetSeaBefore At(int32 i, int32 j) const
		{
			const int32 N = Grid.N, I = (j + 1) * N + i + 1;
			const TArray<double>& Heights = Grid.Heights;
			const FVector& Dir = Grid.Dirs[I];
			const double Ground = Heights[I];
			FPlanetSeaBefore Out;
			// The slope of the bed (uphill, planet space) carries the rollers: their crests run along the isobaths.
			// Everywhere: the slope is interpolated across the shoreline and must stay smooth there.
			const FVector Across = Grid.Pos[I + 1] - Grid.Pos[I - 1], Along = Grid.Pos[I + N] - Grid.Pos[I - N];
			const double Ls = FMath::Max(Across.Size(), 1.0), Ln = FMath::Max(Along.Size(), 1.0);
			Out.Uphill = FVector3f(Across / Ls * ((Heights[I + 1] - Heights[I - 1]) / Ls) + Along / Ln * ((Heights[I + N] - Heights[I - N]) / Ln));
			// Away from the coast too: with no bed told, the material took the sea for a film of water and wiped the foam off (T312).
			Out.Bed = float(FMath::Clamp(Ground, -2000.0, 2000.0));
			const FVector2f Look = Grid.Shape.WaterLook(Dir);
			Out.Turbid = Look.X;
			Out.Mud = Look.Y;
			Out.Open = float(Grid.Shape.Exposure(Dir, Ground));
			if (!Rollers) return Out;
			const PlanetRollers::FSea Sea = Rollers->At(double(Grid.First.X + i) / WaterQuads, double(Grid.First.Y + j) / WaterQuads, Dir);
			Out.Hs = Sea.Hs;
			Out.Slope = Sea.Slope;
			auto Slope = [&](int32 K) { return FMath::Max(FMath::Clamp(BedSlopes[K], 0.4 * Sea.Slope, 2.5 * Sea.Slope), 0.001); };
			// The steepest side of the point, not the mean of both: a bank may be a single quad wide.
			auto Most = [&](TFunctionRef<double(int32)> Of)
			{
				return FVector2D(FMath::Max(FMath::Abs(Of(I + 1) - Of(I)), FMath::Abs(Of(I) - Of(I - 1))),
					FMath::Max(FMath::Abs(Of(I + N) - Of(I)), FMath::Abs(Of(I) - Of(I - N)))).Size() / Cell;
			};
			const double Steepest = Most([&](int32 K) { return Heights[K]; }), Turn = Most(Slope);
			Out.Apart = float(PlanetRollers::Apart(-Ground, Slope(I), Steepest, Turn));
			return Out;
		}
	};

	TArray<FPlanetSeaBefore> SeaLookBefore(const FSeaGrid& Sea)
	{
		constexpr int32 Half = WaterQuads / 2;
		static_assert(WaterQuads == LandQuads, "the sea has the points of the land");
		TArray<FPlanetSeaBefore> Points;
		Points.Reserve((Half + 1) * (Half + 1));
		for (int32 j = 0; j <= Half; ++j)
		{
			for (int32 i = 0; i <= Half; ++i) Points.Add(Sea.At(i, j));
		}
		return SpreadBefore<FPlanetSeaBefore>([&](int32 IA, int32 IB, int32)
		{
			const FPlanetSeaBefore& A = Points[IA];
			const FPlanetSeaBefore& B = Points[IB];
			auto Mean = [&](float FPlanetSeaBefore::* Of) { return 0.5f * (A.*Of + B.*Of); };
			FPlanetSeaBefore To;
			To.Uphill = (A.Uphill + B.Uphill) * 0.5f;
			for (float FPlanetSeaBefore::* Of : { &FPlanetSeaBefore::Bed, &FPlanetSeaBefore::Turbid, &FPlanetSeaBefore::Mud, &FPlanetSeaBefore::Open,
				&FPlanetSeaBefore::Apart, &FPlanetSeaBefore::Hs, &FPlanetSeaBefore::Slope }) To.*Of = Mean(Of);
			return To;
		});
	}

	TSharedPtr<FPlanetChunkData> BuildChunk(const FPlanetShape& Shape, const FPlanetKey Key, PlanetSites::FAtlas* Atlas)
	{
		TSharedPtr<FPlanetChunkData> Data = MakeShared<FPlanetChunkData>();
		Data->Center = KeyDir(Key, 0.5, 0.5) * Shape.Radius;
		const FGroundGrid Grid(Shape, Key, FIntPoint(0, 0), LandQuads, [](int32, int32) -> TOptional<double> { return {}; });
		const double Size = Grid.Size;
		TOptional<FGroundGrid> Coarser;
		if (Key.Level > 0) Coarser.Emplace(CoarserGrid(Shape, Key, Grid));
		// The square starts as the coarser one: where that one was under water, this one needs the sheet too.
		double MinHeight = FMath::Min(Grid.Heights);
		if (Coarser) MinHeight = FMath::Min(MinHeight, FMath::Min(Coarser->Heights));

		BuildGrid(Data->Land, LandQuads, Size * 0.04 + 200.0, 0.0, Data->Center,
			[&Grid](int32 i, int32 j, FVector& P, FVector& Nm, FLinearColor& C, FLinearColor& Tint) { Grid.Look(i, j, P, Nm, C, Tint); });
		if (Coarser) Data->Before = LookBefore(*Coarser, Data->Land, Data->Center);
		if (Atlas) OpenCaves(Data->Land, Data->Before, Shape, Key, Data->Center, Size * 0.04 + 200.0, *Atlas);

		// Low land by the sea keeps a sheet of water too, shown when a flood comes (PlanetSurge).
		Data->bLow = MinHeight >= 60.0;
		if (MinHeight < 60.0 || (MinHeight < PlanetSurge::Highest && Size / WaterQuads < 3000.0 && !Shape.IsDry() && PlanetSurge::Sill(Shape, KeyDir(Key, 0.5, 0.5)) < PlanetSurge::Highest))
		{
			const FSeaGrid Sea(Grid);
			// The sea is see-through: its skirts only cover the gap between two levels of detail (the sag of
			// one quad) plus the swell, or they show as walls from below.
			BuildGrid(Data->Water, WaterQuads, FMath::Square(Size / WaterQuads) / (8.0 * Shape.Radius) + PlanetWaves::Gap(2.0 * Size / WaterQuads), Size / WaterQuads, Data->Center,
				[&](int32 i, int32 j, FVector& P, FVector& Nm, FLinearColor& C, FLinearColor& Tint)
				{
					const FVector Dir = KeyDir(Key, double(i) / WaterQuads, double(j) / WaterQuads);
					P = Dir * Shape.Radius;
					Nm = Dir;
					const FPlanetSeaBefore At = Sea.At(i, j);
					Tint = FLinearColor(At.Uphill.X, At.Uphill.Y, At.Uphill.Z, Grid.Heights[(j + 1) * Grid.N + i + 1] > 0.0 ? float(PlanetSurge::Sill(Shape, Dir)) : 0.f);
					// The alpha carries how open the sea is here: the swell grows with it (spec houle).
					C = FLinearColor(FMath::Clamp(-At.Bed / 1500.f, 0.f, 1.f), At.Turbid, At.Mud, At.Open);
					Data->Water.Surf.Emplace(At.Hs, At.Slope);
					Data->Water.Crest.Emplace(At.Apart, At.Bed);
					Data->SurfHs = FMath::Max(Data->SurfHs, At.Hs);
				});
			if (Coarser)
			{
				const FSeaGrid SeaBefore(*Coarser);
				Data->Water.SeaBefore = SeaLookBefore(SeaBefore);
				if (SeaBefore.Rollers) Data->SurfPeriod = float(PlanetRollers::Period(Shape));
			}
			if (Sea.Rollers) Data->SurfPeriod = float(PlanetRollers::Period(Shape));
			Data->WaterSkirt = PlanetSea::TakeSkirt(Data->Water, WaterQuads);
		}
		return Data;
	}

	TSharedPtr<FPlanetScatterData> BuildCell(const FPlanetShape& Shape, const FPlanetKey Key, const TArray<FPlanetSpecies>& Species, double FarShare, PlanetSites::FAtlas* Atlas)
	{
		TSharedPtr<FPlanetScatterData> Data = MakeShared<FPlanetScatterData>();
		const FVector Middle = KeyDir(Key, 0.5, 0.5);
		Data->Center = Shape.Surface(Middle);
		Data->Instances.SetNum(Species.Num());
		const double Lift = Shape.Height(Middle);
		Data->Water = FMath::Min(0.1f, PlanetWetness::GroundBaseline(Shape.Climate(Middle, Lift),
			Shape.Biome(Middle, Lift, Shape.Weights(Middle, Lift, 1.0))));

		// Several tiers may share a cell size: the cell then holds all of them.
		const int32 Shift = PlanetDetail::ScatterShift(Shape.Radius);
		// A far cell holds the trees again, at a share of their density.
		const bool bFar = FarShare > 0.0 && Key.Level == TierLevel[FarTreeTier] + Shift;
		Data->bFar = bFar;
		Data->bDeep = !bFar && PlanetDetail::IsDeepInWoods(Shape, Middle, KeySize(Key, Shape.Radius) * 0.5 + 2000.0);
		Data->bEdge = !bFar && !Data->bDeep && PlanetDetail::IsDeepInWoods(Shape, Middle, 0.0);
		const bool bBarren = Shape.IsDry();
		auto Here = [&Key, Shift, bFar, bBarren](const FPlanetSpecies& S)
		{
			if (!S.Mesh || (bBarren && !S.bMineral)) return false;
			if (bFar) return S.Tier == TreeTier;
			return S.Tier >= 0 && S.Tier < FarTreeTier && TierLevel[S.Tier] + Shift == Key.Level;
		};
		auto DensityOf = [bFar, FarShare](const FPlanetSpecies& S) { return bFar ? PlanetDetail::FarTreeDensity(S.Density, FarShare) : S.Density; };

		// Highest summed density over the biomes decides how many candidates to draw.
		constexpr int32 BiomeCount = int32(EPlanetBiome::Count);
		float BiomeDensity[BiomeCount] = { 0.f };
		for (const FPlanetSpecies& S : Species)
		{
			if (!Here(S)) continue;
			for (int32 b = 0; b < BiomeCount; ++b)
			{
				if (S.BiomeMask & (1u << b)) BiomeDensity[b] += DensityOf(S);
			}
		}
		float MaxDensity = 0.f;
		for (float D : BiomeDensity) MaxDensity = FMath::Max(MaxDensity, D);
		if (MaxDensity <= 0.f) return Data;

		const double Size = KeySize(Key, Shape.Radius) / 100.0;
		const int32 Candidates = FMath::Min(6000, FMath::RoundToInt32(Size * Size / 100.0 * MaxDensity));
		FRandomStream Rng(int32(HashCombineFast(GetTypeHash(Key), ::GetTypeHash(Shape.Seed))));

		// Plants leave the camps, the strips and the like.
		TArray<PlanetSites::FSite> Sites;
		if (Atlas) Atlas->Near(Middle, KeySize(Key, Shape.Radius) * 0.75 + PlanetSites::Reach(PlanetSites::EKind::Strip), Sites);

		for (int32 c = 0; c < Candidates; ++c)
		{
			// Draw every random number first so one rejection never shifts the next plants.
			const double S01 = Rng.FRand(), T01 = Rng.FRand();
			const float Pick = Rng.FRand() * MaxDensity, ScaleT = Rng.FRand(), Yaw = Rng.FRand() * 360.f;

			const FVector Dir = KeyDir(Key, S01, T01);
			const double H = Shape.Height(Dir);
			// Under water only the sea floor species grow, nothing on the wet edge of a shore or a course.
			const double Water = Shape.WaterLevel(Dir);
			const bool bWet = H < 40.0 || H < Water + 40.0;
			if (bWet && BiomeDensity[int32(EPlanetBiome::Underwater)] <= 0.f && BiomeDensity[int32(EPlanetBiome::Trench)] <= 0.f) continue;
			const FVector Nm = Shape.Normal(Dir, 150.0);
			const double Slope = FVector::DotProduct(Nm, Dir);
			const FLinearColor Ground = Shape.Weights(Dir, H, Slope);
			const int32 Biome = int32(Shape.Biome(Dir, H, Ground, Slope));
			if (bWet && Biome != int32(EPlanetBiome::Underwater) && Biome != int32(EPlanetBiome::Trench)) continue;
			if (Pick >= BiomeDensity[Biome]) continue;

			float Sum = 0.f;
			for (int32 k = 0; k < Species.Num(); ++k)
			{
				const FPlanetSpecies& Sp = Species[k];
				if (!Here(Sp) || !(Sp.BiomeMask & (1u << Biome))) continue;
				Sum += DensityOf(Sp);
				if (Pick < Sum)
				{
					// Near trees leave their share to the far cells. Thin comes from the place, not from a new
					// draw, so that the plants already laid out do not move.
					const float Thin = float(FMath::Frac(S01 * 9301.37 + T01 * 49297.91));
					if (!bFar && Sp.Tier == TreeTier && PlanetDetail::LeftToFarTrees(Thin, FarShare)) break;
					if (Sites.ContainsByPredicate([&](const PlanetSites::FSite& Site) { return PlanetSites::Clears(Site, Shape.Radius, Dir, IsGrassTier(Sp.Tier)); })) break;
					if (Sp.bMineral && Thin >= Shape.StoneField(Dir)) break;
					// The ground turns white well before the snow biome: no grass there, with a ragged edge.
					if (Sp.SeaPlant == INDEX_NONE && IsGrassTier(Sp.Tier) && Ground.A > 0.1f + 0.22f * Yaw / 360.f) break;
					if (Sp.Tier == TreeTier && !Sp.bMineral && Biome == int32(EPlanetBiome::Rock) && !FPlanetShape::TreesHoldOnRock(Shape.Climate(Dir, H))) break;
					// Each sea plant keeps to its depths and its waters.
					if (Sp.SeaPlant != INDEX_NONE)
					{
						const double Surface = FMath::Max(Water, 0.0);
						// Weeds alone grow in fresh water: corals, kelp and sponges keep to the sea.
						if (Surface > 50.0 && Sp.SeaPlant > 0) break;
						const double Home = PlanetSeaFlora::Share(PlanetSeaFlora::Get(Sp.SeaPlant), Surface - H, Shape.Climate(Dir, Surface).TemperatureC);
						if (Thin >= Home * PlanetSeaFlora::Patch(Sp.SeaPlant, Dir * Shape.Radius)) break;
					}

					const float Scale = FMath::Lerp(Sp.MinScale, Sp.MaxScale, ScaleT);
					const FVector Up = FMath::Lerp(Dir, Nm, double(Sp.NormalAlign)).GetSafeNormal();
					const FQuat Rot = FQuat::FindBetweenNormals(FVector::UpVector, Up) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw));
					FVector Size3(Scale);
					double Sink = Sp.Sink * Scale;
					const double Growth = IsGrassTier(Sp.Tier) && Sp.SeaPlant == INDEX_NONE ? Shape.GrassGrowth(Dir) : 1.0;
					if (Growth < 1.0 && Sp.MeshHeight > 0.f)
					{
						// Short grass stops at shoe height; the tufts stay wide enough to cover the ground.
						const double Natural = Sp.MeshHeight * Scale;
						const double Squash = FMath::Lerp(FMath::Min(Natural, FPlanetShape::ShortGrass), Natural, Growth) / Natural;
						const double Spread = FMath::Lerp(0.8, 1.0, Growth);
						Size3 = FVector(Scale * Spread, Scale * Spread, Scale * Squash);
						Sink *= Squash;
					}
					const FVector P = Dir * (Shape.Radius + H) - Up * Sink;
					Data->Instances[k].Emplace(Rot, P - Data->Center, Size3);
					// A lawn needs many more blades than a meadow to hide the soil: ring the short tufts.
					if (Sp.Tier == CarpetTier && Growth < 0.4)
					{
						for (int32 Extra = 0; Extra < 3; ++Extra)
						{
							const double Turn = Yaw + 120.0 * Extra;
							const FVector Aside = Rot.RotateVector(FVector(FMath::Cos(FMath::DegreesToRadians(Turn)), FMath::Sin(FMath::DegreesToRadians(Turn)), 0.0));
							Data->Instances[k].Emplace(FQuat(Up, FMath::DegreesToRadians(Turn)) * Rot, P + Aside * 22.0 - Data->Center, Size3);
						}
					}
					break;
				}
			}
		}
		return Data;
	}
}

bool PlanetSea::IsEyeUnder(double Altitude, double SeaHeight, double Ground)
{
	return Altitude < SeaHeight && Ground < 0.0;
}

FPlanetSection PlanetSea::TakeSkirt(FPlanetSection& Sea, int32 Quads)
{
	const int32 GridIndices = Quads * Quads * 6, GridVertices = (Quads + 1) * (Quads + 1);
	FPlanetSection Skirt;
	TMap<int32, int32> Moved;
	for (int32 i = GridIndices; i < Sea.Triangles.Num(); ++i)
	{
		const int32 From = Sea.Triangles[i];
		const int32* To = Moved.Find(From);
		if (!To)
		{
			To = &Moved.Add(From, Skirt.Vertices.Add(Sea.Vertices[From]));
			// The other attributes follow their vertex, when the section carries them.
			if (Sea.Normals.IsValidIndex(From)) Skirt.Normals.Add(Sea.Normals[From]);
			if (Sea.Colors.IsValidIndex(From)) Skirt.Colors.Add(Sea.Colors[From]);
			if (Sea.TintRG.IsValidIndex(From)) Skirt.TintRG.Add(Sea.TintRG[From]);
			if (Sea.TintB.IsValidIndex(From)) Skirt.TintB.Add(Sea.TintB[From]);
			if (Sea.Surf.IsValidIndex(From)) Skirt.Surf.Add(Sea.Surf[From]);
			if (Sea.Crest.IsValidIndex(From)) Skirt.Crest.Add(Sea.Crest[From]);
			if (Sea.SeaBefore.IsValidIndex(From)) Skirt.SeaBefore.Add(Sea.SeaBefore[From]);
		}
		Skirt.Triangles.Add(*To);
	}
	// The skirt vertices were all added after the grid.
	Sea.Triangles.SetNum(FMath::Min(Sea.Triangles.Num(), GridIndices));
	Sea.Vertices.SetNum(FMath::Min(Sea.Vertices.Num(), GridVertices));
	Sea.Normals.SetNum(FMath::Min(Sea.Normals.Num(), GridVertices));
	Sea.Colors.SetNum(FMath::Min(Sea.Colors.Num(), GridVertices));
	Sea.TintRG.SetNum(FMath::Min(Sea.TintRG.Num(), GridVertices));
	Sea.TintB.SetNum(FMath::Min(Sea.TintB.Num(), GridVertices));
	Sea.Surf.SetNum(FMath::Min(Sea.Surf.Num(), GridVertices));
	Sea.Crest.SetNum(FMath::Min(Sea.Crest.Num(), GridVertices));
	Sea.SeaBefore.SetNum(FMath::Min(Sea.SeaBefore.Num(), GridVertices));
	return Skirt;
}

float AProceduralPlanet::TemperatureAt(const FVector& World) const
{
	const FVector Dir = DirectionAt(World);
	return float(Shape.Climate(Dir, FMath::Max(Shape.Height(Dir), Shape.WaterLevel(Dir))).TemperatureC);
}

bool AProceduralPlanet::IsUnderSea(const FVector& World) const
{
	// Heights counted from the local water: a lake lies well above the sea.
	const double Level = WaterLevelAt(World);
	return PlanetSea::IsEyeUnder(AltitudeAt(World) - Level, SeaHeightAt(World) - Level, GroundAt(World) - Level);
}

FVector PlanetKeyDirection(const FPlanetKey& Key, double S, double T) { return KeyDir(Key, S, T); }

TSharedPtr<FPlanetChunkData> BuildPlanetChunk(const FPlanetShape& Shape, const FPlanetKey& Key, PlanetSites::FAtlas* Atlas)
{
	return BuildChunk(Shape, Key, Atlas);
}

AProceduralPlanet::AProceduralPlanet()
{
	PrimaryActorTick.bCanEverTick = true;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);
}

void AProceduralPlanet::Initialise()
{
	double Mountains = MountainHeight, Depth = OceanDepth;
	if (bReliefFromRadius) PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
	if (Given) Shape = *Given;
	else
	{
		Shape = FPlanetShape();
		Shape.Init(Seed, Radius, Mountains, Depth);
	}
	FinestLevel = bLevelFromRadius ? PlanetDetail::FinestLevel(Radius, 240.0, RootLevel) : MaxLevel;
	// Sea floor life: the plants and corals of PlanetSeaFlora, the rocks also laid under water.
	// Only in a game world, so that a map saved from the editor never keeps them.
	Species.RemoveAll([](const FPlanetSpecies& S) { return S.SeaPlant != INDEX_NONE; });
	if (bSeabedLife && GetWorld() && GetWorld()->IsGameWorld())
	{
		for (int32 i = 0; i < PlanetSeaFlora::Num(); ++i)
		{
			const PlanetSeaFlora::FPlant& Plant = PlanetSeaFlora::Get(i);
			const FString Name = PlanetSeaFlora::AssetName(i);
			FPlanetSpecies Sea;
			Sea.Mesh = LoadObject<UStaticMesh>(nullptr, *(TEXT("/Game/ProceduralPlanet/Explorer/Sea/") + Name + TEXT(".") + Name));
			if (!Sea.Mesh) continue;
			Sea.Biomes = Plant.Biome;
			Sea.Tier = Plant.Tier;
			Sea.Density = Plant.Density;
			Sea.MinScale = Plant.MinScale;
			Sea.MaxScale = Plant.MaxScale;
			Sea.NormalAlign = i == 0 ? 1.f : 0.35f;
			Sea.SeaPlant = i;
			Species.Add(Sea);
		}
	}
	for (FPlanetSpecies& S : Species)
	{
		S.BiomeMask = 0;
		S.MeshHeight = S.Mesh ? float(S.Mesh->GetBounds().Origin.Z + S.Mesh->GetBounds().BoxExtent.Z) : 0.f;
		for (int32 b = 0; b < int32(EPlanetBiome::Count); ++b)
		{
			if (S.Biomes.Contains(FPlanetShape::BiomeName(EPlanetBiome(b)))) S.BiomeMask |= 1u << b;
		}
		S.bMineral = S.Mesh && (S.Mesh->GetName().Contains(TEXT("Rock")) || S.Mesh->GetName().Contains(TEXT("Stone")) || S.Mesh->GetName().Contains(TEXT("Boulder")));
		if (S.bMineral && Shape.IsDry())
		{
			for (EPlanetBiome Bare : { EPlanetBiome::Desert, EPlanetBiome::Rock, EPlanetBiome::Snow, EPlanetBiome::Glacier, EPlanetBiome::Volcanic }) S.BiomeMask |= 1u << int32(Bare);
		}
		if (bSeabedLife && S.Mesh && (S.Tier == 1 || S.Tier == 2) && S.Mesh->GetName().Contains(TEXT("Rock")))
		{
			S.BiomeMask |= (1u << int32(EPlanetBiome::Underwater)) | (1u << int32(EPlanetBiome::Trench));
		}
	}
	// Only in a game: the sites are not part of the map.
	Atlas.Reset();
	if (bPointsOfInterest && !bAway && GetWorld() && GetWorld()->IsGameWorld()) Atlas = MakeShared<PlanetSites::FAtlas>(Shape);
	bInitialised = true;
}

FVector AProceduralPlanet::CavePoint(FVector World, float X, float Height) const
{
	PlanetSites::FSite Site;
	if (!Atlas || !Atlas->Nearest(DirectionAt(World), PlanetSites::EKind::Cave, 4.0e6, Site)) return FVector::ZeroVector;
	const FVector Dir = Site.At(Shape.Radius, X, PlanetCaves::Axis(Site, X));
	return GetActorTransform().TransformPositionNoScale(Dir * (Shape.Radius + Site.Level + PlanetCaves::Floor(Site, X) + Height));
}

FVector AProceduralPlanet::CaveStreamPoint(FVector World, float X) const
{
	PlanetSites::FSite Site;
	if (!Atlas || !Atlas->Nearest(DirectionAt(World), PlanetSites::EKind::Cave, 4.0e6, Site) || !Site.bStream) return FVector::ZeroVector;
	return GetActorTransform().TransformPositionNoScale(PlanetCaves::StreamPoint(Site, Shape.Radius, X));
}

double AProceduralPlanet::FloorAt(const FVector& World) const
{
	const double Ground = GroundAt(World), Height = AltitudeAt(World);
	if (!Atlas || Height > Ground) return Ground;
	const FVector Dir = DirectionAt(World);
	TArray<PlanetSites::FSite> Near;
	Atlas->Near(Dir, PlanetSites::Reach(PlanetSites::EKind::Cave), Near);
	for (const PlanetSites::FSite& Site : Near)
	{
		// A margin as wide as a body: one rubs along the walls.
		if (Site.Kind != PlanetSites::EKind::Cave || !PlanetCaves::Inside(Site, Shape.Radius, Dir, Height, 120.0)) continue;
		return FMath::Min(Ground, Site.Level + PlanetCaves::Floor(Site, Site.Where(Shape.Radius, Dir).X));
	}
	return Ground;
}

FVector AProceduralPlanet::SitePoint(FVector World, const FString& Kind, float X, float Y) const
{
	if (PlanetSites::FSite Wet; Atlas && Kind == TEXT("river cave"))
	{
		return Atlas->Nearest(DirectionAt(World), PlanetSites::EKind::Cave, 4.0e6, Wet, true) ? SurfacePoint(Wet.At(Shape.Radius, X, Y), 0.0) : FVector::ZeroVector;
	}
	for (int32 k = 0; Atlas && k < int32(PlanetSites::EKind::Count); ++k)
	{
		PlanetSites::FSite Site;
		if (Kind != PlanetSites::KindName(PlanetSites::EKind(k))) continue;
		if (Atlas->Nearest(DirectionAt(World), PlanetSites::EKind(k), 4.0e6, Site)) return SurfacePoint(Site.At(Shape.Radius, X, Y), 0.0);
	}
	return FVector::ZeroVector;
}

FVector AProceduralPlanet::FindBiome(const FString& Name) const
{
	// "water:river" and the like aim at a swimmable spot, for visits and tests.
	FString Water;
	if (Name.Split(TEXT("water:"), nullptr, &Water)) return Shape.FindWaterDirection(Water);
	// "edge:sand" and the like: where two layers of the ground meet.
	if (Name.Split(TEXT("edge:"), nullptr, &Water)) return Shape.FindEdgeDirection(Water);
	for (int32 b = 0; b < int32(EPlanetBiome::Count); ++b)
	{
		if (Name == FPlanetShape::BiomeName(EPlanetBiome(b))) return Shape.FindBiomeDirection(EPlanetBiome(b));
	}
	return FVector::ZeroVector;
}

void AProceduralPlanet::Unload()
{
	for (auto& Pair : Chunks)
	{
		if (Pair.Value.Pending.IsValid()) Pair.Value.Pending.Wait();
		if (UPlanetGroundMesh* M = Pair.Value.Mesh.Get()) M->DestroyComponent();
	}
	for (auto& Pair : Cells)
	{
		DestroyCell(Pair.Value);
	}
	Chunks.Empty();
	Cells.Empty();
	InFlight = 0;
	bCovered = false;
}

void AProceduralPlanet::Clear()
{
	Unload();
	TileGround.Empty();
	for (const TWeakObjectPtr<UProceduralMeshComponent>& Sheet : WaterSheets)
	{
		if (Sheet.IsValid()) Sheet->DestroyComponent();
	}
	WaterSheets.Empty();
	bWaterLaid = false;
	WaterPending.Reset();
	WaterToLay.Empty();
	bInitialised = false;
}

void AProceduralPlanet::SetGravity(double Share)
{
	GravityShare = float(Share);
	// The whole world falls as one does here: the walker, the cars, the ragdolls and the stones.
	if (AWorldSettings* Settings = GetWorld() ? GetWorld()->GetWorldSettings() : nullptr)
	{
		Settings->bGlobalGravitySet = true;
		Settings->GlobalGravityZ = float(-980.0 * FMath::Clamp(Share, 0.02, 2.5));
	}
}

void AProceduralPlanet::Become(const FPlanetShape& World, const FTransform& Where, int32 Number, bool bHome, double Pull)
{
	const FTransform Was(GetActorQuat(), GetActorLocation());
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pilot = PC ? PC->GetPawn() : nullptr;
	// What is parked stays on the body it is parked on, out of sight until one comes back.
	for (int32 i = Riders.Num() - 1; i >= 0; --i)
	{
		AActor* Actor = Riders[i].Get();
		if (!Actor || Actor == Pilot) continue;
		FParkedCar* Car = Cars.FindByPredicate([Actor](const FParkedCar& C) { return C.Actor == Actor; });
		const FTransform Local = Actor->GetActorTransform().GetRelativeTransform(Was);
		Vehicles.Remove(Cast<APawn>(Actor));
		Riders.RemoveAt(i);
		if (Car)
		{
			Car->Local = Local;
			Car->Actor = nullptr;
			Actor->Destroy();
			continue;
		}
		LeftBehind.Add({ Actor, WorldNumber, Local });
		Actor->SetActorHiddenInGame(true);
		Actor->SetActorEnableCollision(false);
		Actor->SetActorTickEnabled(false);
	}
	if (!bAway)
	{
		HomeSeed = Seed;
		HomeRadius = Radius;
	}
	Clear();
	Given = MakeShared<FPlanetShape>(World);
	bAway = !bHome;
	WorldNumber = Number;
	Seed = World.Seed;
	Radius = float(World.Radius);
	bHasLastView = false;
	SetActorLocationAndRotation(Where.GetLocation(), Where.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	Initialise();
	SetGravity(Pull);
	SinkAtmosphereGround();
	Trails.Clear();
	for (UDecalComponent* Decal : MarkDecals)
	{
		if (Decal) Decal->SetVisibility(false);
	}
	if (Fauna) Fauna->SetVisibility(!Shape.IsDry(), true);
	const FTransform Now(GetActorQuat(), GetActorLocation());
	for (int32 i = LeftBehind.Num() - 1; i >= 0; --i)
	{
		if (LeftBehind[i].World != Number) continue;
		if (AActor* Actor = LeftBehind[i].Actor.Get())
		{
			Actor->SetActorTransform(LeftBehind[i].Local * Now, false, nullptr, ETeleportType::TeleportPhysics);
			Actor->SetActorHiddenInGame(false);
			Actor->SetActorEnableCollision(true);
			Actor->SetActorTickEnabled(true);
			Riders.AddUnique(Actor);
			if (APawn* Parked = Cast<APawn>(Actor)) Vehicles.AddUnique(Parked);
		}
		LeftBehind.RemoveAt(i);
	}
}

void AProceduralPlanet::Slide(const FVector& Offset, const AActor* Ship)
{
	SetActorLocation(GetActorLocation() + Offset, false, nullptr, ETeleportType::TeleportPhysics);
	for (const TWeakObjectPtr<AActor>& Rider : Riders)
	{
		AActor* Actor = Rider.Get();
		if (Actor && Actor != Ship) Actor->SetActorLocation(Actor->GetActorLocation() + Offset, false, nullptr, ETeleportType::TeleportPhysics);
	}
	for (TActorIterator<ASkyAtmosphere> It(GetWorld()); It; ++It) It->SetActorLocation(GetActorLocation());
}

void AProceduralPlanet::LayWater(bool bNow)
{
	if (!RiverMaterial) RiverMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetRiver.M_PlanetRiver"));
	if (!bWaterLaid)
	{
		bWaterLaid = true;
		if (!Shape.Hydrology) return;
		auto Work = [S = Shape]()
		{
			return S.Hydrology->Sheets([&S](const FVector& Dir) { return S.Height(Dir); }, [&S](const FVector& Dir) { return S.WaterLook(Dir); });
		};
		if (bNow) WaterToLay = Work();
		else WaterPending = Async(EAsyncExecution::ThreadPool, MoveTemp(Work));
	}
	if (WaterPending.IsValid() && (bNow || WaterPending.IsReady()))
	{
		WaterToLay = WaterPending.Get();
		WaterPending.Reset();
	}
	const double Until = FPlatformTime::Seconds() + 0.001;
	while (WaterToLay.Num() > 0)
	{
		LaySheet(WaterToLay.Pop(EAllowShrinking::No));
		if (!bNow && FPlatformTime::Seconds() > Until) break;
	}
}

void AProceduralPlanet::LaySheet(const FPlanetSheet& Sheet)
{
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this, NAME_None, RF_Transient);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetRelativeLocation(Sheet.Center);
	Mesh->SetCustomPrimitiveDataVector3(0, Sheet.Center);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	Mesh->RegisterComponent();
	Mesh->CreateMeshSection_LinearColor(0, Sheet.Vertices, Sheet.Triangles, Sheet.Normals,
		TArray<FVector2D>(), Sheet.FlowXY, Sheet.FlowZ, TArray<FVector2D>(), Sheet.Colors, TArray<FProcMeshTangent>(), false, false);
	Mesh->SetMaterial(0, RiverMaterial ? RiverMaterial.Get() : OceanMaterial.Get());
	WaterSheets.Add(Mesh);
}

void AProceduralPlanet::Regenerate()
{
	Clear();
	// A new planet is a new home, in its own system.
	Given.Reset();
	bAway = false;
	LeftBehind.Empty();
	bAdrift = false;
	Initialise();
	if (Systems)
	{
		Systems->Restart();
		WorldNumber = Systems->GetHome();
		SetGravity(1.0);
		if (Fauna) Fauna->SetVisibility(true, true);
	}
	// A planet resized in play (tests, tools) takes its sky and its parked vehicles along: they were set down on the old ground.
	if (UWorld* World = GetWorld(); World && World->IsGameWorld() && HasActorBegunPlay())
	{
		SinkAtmosphereGround();
		// The planet turns under the player: after a new radius the player is set down on the new ground first, so that the
		// vehicles are parked next to the new landing site, not where the old planet was (they were lost, T184).
		const APlayerController* PC = World->GetFirstPlayerController();
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (UPlanetCharacterComponent* Player = Pawn ? Pawn->FindComponentByClass<UPlanetCharacterComponent>() : nullptr) Player->Respawn();
		SpawnVehicles();
	}
}

void AProceduralPlanet::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	if (!IsTemplate() && !bInitialised) Initialise();
}

#if WITH_EDITOR
void AProceduralPlanet::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	Regenerate();
}
#endif

void AProceduralPlanet::BeginPlay()
{
	Super::BeginPlay();
	PlanetSurge::Set(PlanetSurge::FQuake());
	// The planet turns under the player, so the world height of a place means nothing: long trips and jumps
	// carry it kilometres down, where the engine would destroy the character (10 km by default).
	GetWorld()->GetWorldSettings()->bEnableWorldBoundsChecks = false;
	Seed = FPlanetShape::ChooseSeed(Seed, FCommandLine::Get(), GetWorld()->URL.GetOption(TEXT("Seed="), nullptr));
	Radius = float(FPlanetShape::ChooseRadius(Radius, FCommandLine::Get(), GetWorld()->URL.GetOption(TEXT("Radius="), nullptr)));
	Systems = NewObject<UPlanetSystemComponent>(this, TEXT("Systems"));
	Systems->RegisterComponent();
	Regenerate();
	SinkAtmosphereGround();
	if (bWildlife)
	{
		Fauna = NewObject<UPlanetFaunaComponent>(this, TEXT("Fauna"));
		Fauna->SetupAttachment(GetRootComponent());
		Fauna->RegisterComponent();
	}
	if (Atlas)
	{
		Sites = NewObject<UPlanetSitesComponent>(this, TEXT("Sites"));
		Sites->Ground = TerrainMaterial;
		Sites->SetupAttachment(GetRootComponent());
		Sites->RegisterComponent();
	}
}

void AProceduralPlanet::FollowClouds(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt)
{
	if (HighClouds) HighClouds->Follow(Weather, GetActorTransform().InverseTransformPositionNoScale(Eye), Dt);
}

void AProceduralPlanet::SinkAtmosphereGround()
{
	// The sky is made for one planet on the map: its ground follows the radius, its top the chosen thickness, and the
	// ground goes under the deepest sea bed (below it the sun does not shine).
	for (TActorIterator<ASkyAtmosphere> It(GetWorld()); It; ++It)
	{
		USkyAtmosphereComponent* Sky = It->GetComponent();
		if (!MapAir.IsSet())
		{
			MapAir = PlanetAir::FAir{ Sky->BottomRadius, Sky->AtmosphereHeight, Sky->RayleighScatteringScale,
				Sky->RayleighExponentialDistribution, Sky->MieScatteringScale, Sky->MieExponentialDistribution };
			MapRayleigh = Sky->RayleighScattering;
			MapAbsorption = Sky->OtherAbsorptionScale;
		}
		// The air reaches at least where space begins: under it the sky stays blue around the clouds.
		const double SpaceStart = SpaceBase() + PlanetMoves::SpaceAltitude;
		// Half the air of the Earth left the sky of noon navy blue, black in the mountains (T262).
		const PlanetAir::FAir Fit = PlanetAir::Earthly(PlanetAir::Thickened(
			PlanetAir::Fitted(MapAir.GetValue(), Radius / 100000.0, FMath::Max(double(AtmosphereHeight), SpaceStart) / 100000.0),
			SpaceStart / 300000.0), MapRayleigh.B);
		const PlanetAir::FAir Deep = PlanetAir::Sunk(Fit, (Radius - Shape.OceanDepth - 1000.0) / 100000.0);
		Sky->SetBottomRadius(float(Deep.BottomKm));
		Sky->SetAtmosphereHeight(float(Deep.HeightKm));
		// Each world has its own air: how much, and the colour it gives the sky.
		const PlanetAir::FHue Hue = PlanetAir::HueOf(Shape.Nature, Shape.AirShare);
		Sky->SetRayleighScatteringScale(float(Deep.Rayleigh * Hue.Gas));
		Sky->SetMieScatteringScale(float(Deep.Mie * Hue.Dust));
		Sky->SetRayleighScattering(MapRayleigh * Hue.Colour);
		Sky->SetOtherAbsorptionScale(MapAbsorption * float(FMath::Min(1.0, Hue.Gas)));
		Sky->SetRayleighExponentialDistribution(float(Deep.RayleighScaleKm));
		Sky->SetMieExponentialDistribution(float(Deep.MieScaleKm));
		// Around a star there is neither air nor ground: left there, its ground would hide the very light of the star.
		Sky->SetVisibility(Shape.Nature != PlanetSystem::EKind::Star);
		// Its centre is the planet's.
		It->SetActorLocation(GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);

		// The clouds stand on the atmosphere's ground, sunk under the sea bed: their altitudes are counted from it.
		const double SunkKm = Fit.BottomKm - Deep.BottomKm;
		const PlanetClouds::FStoreys Storeys = PlanetClouds::StoreysUnder(SpaceStart / 100000.0, CloudBaseKm, CloudTopKm);
		LowClouds = Storeys.LowBase * 1.0e5;
		if (GetWorld()->IsGameWorld())
		{
			if (!HighClouds)
			{
				HighClouds = NewObject<UPlanetHighClouds>(this, TEXT("HighClouds"), RF_Transient);
				HighClouds->SetupAttachment(GetRootComponent());
				HighClouds->RegisterComponent();
			}
			HighClouds->Fit(Radius, Storeys, Hue.bClouds);
		}
		for (TActorIterator<AVolumetricCloud> Cloud(GetWorld()); Cloud; ++Cloud)
		{
			if (UVolumetricCloudComponent* Layer = Cloud->FindComponentByClass<UVolumetricCloudComponent>())
			{
				Layer->SetVisibility(Hue.bClouds);
				// Under the ceiling of the planes, so they can fly through the clouds and over them.
				Layer->SetLayerBottomAltitude(float(SunkKm + Storeys.LowBase));
				Layer->SetLayerHeight(float(Storeys.LowTop - Storeys.LowBase));
				// Seen from a plane the far clouds must still be there.
				Layer->SetTracingMaxDistance(60.f);
				// Each cloud has the light of its own place: white at noon, red at the edge of the night, seen from the ground or from orbit.
				Layer->SetbUsePerSampleAtmosphericLightTransmittance(true);
				Layer->SetTracingStartMaxDistance(20000.f); // from afar too: nothing flat stands in for them (R156)
			}
		}
	}
}

void AProceduralPlanet::EndPlay(const EEndPlayReason::Type Reason)
{
	Clear();
	Super::EndPlay(Reason);
}

FVector AProceduralPlanet::GetSpawnLocation(float AboveGround) const
{
	return SurfacePoint(Shape.FindSpawnDirection(), AboveGround);
}

FVector AProceduralPlanet::SurfacePoint(const FVector& Direction, float Above) const
{
	const FVector Dir = Direction.GetSafeNormal();
	const double Height = FMath::Max(0.0, Shape.Height(Dir));
	return GetActorTransform().TransformPositionNoScale(Dir * (Shape.Radius + Height + Above));
}

static TAutoConsoleVariable<float> CVarRebase(TEXT("planet.RebaseDistance"), 0.f,
	TEXT("Distance from the world origin, cm, beyond which the world is moved back; 0 keeps the planet's own."));

double AProceduralPlanet::RebaseLimit() const
{
	const float Override = CVarRebase.GetValueOnGameThread();
	return Override > 0.f ? double(Override) : RebaseDistance;
}

namespace
{
	/** The arm keeps where it was to itself. */
	struct FArmMemory : public USpringArmComponent
	{
		static FVector& Tip(USpringArmComponent& Arm) { return Arm.*(&FArmMemory::PreviousDesiredLoc); }
		static FVector& Root(USpringArmComponent& Arm) { return Arm.*(&FArmMemory::PreviousArmOrigin); }
		static FRotator& Look(USpringArmComponent& Arm) { return Arm.*(&FArmMemory::PreviousDesiredRot); }
	};
}

void AProceduralPlanet::CarryArms(AActor* Actor, TFunctionRef<FVector(const FVector&)> Carry, const FQuat& Turn)
{
	TInlineComponentArray<USpringArmComponent*> Arms(Actor);
	for (USpringArmComponent* Arm : Arms)
	{
		FArmMemory::Tip(*Arm) = Carry(FArmMemory::Tip(*Arm));
		FArmMemory::Root(*Arm) = Carry(FArmMemory::Root(*Arm));
		FArmMemory::Look(*Arm) = (Turn * FArmMemory::Look(*Arm).Quaternion()).Rotator();
		if (!Arm->IsUsingAbsoluteRotation()) continue;
		Arm->SetWorldRotation(Turn * Arm->GetComponentQuat());
		Arm->TargetOffset = Turn.RotateVector(Arm->TargetOffset);
	}
}

void AProceduralPlanet::Recenter(const FVector& Pivot)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.Recenter);
	const FVector Up = UpAt(Pivot);
	const FQuat Turn = FQuat::FindBetweenNormals(Up, FVector::UpVector);
	// Physics and the graphics card compute in part with floats: the player stays near the origin.
	const FVector Shift = PlanetRebaseShift(Pivot, RebaseLimit());
	if (Turn.IsIdentity(1.e-6f) && Shift.IsZero()) return;
	const double RecenterStart = FPlatformTime::Seconds();
	struct FTimer
	{
		AProceduralPlanet* Planet; double Start;
		~FTimer()
		{
			Planet->LastRecenterMs = float((FPlatformTime::Seconds() - Start) * 1000.0);
			Planet->LongestRecenterMs = FMath::Max(Planet->LongestRecenterMs, Planet->LastRecenterMs);
			++Planet->RecenterCount;
		}
	} Timer{ this, RecenterStart };
	OriginShift += Shift;

	// A long jump: unload terrain and vegetation, the destination streams in afterwards. The planet is the same: its rivers stay laid. Not when the world only turns
	// about someone who is already there (a ship coming down from space).
	const bool bThere = bHasLastView && FVector::DotProduct(LastView.GetSafeNormal(), DirectionAt(Pivot)) > FMath::Cos(FMath::DegreesToRadians(5.0));
	if (Turn.GetAngle() > FMath::DegreesToRadians(5.0) && !bThere)
	{
		Unload();
	}

	// Rigid motion of the whole world (turned about the pivot, then brought home): nothing moves relative to anything else.
	auto Carry = [&Turn, &Pivot, &Shift](const FVector& P) { return Pivot + Shift + Turn.RotateVector(P - Pivot); };
	SetActorLocationAndRotation(Carry(GetActorLocation()), Turn * GetActorQuat(), false, nullptr, ETeleportType::TeleportPhysics);

	for (int32 i = Riders.Num() - 1; i >= 0; --i)
	{
		AActor* Actor = Riders[i].Get();
		if (!Actor)
		{
			Riders.RemoveAtSwap(i);
			continue;
		}
		CarryArms(Actor, Carry, Turn);
		UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
		const bool bSimulating = Body && Body->IsSimulatingPhysics();
		const FVector Velocity = bSimulating ? Body->GetPhysicsLinearVelocity() : FVector::ZeroVector;
		const FVector Spin = bSimulating ? Body->GetPhysicsAngularVelocityInDegrees() : FVector::ZeroVector;
		Actor->SetActorLocationAndRotation(Carry(Actor->GetActorLocation()), Turn * Actor->GetActorQuat(),
			false, nullptr, ETeleportType::TeleportPhysics);
		// A character standing on the ground is also dragged by it on its next move: told to forget, or it moves twice.
		if (ACharacter* Character = Cast<ACharacter>(Actor)) Character->GetCharacterMovement()->SaveBaseLocation();
		if (bSimulating)
		{
			Body->SetPhysicsLinearVelocity(Turn.RotateVector(Velocity));
			Body->SetPhysicsAngularVelocityInDegrees(Turn.RotateVector(Spin));
		}
	}

	// The explorer is not a rider: the ground drags them, but in the air or in water nothing would.
	// Only the shift concerns them, the turn is about the point they stand on.
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	ACharacter* Explorer = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!Shift.IsZero() && Explorer && !Riders.Contains(Explorer))
	{
		CarryArms(Explorer, Carry, FQuat::Identity);
		Explorer->SetActorLocation(Carry(Explorer->GetActorLocation()), false, nullptr, ETeleportType::TeleportPhysics);
		// A body rolling on its own (ragdoll) is not on the capsule.
		USkeletalMeshComponent* Body = Explorer->GetMesh();
		if (!Body->GetAttachParent()) Body->SetWorldLocation(Carry(Body->GetComponentLocation()), false, nullptr, ETeleportType::TeleportPhysics);
		Explorer->GetCharacterMovement()->SaveBaseLocation();
	}

	// The camera is only placed again at the end of the frame: until then, whoever asks where the eye is (the squares, the plants, the
	// water) got its old place, twenty kilometres off on the moved planet, and threw away all that was around the player.
	if (APlayerCameraManager* Camera = PC ? PC->PlayerCameraManager.Get() : nullptr)
	{
		const bool bRides = PC->GetPawn() && Riders.Contains(PC->GetPawn());
		auto Moved = [&](FMinimalViewInfo Eye)
		{
			Eye.Location = bRides ? Carry(Eye.Location) : Eye.Location + Shift;
			if (bRides) Eye.Rotation = (Turn * Eye.Rotation.Quaternion()).Rotator();
			return Eye;
		};
		Camera->SetCameraCachePOV(Moved(Camera->GetCameraCacheView()));
		Camera->SetLastFrameCameraCachePOV(Moved(Camera->GetLastFrameCameraCacheView()));
		if (UPlanetSmoothView* Eased = Cast<UPlanetSmoothView>(Camera->FindCameraModifierByClass(UPlanetSmoothView::StaticClass())))
		{
			Eased->Carry([&](const FVector& P) { return bRides ? Carry(P) : P + Shift; }, bRides ? Turn : FQuat::Identity);
		}
	}

	if (SkyView.IsValid()) SkyView->CarryClouds(FTransform(Turn, Pivot + Shift - Turn.RotateVector(Pivot)));

	// The sun and the sky belong to the planet, so day and night stay attached to the ground.
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor->IsA<ADirectionalLight>())
		{
			Actor->SetActorRotation(Turn * Actor->GetActorQuat());
		}
		else if (Actor->IsA<ASkyAtmosphere>())
		{
			Actor->SetActorLocation(GetActorLocation());
		}
	}
}

void AProceduralPlanet::RecenterOnPlayer()
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || bHoldStill) return;
	const FVector Location = Pawn->GetActorLocation();
	const double Cos = FVector::DotProduct(UpAt(Location), FVector::UpVector);
	// Each move of the world costs the shadows and the light their memory: in fast flight, where nothing stands on the ground, they wait.
	const APlanetCraft* Craft = Cast<APlanetCraft>(Pawn);
	const bool bFast = Craft && Craft->IsAirborne() && Craft->GetVelocity().SizeSquared() > FMath::Square(8000.0);
	const double Degrees = bFast ? FMath::Max(3.0, double(RecenterDegrees)) : double(RecenterDegrees);
	const double Limit = RebaseLimit() * (bFast ? 10.0 : 1.0);
	if (Cos < FMath::Cos(FMath::DegreesToRadians(Degrees)) || Location.SizeSquared() > FMath::Square(Limit))
	{
		Recenter(Location);
	}
}

int32 AProceduralPlanet::GetVisibleTileCount() const
{
	int32 Total = 0;
	for (const auto& Pair : Chunks) Total += Pair.Value.bVisible ? 1 : 0;
	return Total;
}

int32 AProceduralPlanet::GetTileLevelAt(FVector Direction) const
{
	const FVector Dir = Direction.GetSafeNormal();
	int32 Level = -1;
	double Best = UE_BIG_NUMBER;
	for (const auto& Pair : Chunks)
	{
		if (!Pair.Value.bVisible) continue;
		// Nearest in units of its own size, so that a big square holding the point beats a small one beside it.
		const double Away = FVector::Dist(KeyDir(Pair.Key, 0.5, 0.5), Dir) * double(1 << Pair.Key.Level);
		if (Away < Best)
		{
			Best = Away;
			Level = Pair.Key.Level;
		}
	}
	return Level;
}

int32 AProceduralPlanet::GetFarTreeCount() const
{
	int32 Total = 0;
	for (const auto& Pair : Cells)
	{
		if (!Pair.Value.bFar) continue;
		for (const auto& C : Pair.Value.Components)
		{
			if (C.IsValid()) Total += C->GetInstanceCount();
		}
	}
	return Total;
}

int32 AProceduralPlanet::GetInstanceCount() const
{
	int32 Total = 0;
	for (const auto& Pair : Cells)
	{
		// The far trees live in their own radius: counting them would trim the near plants.
		if (Pair.Value.bFar) continue;
		for (const auto& C : Pair.Value.Components)
		{
			if (C.IsValid()) Total += C->GetInstanceCount();
		}
	}
	return Total;
}

void AProceduralPlanet::SetDetailEye(FVector World, bool bOn)
{
	if (bOn) DetailEye = GetActorTransform().InverseTransformPositionNoScale(World);
	else DetailEye.Reset();
}

double AProceduralPlanet::PlantEnd(int32 Tier) const
{
	const double End = Tier == FarTreeTier ? FarTreeRadius : TierRadius.IsValidIndex(Tier) ? TierRadius[Tier] : 10000.f;
	return End * (PlantReach.IsValidIndex(Tier) ? PlantReach[Tier] : 1.f);
}

void AProceduralPlanet::SetPlantReach(int32 Tier, float Share)
{
	if (PlantReach.Num() < TierCount) PlantReach.Init(1.f, TierCount);
	for (int32 i = 0; i < TierCount; ++i) if (Tier < 0 || i == Tier) PlantReach[i] = FMath::Clamp(Share, 0.01f, 1.f);
	for (auto& Pair : Cells)
	{
		for (int32 i = 0; i < Pair.Value.Components.Num() && i < Pair.Value.Tiers.Num(); ++i)
		{
			UHierarchicalInstancedStaticMeshComponent* C = Pair.Value.Components[i].Get();
			if (C && (Tier < 0 || Pair.Value.Tiers[i] == Tier)) SetPlantDistance(*C, Pair.Value.Tiers[i]);
		}
	}
}

void AProceduralPlanet::SetPlantDistance(UHierarchicalInstancedStaticMeshComponent& C, int32 Tier) const
{
	const double End = PlantEnd(Tier);
	C.SetCullDistances(int32(End * 0.75), int32(End));
}

bool AProceduralPlanet::GetViewLocation(FVector& Out) const
{
	const UWorld* World = GetWorld();
	if (const APlayerController* PC = World->GetFirstPlayerController())
	{
		FRotator Unused;
		PC->GetPlayerViewPoint(Out, Unused);
		return true;
	}
	if (World->ViewLocationsRenderedLastFrame.Num() > 0)
	{
		Out = World->ViewLocationsRenderedLastFrame[0];
		return true;
	}
	return false;
}

static TAutoConsoleVariable<int32> CVarJournal(TEXT("planet.Journal"), 0, TEXT("1 records which squares and plants come and go; 0 writes Saved/journal.csv."));
static bool CVarJournalOn();
static TAutoConsoleVariable<int32> CVarFauna(TEXT("planet.Fauna"), 1, TEXT("0 leaves the animals where they stand, for measurements."));
static TAutoConsoleVariable<float> CVarDetail(TEXT("planet.Detail"), 0.f, TEXT("Fineness of the relief, 0.7 to 1, whatever the frames cost; 0 leaves it to the governor."));

void AProceduralPlanet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bInitialised) Initialise();
	if (!bWaterLaid || WaterPending.IsValid() || WaterToLay.Num() > 0) LayWater(Frame == 0 || !GetWorld()->IsGameWorld());
	++Frame;

	if (GetWorld()->IsGameWorld())
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(Planet.World);
		// Ignore the loading hitches of the first seconds.
		if (GetWorld()->GetTimeSeconds() > 20.f) 
		{
			if (Frame % 30 == 0)
			{
				CountedInstances = GetInstanceCount();
				CountedMemoryMB = double(FPlatformMemory::GetStats().UsedPhysical) / (1024.0 * 1024.0);
			}
			// The render thread's and the card's times include their wait for the screen: only the game thread is weighed apart.
			const double GameMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
			Governor.Update(PlanetDetail::FGovernor::WeighedFrameMs(DeltaSeconds * 1000.0, GameMs), FMath::Min(DeltaSeconds, 0.1f), CountedInstances, Chunks.Num(), CountedMemoryMB);
			if (const float Fixed = CVarDetail.GetValueOnGameThread(); Fixed > 0.f) Governor.Factor = FMath::Clamp(double(Fixed), PlanetDetail::FGovernor::MinFactor, 1.0);
			PlanetQuality::ScaleResolution(Governor.Resolution);
		}
		AttachExplorer();
		if (!bAdrift) RecenterOnPlayer();
		if (Systems) Systems->Update(DeltaSeconds);
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (const APawn* Pawn = PC->GetPawn()) UpdateVehicles(Pawn->GetActorLocation());
			FloatCars(DeltaSeconds);
		}
	}

	FVector View;
	if (!GetViewLocation(View)) return;
	FVector Local = GetActorTransform().InverseTransformPositionNoScale(View);
	if (GetWorld()->IsGameWorld()) DressWoods(View);
	if (GetWorld()->IsGameWorld()) UpdateSurge(Local);
	const bool bUnder = IsUnderSea(View);
	if (bUnder != bEyeUnderSea)
	{
		bEyeUnderSea = bUnder;
		for (auto& Pair : Chunks)
		{
			UPlanetGroundMesh* Mesh = Pair.Value.Mesh.Get();
			if (Mesh && Mesh->GetNumSections() > 2) Mesh->SetMeshSectionVisible(2, !bUnder && (bFlood || !Pair.Value.bLow));
		}
	}
	if (DetailEye) Local = *DetailEye;
	// Where the viewer will be in two seconds; fast, more squares are built at once.
	const double Dt = FMath::Max(double(DeltaSeconds), 1.0e-3);
	const FVector Velocity = bHasLastView ? (Local - LastView) / Dt : FVector::ZeroVector;
	LastView = Local;
	bHasLastView = true;
	const double Fast = Velocity.Size();
	// A recentring or a teleport is not a speed.
	if (Fast > 200.0 && Fast < 2.0e5)
	{
		Pace = FMath::Lerp(Velocity, Pace, Pace.IsZero() ? 0.0 : FMath::Exp(-Dt / 0.4));
		// Along the ground, at the height the viewer flies now: following the nose up and down, it dived to the ground at each
		// push of the stick and climbed at each pull, and the squares ahead went finer and coarser again by the second.
		AheadView = (Local + Pace.GetClampedToMaxSize(1.0e5) * 2.0).GetSafeNormal() * Local.Size();
		BuildSlots = Fast > 6000.0 ? MaxInFlight * 2 : MaxInFlight;
	}
	else
	{
		AheadView = Pace = FVector::ZeroVector;
		BuildSlots = MaxInFlight;
	}
	if (CVarJournalOn())
	{
		Journal.Add(FString::Printf(TEXT("%d,view,0,0,0,0,%.0f,%.0f,%.0f,%.3f"), int32(Frame), (AheadView.IsZero() ? 0.0 : FVector::Dist(AheadView, Local)), Fast, Dt * 1000.0, Governor.Factor));
	}
	UpdateTerrain(Local);
	UpdateScatter(Local);
	if (Fauna && !Shape.IsDry() && CVarFauna.GetValueOnGameThread() != 0)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(Planet.Fauna);
		const APlayerController* Eyes = GetWorld()->GetFirstPlayerController();
		const APawn* Body = Eyes ? Eyes->GetPawn() : nullptr;
		// How loud one is: crouched, still, walking, running, at the wheel (PlanetHerd::FThreat).
		const ACharacter* OnFoot = Cast<ACharacter>(Body);
		const APlanetCraft* Ridden = Cast<APlanetCraft>(Body);
		const double Noise = !Body ? 0.7 : Ridden && Ridden->Kind == EPlanetCraftKind::Bicycle ? 0.9 : !OnFoot ? (Fast > 100.0 ? 2.5 : 0.8) : OnFoot->bIsCrouched ? 0.4 : Fast < 60.0 ? 0.7 : Fast < 450.0 ? 1.0 : 1.6;
		Fauna->Update(Shape, Local, Body ? GetActorTransform().InverseTransformPositionNoScale(Body->GetActorLocation()) : Local, GetWorld()->GetTimeSeconds(),
			Systems ? FVector::DotProduct(Systems->GetSunDirection(), UpAt(View)) : 1.0, Noise);
	}
	if (Sites)
	{
		TRACE_CPUPROFILER_EVENT_SCOPE(Planet.Sites);
		Sites->Update(Atlas, Local);
	}
	if (bVehicleDamage) UpdateDamage(DeltaSeconds);
}

void AProceduralPlanet::AttachExplorer()
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	ACharacter* Character = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!Character || Character->FindComponentByClass<UPlanetCharacterComponent>()) return;
	UPlanetCharacterComponent* Explorer = NewObject<UPlanetCharacterComponent>(Character, TEXT("PlanetCharacter"));
	Explorer->Planet = this;
	Explorer->RegisterComponent();

	if (CharacterVisual)
	{
		for (UActorComponent* Component : Character->GetComponents())
		{
			UChildActorComponent* Visual = Cast<UChildActorComponent>(Component);
			if (Visual && Visual->GetName().Contains(TEXT("VisualOverride")))
			{
				Visual->SetChildActorClass(CharacterVisual);
				// The source skeleton stays hidden but keeps animating.
				Character->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Character->GetMesh()->SetVisibility(false, false);
			}
		}
	}
	SpawnVehicles();
}

TArray<APawn*> AProceduralPlanet::GetVehiclePawns() const
{
	TArray<APawn*> Out;
	for (const TWeakObjectPtr<APawn>& V : Vehicles)
	{
		if (V.IsValid()) Out.Add(V.Get());
	}
	return Out;
}

bool AProceduralPlanet::SeaCorners(const FVector& Dir, const FProcMeshVertex* (&Corner)[3], double (&Share)[3], float& Period) const
{
	// Invert FaceDir. Use the same triangle, quantized depths and bed slopes as the rendered ocean.
	uint8 Face = 0;
	for (uint8 F = 1; F < 6; ++F)
		if ((Dir | FaceN[F]) > (Dir | FaceN[Face])) Face = F;
	const double Axis = Dir | FaceN[Face];
	if (Axis <= 0.0) return false;
	const double U = 0.5 + 2.0 / UE_DOUBLE_PI * FMath::Atan2(Dir | FaceU[Face], Axis);
	const double V = 0.5 + 2.0 / UE_DOUBLE_PI * FMath::Atan2(Dir | FaceV[Face], Axis);
	for (int32 Level = FinestLevel; Level >= RootLevel; --Level)
	{
		const int32 Count = 1 << Level;
		const int32 X = FMath::Clamp(FMath::FloorToInt(U * Count), 0, Count - 1);
		const int32 Y = FMath::Clamp(FMath::FloorToInt(V * Count), 0, Count - 1);
		const FChunk* Chunk = Chunks.Find(FPlanetKey{ Face, uint8(Level), X, Y });
		if (!Chunk || !Chunk->bVisible) continue;
		UPlanetGroundMesh* Mesh = Chunk->Mesh.Get();
		if (!Mesh || Chunk->RollerHs <= 0.f) return false;
		const FProcMeshSection* Section = Mesh->GetProcMeshSection(1);
		constexpr int32 N = WaterQuads + 1;
		if (!Section || Section->ProcVertexBuffer.Num() < N * N) return false;
		const double S = FMath::Clamp(U * Count - X, 0.0, 1.0) * WaterQuads;
		const double T = FMath::Clamp(V * Count - Y, 0.0, 1.0) * WaterQuads;
		const int32 I = FMath::Min(int32(S), WaterQuads - 1);
		const int32 J = FMath::Min(int32(T), WaterQuads - 1);
		const int32 A = J * N + I;
		const double Fx = S - I, Fy = T - J;
		const bool bNear = Fx + Fy <= 1.0;
		const FProcMeshVertex* All = Section->ProcVertexBuffer.GetData();
		Corner[0] = All + (bNear ? A : A + N + 1), Corner[1] = All + A + 1, Corner[2] = All + A + N;
		Share[0] = bNear ? 1.0 - Fx - Fy : Fx + Fy - 1.0, Share[1] = bNear ? Fx : 1.0 - Fy, Share[2] = bNear ? Fy : 1.0 - Fx;
		Period = Chunk->RollerPeriod;
		return true;
	}
	return false;
}

double AProceduralPlanet::ShoreLift(const FVector& Dir, double Time, double Level) const
{
	const FProcMeshVertex* Corner[3];
	double Share[3], Sum = 0.0;
	float Period = 0.f;
	double Near = 0.0, Own = 0.0, Sheet = 0.0;
	if (NearSurf.IsValid()) NearSurf->LiftAt(Dir, Shape.Radius, Time, Near, Own);
	if (!SeaCorners(Dir, Corner, Share, Period)) return Own * Near;
	const FVector Local = Dir * Shape.Radius;
	for (int32 i = 0; i < 3; ++i)
	{
		const FProcMeshVertex& P = *Corner[i];
		const double Slope = FVector(P.UV0.X, P.UV0.Y, P.UV1.X).Size();
		const double Deep = FMath::Clamp(P.Color.R * (1500.0 / 255.0) + Level - FMath::Max(P.UV3.Y, 0.0), 0.0, 1500.0);
		// The sheet that runs up the sand, whatever draws the rollers.
		Sheet += Share[i] * PlanetSurge::Swash(Local, Deep, P.UV2.X, P.UV2.Y, Period, Time);
		Sum += Share[i] * PlanetSurf::Height(Deep, FMath::Clamp(Slope, 0.4 * P.UV2.Y, 2.5 * P.UV2.Y), P.UV2.X, Period, Time) * P.UV3.X;
	}
	return FMath::Lerp(Sum, Near, Own) + Sheet;
}

bool AProceduralPlanet::SurfAt(const FVector& Dir, FPlanetSurfPoint& Out) const
{
	const FProcMeshVertex* Corner[3];
	double Share[3];
	float Period = 0.f;
	if (!SeaCorners(Dir, Corner, Share, Period)) return false;
	Out = FPlanetSurfPoint();
	Out.Slope = Out.Mean = 0.0;
	Out.Period = Period;
	for (int32 i = 0; i < 3; ++i)
	{
		const FProcMeshVertex& P = *Corner[i];
		const double S = Share[i];
		Out.Depth += S * P.Color.R * (1500.0 / 255.0);
		Out.Slope += S * FMath::Clamp(FVector(P.UV0.X, P.UV0.Y, P.UV1.X).Size(), 0.4 * P.UV2.Y, 2.5 * P.UV2.Y);
		Out.Hs += S * P.UV2.X;
		Out.Mean += S * P.UV2.Y;
		Out.Fall += S * FVector(P.UV0.X, P.UV0.Y, P.UV1.X);
		Out.Apart += S * FMath::Clamp(P.UV3.X, 0.0, 1.0);
		Out.Turbid += S * P.Color.G / 255.0;
		Out.Mud += S * P.Color.B / 255.0;
		Out.Exposure += S * P.Color.A / 255.0;
	}
	return Out.Slope >= 2.0e-3;
}

float AProceduralPlanet::SeaHeightAt(const FVector& World) const
{
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(World);
	// A course or a lake lies flat at its own level; the swell belongs to the sea.
	const double Level = Shape.WaterLevel(Local.GetSafeNormal());
	const double Surge = SurgeAt(World);
	if (Level > 1.0 && Level >= Surge) return float(Level);
	const FVector Dir = Local.GetSafeNormal();
	const double Time = GetWorld()->GetTimeSeconds();
	const double Depth = Surge - Shape.Height(Dir);
	const double Swell = Surge + PlanetWaves::Height(Local, Time, Depth, Shape.Exposure(Dir));
	if (Depth <= -200.0 || Depth >= PlanetSurf::FadeDepth) return float(Swell);
	// Keep the water above the bed even where the coarse mesh straddles the shore.
	return float(FMath::Max(Surge - 0.78 * FMath::Max(Depth, 0.0), Swell + ShoreLift(Dir, Time, Surge)));
}

float AProceduralPlanet::SurgeAt(const FVector& World) const
{
	const PlanetSurge::FQuake& Event = PlanetSurge::Get();
	if (Shape.IsDry() || (!Event.IsSet() && PlanetSurge::StormRise(PlanetWaves::SeaState()) <= 0.0)) return 0.f;
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(World), Dir = Local.GetSafeNormal();
	const double Ground = Shape.Height(Dir);
	return float(PlanetSurge::Level(Event, Dir * Shape.Radius, GetWorld()->GetTimeSeconds(), -Ground, PlanetWaves::LongShare(Shape.Exposure(Dir, Ground)),
		PlanetWaves::SeaState(), Ground > 0.0 ? PlanetSurge::Sill(Shape, Dir) : 0.0));
}

float AProceduralPlanet::SurgeRoar(const FVector& World) const
{
	const PlanetSurge::FQuake& Event = PlanetSurge::Get();
	if (!Event.IsSet() || !GetWorld()) return 0.f;
	const double T = PlanetSurge::Since(Event, DirectionAt(World) * Shape.Radius, GetWorld()->GetTimeSeconds());
	return float(FMath::Clamp(Event.Height / 400.0, 0.0, 1.0) * FMath::SmoothStep(PlanetSurge::Arrival - 25.0, PlanetSurge::Arrival + 2.0, T)
		* (1.0 - 0.6 * FMath::SmoothStep(PlanetSurge::Arrival + 20.0, PlanetSurge::Arrival + 60.0, T)) * (1.0 - FMath::SmoothStep(300.0, PlanetSurge::Over, T)));
}

static TAutoConsoleVariable<float> CVarTsunami(TEXT("planet.Tsunami"), 0.f, TEXT("Calls a tsunami of that height in metres, from the nearest deep sea; it reaches the player in some ten seconds."));

void AProceduralPlanet::UpdateSurge(const FVector& Local)
{
	const double Time = GetWorld()->GetTimeSeconds();
	const FVector Dir = Local.GetSafeNormal(), Here = Dir * Shape.Radius;
	if (Shape.IsDry()) PlanetSurge::Set(PlanetSurge::FQuake());
	else
	{
		const PlanetSurge::FQuake& Event = PlanetSurge::Get();
		const bool bOver = !Event.IsSet() || PlanetSurge::Since(Event, Here, Time) > PlanetSurge::Over + 60.0;
		if (Event.IsSet() && bOver) PlanetSurge::Set(PlanetSurge::FQuake());
		const int64 SlotNow = FMath::FloorToInt64(Time / PlanetSurge::Slot);
		if (const double Called = CVarTsunami.GetValueOnGameThread(); Called > 0.0)
		{
			CVarTsunami->Set(0.f, ECVF_SetByConsole);
			PlanetSurge::FQuake New;
			FVector From;
			if (PlanetSurge::FindSource(Shape, Dir, 5.0e5, 6.0e6, From))
			{
				New.Source = From * Shape.Radius;
				New.Height = 100.0 * FMath::Min(Called, 10.0);
				New.Start = Time + 10.0 - FVector::Dist(New.Source, Here) / New.Speed;
				PlanetSurge::Set(New);
			}
		}
		else if (SlotNow != SurgeSlot && bOver && FMath::Abs(Local.Size() - Shape.Radius) < 2.0e6)
		{
			SurgeSlot = SlotNow;
			PlanetSurge::Set(PlanetSurge::EventFor(Shape, Dir, SlotNow));
		}
	}
	const PlanetSurge::FQuake& Event = PlanetSurge::Get();
	const double Storm = Shape.IsDry() ? 0.0 : PlanetSurge::StormRise(PlanetWaves::SeaState());
	// The rings are told from the shake to the last of them, whether the player is by the sea or not.
	const bool bActive = Event.IsSet() && Time > Event.Start;
	const bool bWet = bActive || Storm > 30.0;
	if (bWet != bFlood)
	{
		bFlood = bWet;
		for (auto& Pair : Chunks)
		{
			UPlanetGroundMesh* Mesh = Pair.Value.Mesh.Get();
			if (!Mesh || !Pair.Value.bLow || Mesh->GetNumSections() < 3) continue;
			Mesh->SetMeshSectionVisible(1, bFlood);
			Mesh->SetMeshSectionVisible(2, bFlood && !bEyeUnderSea);
		}
	}
	if (bActive)
	{
		const double Ground = Shape.Height(Dir), Since = PlanetSurge::Since(Event, Here, Time);
		if (Since > 0.0 && SeaWet.Y <= 0.0) SeaWet.X = 0.0;
		// As high as it comes on the coast nearby, kept as the mark of the highest wave.
		SeaWet.X = FMath::Max(SeaWet.X, PlanetSurge::Level(Event, Here, Time, 0.0, 0.0, 1.0, Ground > 0.0 ? PlanetSurge::Sill(Shape, Dir) : 0.0));
		SeaWet.Y = FMath::Max(SeaWet.Y, FMath::Clamp(Since / 20.0, 0.0, 1.0));
	}
	else SeaWet.Y = FMath::Max(0.0, SeaWet.Y - GetWorld()->GetDeltaSeconds() / 400.0);   // it dries in some minutes
	const bool bTell = bActive || Storm > 0.0 || SeaWet.Y > 0.0;
	if (!bTell && !bSurgeTold) return;
	bSurgeTold = bTell;
	UMaterialParameterCollection* Set = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MPC_PlanetWind.MPC_PlanetWind"));
	if (!Set) return;
	UKismetMaterialLibrary::SetVectorParameterValue(this, Set, TEXT("SurgeAt"), FLinearColor(float(Event.Source.X), float(Event.Source.Y), float(Event.Source.Z), bActive ? float(Event.Height) : 0.f));
	UKismetMaterialLibrary::SetVectorParameterValue(this, Set, TEXT("SurgeWhen"), FLinearColor(float(Event.Start), float(FMath::Max(Event.Speed, 1.0)), float(Storm), 0.f));
	UKismetMaterialLibrary::SetVectorParameterValue(this, Set, TEXT("SeaWet"), FLinearColor(float(SeaWet.X), float(SeaWet.Y), 0.f, 0.f));
}

FVector AProceduralPlanet::CurrentAt(const FVector& World) const
{
	const FTransform& Here = GetActorTransform();
	const FVector Local = Here.InverseTransformPositionNoScale(World);
	FPlanetHydrology::FWaterAt Water;
	if (Shape.Hydrology && Shape.Hydrology->Water(Local.GetSafeNormal(), Water) && Water.Level > 1.0)
	{
		return Here.TransformVectorNoScale(Water.Flow);
	}
	// The gyres belong to the sea: they die out in tinted water, as in the ocean material, and a channel has its own way.
	const FVector Dir = Local.GetSafeNormal();
	const double Open = 1.0 - FMath::Min(1.0, 6.0 * Shape.WaterLook(Dir).X);
	FVector Flood = FVector::ZeroVector;
	if (const PlanetSurge::FQuake& Event = PlanetSurge::Get(); Event.IsSet())
	{
		// The water of a tsunami runs in, then drags out.
		const double Ground = Shape.Height(Dir);
		const FVector Way = Local - Event.Source;
		Flood = (Way - Dir * (Way | Dir)).GetSafeNormal() * PlanetSurge::Flow(Event, Dir * Shape.Radius, GetWorld()->GetTimeSeconds(), -Ground,
			PlanetWaves::LongShare(Shape.Exposure(Dir, Ground)), Ground > 0.0 ? PlanetSurge::Sill(Shape, Dir) : 0.0);
	}
	return Here.TransformVectorNoScale(PlanetWaves::Current(Local) * (Open * (1.0 - Shape.River(Dir))) + Shape.Stream(Dir) + Flood);
}

bool AProceduralPlanet::FindSeat(const APawn* Vehicle, FVector& Seat) const
{
	if (CarClass && Vehicle && Vehicle->IsA(CarClass)) Seat = CarSeat;
	else if (SecondCarClass && Vehicle && Vehicle->IsA(SecondCarClass)) Seat = SecondCarSeat;
	else if (const APlanetCraft* Craft = Cast<APlanetCraft>(Vehicle)) return Craft->FindSeat(Seat);
	else return false;
	return true;
}

bool AProceduralPlanet::LeaveMark(int32 Source, const FVector& World, const FVector& Heading, float Size, float Spacing)
{
	if (!MarkMaterial) return false;
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(World);
	const FVector Dir = Local.GetSafeNormal();
	// Only soft ground keeps a print: snow (A) and sand (B).
	const double Height = Shape.Height(Dir);
	if (Local.Size() - Shape.Radius < Height - 100.0) return false;   // in a cave: the snow lies on the hill above
	const FLinearColor Ground = Shape.Weights(Dir, Height, 1.0);
	if (Ground.A < 0.3f && Ground.B < 0.3f) return false;
	const int32 Slot = Trails.Add(Source, Local, Size, Spacing);
	if (Slot == INDEX_NONE) return false;

	if (MarkDecals.Num() < FPlanetTrails::Count) MarkDecals.SetNum(FPlanetTrails::Count);
	UDecalComponent* Decal = MarkDecals[Slot];
	if (!Decal)
	{
		Decal = NewObject<UDecalComponent>(this);
		Decal->SetupAttachment(GetRootComponent());   // turns with the planet
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(MarkMaterial, Decal);
		Decal->SetDecalMaterial(Look);
		Decal->SetFadeScreenSize(0.002f);
		Decal->RegisterComponent();
		MarkDecals[Slot] = Decal;
	}
	if (UMaterialInstanceDynamic* Look = Cast<UMaterialInstanceDynamic>(Decal->GetDecalMaterial())) Look->SetScalarParameterValue(TEXT("Snow"), Ground.A > Ground.B ? 1.f : 0.f);
	Decal->DecalSize = FVector(26.0, Size * 0.62, Size * 1.15);   // depth, half width, half length
	// A decal projects along its X axis: straight down.
	Decal->SetWorldLocationAndRotation(World, FRotationMatrix::MakeFromXZ(-UpAt(World), Heading).ToQuat());
	Decal->SetVisibility(true);
	Decal->MarkRenderStateDirty();
	return true;
}

int32 AProceduralPlanet::GetMarkCount() const
{
	int32 Used = 0;
	for (const FVector4f& Mark : Trails.Marks) Used += Mark.W > 0.f ? 1 : 0;
	return Used;
}

void AProceduralPlanet::SpawnVehicles()
{
	for (const TWeakObjectPtr<APawn>& V : Vehicles)
	{
		if (V.IsValid()) V->Destroy();
	}
	Vehicles.Empty();
	Cars.Empty();
	Trails.Clear();   // marks belong to the previous planet
	for (UDecalComponent* Decal : MarkDecals)
	{
		if (Decal) Decal->SetVisibility(false);
	}
	if (!GetWorld()->IsGameWorld()) return;

	const FVector Home = Shape.FindSpawnDirection();
	TArray<FVector> Taken = { Home };   // the player spawns here
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto Place = [this](const FVector& Dir, double Above)
	{
		const FVector Location = SurfacePoint(Dir, float(Above));
		const FVector Up = UpAt(Location);
		FVector Forward = FVector::VectorPlaneProject(FVector::ForwardVector, Up).GetSafeNormal();
		return FTransform(FRotationMatrix::MakeFromZX(Up, Forward).ToQuat(), Location);
	};

	double Offset = 500.0;
	for (TSubclassOf<APawn> Class : { CarClass, SecondCarClass })
	{
		if (!Class) continue;
		const FVector Site = Shape.FindSiteNear(Home, Offset, false, Taken);
		if (Site.IsZero()) continue;
		Taken.Add(Site);
		const FTransform World = Place(Site, 90.0);
		FParkedCar& Car = Cars.AddDefaulted_GetRef();
		Car.Class = Class;
		Car.World = WorldNumber;
		Car.Local = World.GetRelativeTransform(FTransform(GetActorQuat(), GetActorLocation()));
		if (APawn* Pawn = SpawnCar(Car)) Vehicles.Add(Pawn);
		Offset += 500.0;
	}

	struct FCraftSpec { EPlanetCraftKind Kind; UStaticMesh* Mesh; double Distance; bool bWater; double Depth = 250.0; };
	TArray<FCraftSpec> Specs = {
		{ EPlanetCraftKind::Hybrid, HybridMesh, 1500.0, false },
		{ EPlanetCraftKind::Plane, PlaneMesh, 2500.0, false },
		{ EPlanetCraftKind::Boat, BoatMesh, 600.0, true },
	};
	for (const EPlanetCraftKind Kind : PlanetFleet::Kinds())
	{
		const PlanetFleet::FMachine& Machine = *PlanetFleet::Find(Kind);
		Specs.Add({ Kind, LoadObject<UStaticMesh>(nullptr, Machine.Mesh), Machine.Distance, Machine.bWater, Machine.Depth });
	}
	for (const FCraftSpec& Spec : Specs)
	{
		if (!Spec.Mesh) continue;
		const FVector Site = Shape.FindSiteNear(Home, Spec.Distance, Spec.bWater, Taken, Spec.Depth);
		if (Site.IsZero()) continue;   // no water to float it: a boat on the grass stood on the landing site (T250)
		Taken.Add(Site);
		// A lake lies above the level of the sea.
		const double Afloat = Spec.bWater ? FMath::Max(0.0, Shape.WaterLevel(Site) - FMath::Max(0.0, Shape.Height(Site))) : 0.0;
		APlanetCraft* Craft = GetWorld()->SpawnActor<APlanetCraft>(APlanetCraft::StaticClass(), Place(Site, 200.0 + Afloat), Params);
		if (!Craft) continue;
		Craft->Setup(this, Spec.Kind, Spec.Mesh, 1.f);
		Craft->Park();
		UPlanetVehicleFx::Watch(Craft, this);
		Vehicles.Add(Craft);
	}
}

void AProceduralPlanet::MoveCars(FVector Direction)
{
	if (!Direction.Normalize()) return;
	const FTransform Planet(GetActorQuat(), GetActorLocation());
	const FVector Aside = FVector::CrossProduct(Direction, FMath::Abs(Direction.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal();
	double Offset = 800.0;
	for (FParkedCar& Car : Cars)
	{
		APawn* Pawn = Car.Actor.Get();
		if (Car.World != WorldNumber || (Pawn && Pawn == DrivenVehicle.Get())) continue;
		const FVector At = (Direction * Radius + Aside * Offset).GetSafeNormal();
		const FVector Local = At * (Radius + Shape.Height(At) + 90.0);
		Car.Local = FTransform(FRotationMatrix::MakeFromZX(At, FVector::CrossProduct(Aside, At)).ToQuat(), Local);
		Offset += 800.0;
		if (!Pawn) continue;
		Vehicles.Remove(Pawn);
		Pawn->Destroy();
		Car.Actor = nullptr;
	}
}

void AProceduralPlanet::AddRider(AActor* Actor)
{
	Riders.AddUnique(Actor);
	// Everything that lives on the planet is out in its weather.
	UPlanetExposure::Watch(Actor, this, PlanetWetness::EMatter::Hard);
	UPlanetReentry::Watch(Actor, this);
}

APawn* AProceduralPlanet::SpawnCar(FParkedCar& Car)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform World = Car.Local * FTransform(GetActorQuat(), GetActorLocation());
	APawn* Pawn = GetWorld()->SpawnActor<APawn>(Car.Class, World, Params);
	Car.Actor = Pawn;
	if (Pawn)
	{
		// The car model hangs its bodywork on the chassis: it must never push against it (R90).
		PlanetVehicleFx::QuietBodywork(*Pawn);
		AddRider(Pawn);
		UPlanetVehicleFx::Watch(Pawn, this);
		SetVehicleActive(Pawn, false);
	}
	return Pawn;
}

void AProceduralPlanet::SetVehicleActive(APawn* Vehicle, bool bDriven)
{
	if (bDriven) DrivenVehicle = Vehicle;
	else if (DrivenVehicle == Vehicle) DrivenVehicle = nullptr;
	if (!Vehicle || Vehicle->IsA<APlanetCraft>()) return;
	if (UChaosWheeledVehicleMovementComponent* Move = Vehicle->FindComponentByClass<UChaosWheeledVehicleMovementComponent>())
	{
		// A parked car holds its brake.
		Move->SetThrottleInput(0.f);
		Move->SetHandbrakeInput(!bDriven);
	}
}

void AProceduralPlanet::UpdateVehicles(const FVector& PlayerLocation)
{
	// Terrain collision only exists near the player: distant cars are unloaded and brought back.
	// (Switching the simulation of a wheeled vehicle off crashes the physics scene.)
	const FTransform Planet(GetActorQuat(), GetActorLocation());
	for (FParkedCar& Car : Cars)
	{
		if (Car.World != WorldNumber) continue;   // left on another body
		APawn* Pawn = Car.Actor.Get();
		if (Pawn && Pawn != DrivenVehicle.Get() && FVector::DistSquared(PlayerLocation, Pawn->GetActorLocation()) > FMath::Square(9000.0))
		{
			Car.Local = Pawn->GetActorTransform().GetRelativeTransform(Planet);
			Vehicles.Remove(Pawn);
			Pawn->Destroy();
			Car.Actor = nullptr;
		}
		else if (!Pawn && FVector::DistSquared(PlayerLocation, (Car.Local * Planet).GetLocation()) < FMath::Square(6000.0))
		{
			if (APawn* Spawned = SpawnCar(Car)) Vehicles.Add(Spawned);
		}
		else if (Pawn)
		{
			// Same safety net as the character.
			const double Under = GroundAt(Pawn->GetActorLocation()) - AltitudeAt(Pawn->GetActorLocation());
			if (Under > 150.0)
			{
				Pawn->SetActorLocation(Pawn->GetActorLocation() + UpAt(Pawn->GetActorLocation()) * (Under + 120.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}
}

void AProceduralPlanet::FloatCars(float Dt)
{
	for (FParkedCar& Car : Cars)
	{
		APawn* Pawn = Car.Actor.Get();
		UPrimitiveComponent* Body = Pawn ? Cast<UPrimitiveComponent>(Pawn->GetRootComponent()) : nullptr;
		if (!Body || !Body->IsSimulatingPhysics()) continue;
		const FVector At = Pawn->GetActorLocation(), Up = UpAt(At);
		const double Altitude = AltitudeAt(At);
		// Dry, or in a cave under the water table.
		if (WaterLevelAt(At) + 400.0 < Altitude || Altitude < GroundAt(At) - 150.0) { Car.Soaked = FMath::Max(0.f, Car.Soaked - Dt); continue; }
		const FVector Ahead = Pawn->GetActorForwardVector(), Side = Pawn->GetActorRightVector(), Flow = CurrentAt(At);
		const double Mass = Body->GetMass();
		double Wet = 0.0;
		for (const FVector2D& Corner : { FVector2D(140, 70), FVector2D(140, -70), FVector2D(-140, 70), FVector2D(-140, -70) })
		{
			// The floor, a hand over the ground.
			const FVector Point = At + Ahead * Corner.X + Side * Corner.Y + Pawn->GetActorUpVector() * 25.0;
			const double Depth = SeaHeightAt(Point) - AltitudeAt(Point);
			if (Depth <= 0.0) continue;
			const double Share = FMath::Min(1.0, Depth / 80.0);
			Wet += 0.25 * Share;
			const FVector Slip = Flow - Body->GetPhysicsLinearVelocityAtPoint(Point);
			const double Rise = Slip | Up;
			// Water pushes a flank harder than it holds a hull back; it brakes the bobbing most.
			Body->AddForceAtLocation(Mass * 0.25 * (Up * (980.0 * PlanetSurge::Lift(Depth, Car.Soaked) + 2.5 * Share * Rise)
				+ ((Slip - Up * Rise) * (1.4 * Share)).GetClampedToMaxSize(1200.0)), Point);
		}
		if (Wet > 0.05) Body->WakeAllRigidBodies();
		Car.Soaked = Wet > 0.3 ? Car.Soaked + Dt : FMath::Max(0.f, Car.Soaked - Dt);
	}
}

void AProceduralPlanet::Request(const FPlanetKey& Key)
{
	FChunk& Chunk = Chunks.FindOrAdd(Key);
	Chunk.LastUsed = Frame;
	if (!Chunk.bBuilt && !Chunk.Pending.IsValid() && InFlight < BuildSlots)
	{
		++InFlight;
		Chunk.Pending = Async(EAsyncExecution::ThreadPool, [S = Shape, Key, Places = Atlas]() { return BuildChunk(S, Key, Places.Get()); });
	}
}

FVector2D AProceduralPlanet::GroundOf(const FPlanetKey& Key)
{
	if (const FVector2D* Known = TileGround.Find(Key)) return *Known;
	// Nine samples: the corners, the middles and the centre. Cheap, and exact for the small squares that matter.
	double Low = TNumericLimits<double>::Max(), High = -Low;
	for (int32 j = 0; j < 3; ++j)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const double H = Shape.Height(KeyDir(Key, i * 0.5, j * 0.5));
			Low = FMath::Min(Low, H);
			High = FMath::Max(High, H);
		}
	}
	// A bounded cache: squares come and go as the viewer moves.
	if (TileGround.Num() > 50000) TileGround.Empty();
	return TileGround.Add(Key, FVector2D(Low, High));
}

FPlanetCover::EWant AProceduralPlanet::Want(const FPlanetKey& Key, const FVector& LocalView, FPlanetCover::ENow Now)
{
	const double Size = KeySize(Key, Shape.Radius);
	// Nothing is generated or shown beyond the horizon, mountains included.
	const double ViewHeight = LocalView.Size() - Shape.Radius;
	const double Edge = Now == FPlanetCover::ENow::Absent ? 0.75 : 1.0;
	if (PlanetDetail::IsBelowHorizon(KeyDir(Key, 0.5, 0.5), Size * Edge / Shape.Radius, LocalView.GetSafeNormal(),
		ViewHeight, Shape.MountainHeight, Shape.Radius))
	{
		++HorizonCulled;
		return FPlanetCover::EWant::Nothing;
	}

	// At the true height of the square: standing on a summit, the ground under the feet is at hand.
	if (Key.Level >= FinestLevel) return FPlanetCover::EWant::Whole;
	// A square gives way to finer ones, or takes their place, only when both look alike (FPlanetBlend).
	const bool bNear = AwayFrom(Key, LocalView) < 1.0;
	if (Now == FPlanetCover::ENow::Finer) return bNear || !Blend.MayMerge(Key) ? FPlanetCover::EWant::Split : FPlanetCover::EWant::Whole;
	return bNear && (Now == FPlanetCover::ENow::Absent || Blend.MaySplit(Key)) ? FPlanetCover::EWant::Split : FPlanetCover::EWant::Whole;
}

double AProceduralPlanet::AwayFrom(const FPlanetKey& Key, const FVector& LocalView)
{
	const double Size = KeySize(Key, Shape.Radius);
	const FVector2D Ground = GroundOf(Key);
	const FVector Middle = KeyDir(Key, 0.5, 0.5);
	double Distance = PlanetDetail::TileDistance(LocalView, Middle, Shape.Radius, Ground.X, Ground.Y, Size);
	// The ground the viewer is heading for is refined before he gets there.
	if (!AheadView.IsZero()) Distance = FMath::Min(Distance, PlanetDetail::TileDistance(AheadView, Middle, Shape.Radius, Ground.X, Ground.Y, Size));
	return Distance / (Size * SplitDistance * Governor.Factor);
}


static bool CVarJournalOn() { return CVarJournal.GetValueOnGameThread() != 0; }

void AProceduralPlanet::Note(const TCHAR* What, const FPlanetKey& Key)
{
	if (CVarJournal.GetValueOnGameThread() == 0) return;
	const FVector At = KeyDir(Key, 0.5, 0.5) * (Shape.Radius + GroundOf(Key).X);
	Journal.Add(FString::Printf(TEXT("%d,%s,%d,%d,%d,%d,%.0f,%.0f,%.0f,%.0f"), int32(Frame), What, Key.Face, Key.Level, Key.X, Key.Y, At.X, At.Y, At.Z, KeySize(Key, Shape.Radius)));
}

void AProceduralPlanet::KeepJournal()
{
	if (Journal.Num() == 0 || CVarJournal.GetValueOnGameThread() != 0) return;
	Journal.Insert(TEXT("frame,what,face,level,x,y,px,py,pz,size"), 0);
	FFileHelper::SaveStringArrayToFile(Journal, *(FPaths::ProjectSavedDir() / TEXT("journal.csv")));
	Journal.Reset();
}

void AProceduralPlanet::UpdateTerrain(const FVector& LocalView)
{
	KeepJournal();
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.Terrain);
	int32 Uploads = 0;
	for (auto& Pair : Chunks)
	{
		FChunk& Chunk = Pair.Value;
		if (Uploads < UploadSlots && Chunk.Pending.IsValid() && Chunk.Pending.IsReady())
		{
			Upload(Pair.Key, Chunk, Chunk.Pending.Get());
			Chunk.Pending.Reset();
			--InFlight;
			++Uploads;
		}
	}

	TArray<FPlanetKey> Visible;
	HorizonCulled = 0;
	// The star and the giants are clouds all the way down: their globe is all there is to see.
	if (!PlanetSystem::HasGround(Shape.Nature)) return;
	TArray<FPlanetKey> Drawn;
	for (const auto& Pair : Chunks)
	{
		if (Pair.Value.bVisible) Drawn.Add(Pair.Key);
	}
	auto Wanted = [this, &LocalView](const FPlanetKey& Key, FPlanetCover::ENow Now) { return Want(Key, LocalView, Now); };
	auto Ready = [this](const FPlanetKey& Key)
	{
		Request(Key);
		return Chunks[Key].bBuilt;
	};
	FPlanetCover Cover(Wanted, Ready, Drawn);
	bool bAll = true;
	const int32 Count = 1 << RootLevel;
	for (int32 Face = 0; Face < 6; ++Face)
	{
		for (int32 y = 0; y < Count; ++y)
		{
			for (int32 x = 0; x < Count; ++x)
			{
				bAll &= Cover.Resolve({ uint8(Face), uint8(RootLevel), x, y }, Visible);
			}
		}
	}
	// Once the ground is there, a square still to come on the horizon does not call the far globe back for a frame.
	bCovered = bAll || (bCovered && Visible.Num() > 0);

	Blend.Update(Drawn, Visible, [this, &LocalView](const FPlanetKey& Key) { return AwayFrom(Key, LocalView); }, bStandsStill || !GetWorld() ? 1.0e3 : GetWorld()->GetDeltaSeconds());
	const TSet<FPlanetKey> Shown(Visible);
	TArray<FPlanetKey> Dead;
	for (auto& Pair : Chunks)
	{
		FChunk& Chunk = Pair.Value;
		const bool bShow = Shown.Contains(Pair.Key);
		UPlanetGroundMesh* Mesh = Chunk.Mesh.Get();
		if (Mesh && bShow && Chunk.bVisible) Mesh->SetBlend(float(Blend.Of(Pair.Key)));
		if (Mesh && bShow != Chunk.bVisible)
		{
			if (bShow) Mesh->SetBlend(float(Blend.Of(Pair.Key)));
			Mesh->SetVisibility(bShow);
			Mesh->SetCollisionEnabled(bShow && Pair.Key.Level >= FinestLevel - 1 ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			Chunk.bVisible = bShow;
			Note(bShow ? TEXT("show") : TEXT("hide"), Pair.Key);
		}
		if (bShow) Chunk.LastUsed = Frame;
		else if (Pair.Key.Level > RootLevel && !Chunk.Pending.IsValid() && Frame - Chunk.LastUsed > 180)
		{
			Dead.Add(Pair.Key);
		}
	}
	for (const FPlanetKey& Key : Dead)
	{
		if (UPlanetGroundMesh* M = Chunks[Key].Mesh.Get()) M->DestroyComponent();
		Chunks.Remove(Key);
	}
}

void AProceduralPlanet::Upload(const FPlanetKey& Key, FChunk& Chunk, const TSharedPtr<FPlanetChunkData>& Shared)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.UploadSquare);
	FScopedDurationTimer Timer(UploadSeconds);
	const FPlanetChunkData& Data = *Shared;
	const bool bCollide = Key.Level >= FinestLevel - 1;
	UPlanetGroundMesh* Mesh = NewObject<UPlanetGroundMesh>(this, NAME_None, RF_Transient);
	// Where the ground is solid, only its picture goes from one fineness to the next, 150 m away at least.
	if (Key.Level > RootLevel)
	{
		Mesh->Before = Data.Before;
		Mesh->SeaBefore[0] = Data.Water.SeaBefore;
		Mesh->SeaBefore[1] = Data.WaterSkirt.SeaBefore;
	}
	// The blend moves the picture by a few pixels: drawing the cached shadows again for it would cost more than it shows.
	Mesh->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->bUseAsyncCooking = true;
	Mesh->SetupAttachment(GetRootComponent());
	Mesh->SetRelativeLocation(Data.Center);
	Mesh->SetRelativeRotation(FQuat::Identity);
	// Materials texture in planet space: local position plus this offset.
	Mesh->SetCustomPrimitiveDataVector3(0, Data.Center);
	// The ground material reads the radius (altitude, strata) and a small texture offset that keeps 32-bit digits.
	Mesh->SetCustomPrimitiveDataFloat(3, float(Shape.Radius));
	Mesh->SetCustomPrimitiveDataVector3(4, PlanetDetail::TextureOffset(Data.Center));
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetGenerateOverlapEvents(false);   // nothing listens, and each recentring asked the question for every square
	Mesh->SetVisibility(false);
	Mesh->RegisterComponent();

	Mesh->CreateMeshSection_LinearColor(0, Data.Land.Vertices, Data.Land.Triangles, Data.Land.Normals,
		TArray<FVector2D>(), Data.Land.TintRG, Data.Land.TintB, TArray<FVector2D>(), Data.Land.Colors, TArray<FProcMeshTangent>(), bCollide, false);
	Mesh->SetMaterial(0, GroundMaterial());
	if (Data.Water.Vertices.Num() > 0)
	{
		// The slope of the bed rides in two texture coordinates, the size of the rollers in a third; their period with the square.
		Mesh->CreateMeshSection_LinearColor(1, Data.Water.Vertices, Data.Water.Triangles, Data.Water.Normals,
			Data.Water.TintRG, Data.Water.TintB, Data.Water.Surf, Data.Water.Crest, Data.Water.Colors, TArray<FProcMeshTangent>(), false, false);
		Mesh->SetCustomPrimitiveDataFloat(7, Data.SurfHs);
		Chunk.RollerHs = Data.SurfHs;
		Chunk.RollerPeriod = Data.SurfPeriod;
		Mesh->SetCustomPrimitiveDataFloat(8, Data.SurfPeriod);
		Mesh->SetMaterial(1, OceanMaterial);
		// The swell lifts the vertices out of the bounds of a small square: it was gone from the bottom of the view on a high crest.
		Mesh->SetBoundsScale(1.f + float(PlanetWaves::MaxHeight / FMath::Max(16.0 * FVector::Dist(Data.Water.Vertices[0], Data.Water.Vertices[1]), 1500.0)));
		const FPlanetSection& Skirt = Data.WaterSkirt;
		Mesh->CreateMeshSection_LinearColor(2, Skirt.Vertices, Skirt.Triangles, Skirt.Normals,
			Skirt.TintRG, Skirt.TintB, Skirt.Surf, Skirt.Crest, Skirt.Colors, TArray<FProcMeshTangent>(), false, false);
		Mesh->SetMaterial(2, OceanMaterial);
		Chunk.bLow = Data.bLow;
		Mesh->SetMeshSectionVisible(1, bFlood || !Chunk.bLow);
		Mesh->SetMeshSectionVisible(2, !bEyeUnderSea && (bFlood || !Chunk.bLow));
	}
	Chunk.Mesh = Mesh;
	Chunk.bBuilt = true;
	Chunk.bVisible = false;
}

void AProceduralPlanet::BuildNow(const FVector& Dir)
{
	const double Began = FPlatformTime::Seconds();
	if (!bInitialised) Initialise();

	LayWater(true);
	const double Laid = FPlatformTime::Seconds();
	double Waited = 0.0;
	int32 Passes = 0;
	UploadSeconds = 0.0;
	// The game stands still meanwhile: every core at work, nothing spread over frames.
	TGuardValue<int32> Slots(BuildSlots, 512), Room(UploadSlots, 512);
	TGuardValue<bool> Still(bStandsStill, true);
	const FVector View = Dir * (Shape.Radius + Shape.Height(Dir) + 200.0);
	for (int32 Pass = 0; Pass < 256; ++Pass)
	{
		++Frame;
		++Passes;
		UpdateTerrain(View);
		const double Asked = FPlatformTime::Seconds();
		bool bWaiting = false;
		for (auto& Pair : Chunks)
		{
			if (Pair.Value.Pending.IsValid())
			{
				Pair.Value.Pending.Wait();
				bWaiting = true;
			}
		}
		Waited += FPlatformTime::Seconds() - Asked;
		if (!bWaiting) break;
	}
	const double Ended = FPlatformTime::Seconds();
	UE_LOG(LogTemp, Log, TEXT("BuildNow: %d squares alive, %d shown, %.2f s (water %.2f, %d passes: waiting %.2f, uploading %.2f, choosing %.2f)"), Chunks.Num(), GetVisibleTileCount(),
		Ended - Began, Laid - Began, Passes, Waited, UploadSeconds, Ended - Laid - Waited - UploadSeconds);
}

void AProceduralPlanet::DestroyCell(FCell& Cell)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.DestroyCell);
	if (Cell.Pending.IsValid()) Cell.Pending.Wait();
	for (auto& C : Cell.Components)
	{
		if (C.IsValid()) C->DestroyComponent();
	}
	Cell.Components.Empty();
}

bool AProceduralPlanet::SetCellSolid(FCell& Cell, bool bSolid, double Deadline)
{
	if (Cell.bSolid == bSolid && !Cell.bPartly) return true;
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.CellSolid);
	const ECollisionEnabled::Type Wanted = bSolid ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
	for (auto& C : Cell.Components)
	{
		if (!C.IsValid() || C->GetCollisionEnabled() == Wanted || !C->ComponentHasTag(TEXT("Solid"))) continue;
		if (FPlatformTime::Seconds() > Deadline) return false;   // the rest next frame
		Cell.bPartly = true;
		C->SetCollisionEnabled(Wanted);
	}
	Cell.bSolid = bSolid;
	Cell.bPartly = false;
	return true;
}

FVector AProceduralPlanet::GetFrameWork() const
{
	return FVector(FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
}

void AProceduralPlanet::UpdateScatter(const FVector& LocalView)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.Scatter);
	const double Altitude = LocalView.Size() - Shape.Radius;
	const FVector ViewDir = LocalView.GetSafeNormal();
	const double Ground = FMath::Max(0.0, Shape.Height(ViewDir));
	const FVector Anchor = ViewDir * (Shape.Radius + Ground);
	// The plants of the ground ahead are made before the viewer comes over it, like the squares (AheadView): from a plane
	// they were asked for only 700 m ahead, came a second late and sprang out of the ground by whole squares of wood.
	const bool bAhead = !AheadView.IsZero();
	const FVector AheadDir = bAhead ? AheadView.GetSafeNormal() : ViewDir;
	const FVector AheadAnchor = AheadDir * (Shape.Radius + FMath::Max(0.0, Shape.Height(AheadDir)));

	TSet<FPlanetKey> Wanted;
	TArray<TPair<double, FPlanetKey>> Ordered;
	// On a bigger planet the cells go deeper, to keep their size in metres.
	const int32 Shift = PlanetDetail::ScatterShift(Shape.Radius);
	for (int32 Tier = 0; Tier < TierCount && Species.Num() > 0; ++Tier)
	{
		// The far trees have their own radius and are kept out of the plant budget (Crowd).
		const bool bFarTier = Tier == FarTreeTier;
		if (bFarTier ? FarTreeShare <= 0.f : !TierRadius.IsValidIndex(Tier)) continue;
		// Plants that stop a few hundred metres away read as a bald land (B9): slow frames may only trim them,
		// the terrain gives way instead. Too many plants still shrink the near tiers (Crowd).
		const double Trim = FMath::Max(Governor.Factor, 0.8);
		const double Range = bFarTier ? FarTreeRadius * Trim : TierRadius[Tier] * Trim * Governor.Crowd;
		// What already stands stays a little longer than what is asked to come: the range moves with the number of plants and the
		// height of the ground under a plane, and whole woods came and went with them.
		constexpr double Hold = 1.25;
		// A fast plane over valleys and ridges went above and below the range by the second: the whole tier came back at once,
		// 500 m under it, by squares of wood. Built higher up, the plants wait unseen behind their own cull distance.
		const double Ceiling = bAhead ? 2.5 : 1.0;
		if (Altitude - Ground > Range * Hold * Ceiling) continue;
		const bool bHigh = Altitude - Ground > Range * Ceiling;

		// Walk the quadtree, keeping only squares within range of the ground below the viewer.
		TArray<FPlanetKey> Stack;
		for (int32 Face = 0; Face < 6; ++Face) Stack.Add({ uint8(Face), 0, 0, 0 });
		while (Stack.Num() > 0)
		{
			const FPlanetKey Key = Stack.Pop(EAllowShrinking::No);
			const double Size = KeySize(Key, Shape.Radius);
			const FVector Middle = KeyDir(Key, 0.5, 0.5) * (Shape.Radius + Ground);
			// From the whole way between here and there: two rings around the two ends left a gap where the woods came and went.
			const double Distance = bAhead ? FVector::Dist(FMath::ClosestPointOnSegment(Middle, Anchor, AheadAnchor), Middle) : FVector::Dist(Anchor, Middle);
			const double Reach = Key.Level == 0 ? Shape.Radius * 1.2 : Size * 0.75;
			if (Distance - Reach > Range * Hold) continue;
			if (Key.Level < TierLevel[Tier] + Shift)
			{
				for (int32 i = 0; i < 4; ++i) Stack.Add(Key.Child(i));
			}
			else
			{
				const bool bStands = Cells.Contains(Key);
				if (!bStands && (bHigh || Distance - Reach > Range)) continue;
				bool bAlready = false;
				Wanted.Add(Key, &bAlready);
				// Made in the order the viewer comes to them: by the whole way ahead, all of the path ranked alike, and the woods
				// 1 km ahead waited behind those beside the plane until they sprang up 500 m in front of it.
				if (!bAlready && !bStands) Ordered.Emplace(FVector::Dist(Anchor, Middle), Key);
			}
		}
	}

	Ordered.Sort([](const TPair<double, FPlanetKey>& A, const TPair<double, FPlanetKey>& B) { return A.Key < B.Key; });
	int32 Busy = 0;
	for (auto& Pair : Cells)
	{
		if (Pair.Value.Pending.IsValid()) ++Busy;
	}
	for (const auto& Item : Ordered)
	{
		if (Busy++ >= (bAhead ? 32 : 8)) break;
		FCell& Cell = Cells.Add(Item.Value);
		Cell.Pending = Async(EAsyncExecution::ThreadPool, [S = Shape, Key = Item.Value, Sp = Species, Far = double(FarTreeShare), Places = Atlas]() { return BuildCell(S, Key, Sp, Far, Places.Get()); });
	}

	int32 Uploads = 0;
	TArray<FPlanetKey> Dead;
	for (auto& Pair : Cells)
	{
		FCell& Cell = Pair.Value;
		if (!Wanted.Contains(Pair.Key))
		{
			if (!Cell.Pending.IsValid() || Cell.Pending.IsReady()) Dead.Add(Pair.Key);
		}
		else if (Uploads < (bAhead ? 8 : 3) && Cell.Pending.IsValid() && Cell.Pending.IsReady())
		{
			UploadCell(Cell, *Cell.Pending.Get());
			Cell.Pending.Reset();
			Cell.bBuilt = true;
			++Uploads;
			Note(TEXT("plants"), Pair.Key);
		}
	}
	for (const FPlanetKey& Key : Dead)
	{
		if (Cells[Key].bBuilt) Note(TEXT("bare"), Key);
		DestroyCell(Cells[Key]);
		Cells.Remove(Key);
	}

	// Trunks and rocks are solid near the viewer only. Every one of them is a physics body to create: from a plane this
	// took up to 185 ms in one frame, so nothing is solid below someone high above the trees, and the work is
	// spread over the frames, nearest first.
	TArray<TPair<double, FPlanetKey>> ToChange;
	const bool bLow = Altitude - Ground < SolidHeight;
	for (auto& Pair : Cells)
	{
		if (!Pair.Value.bBuilt) continue;
		const double Away = FVector::Dist(Pair.Value.Center, Anchor);
		const bool bSolid = bLow && Away < 6000.0 + KeySize(Pair.Key, Shape.Radius);
		// What must become solid goes first; what no longer needs to be can wait.
		if (bSolid != Pair.Value.bSolid || Pair.Value.bPartly) ToChange.Emplace(bSolid ? Away : 1.0e9 + Away, Pair.Key);
	}
	ToChange.Sort([](const TPair<double, FPlanetKey>& A, const TPair<double, FPlanetKey>& B) { return A.Key < B.Key; });
	const double Deadline = FPlatformTime::Seconds() + 0.0015;
	for (const auto& Item : ToChange)
	{
		if (!SetCellSolid(Cells[Item.Value], Item.Key < 1.0e9, Deadline)) break;
	}
}

UMaterialInterface* AProceduralPlanet::GroundMaterial()
{
	// A world without life has its own dust, its own rock, and lava only if it is a burning one (T267).
	using PlanetSystem::EKind;
	if (!Shape.IsDry()) return TerrainMaterial;
	const EKind Nature = Shape.Nature;
	const TCHAR* Name = Nature == EKind::Volcanic ? TEXT("MI_Terrain_Volcano")
		: Nature == EKind::Desert || Nature == EKind::Ice || Nature == EKind::Dense ? TEXT("MI_Terrain_Dry") : TEXT("MI_Terrain_Moon");
	TObjectPtr<UMaterialInterface>& Ground = BareGrounds.FindOrAdd(Name);
	if (!Ground) Ground = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/ProceduralPlanet/Explorer/%s.%s"), Name, Name));
	return Ground ? Ground.Get() : TerrainMaterial.Get();
}

UMaterialInterface* AProceduralPlanet::BarrenRock()
{
	// Nothing lives there: no moss on the stones, and the colour of the ground they broke from.
	if (!Shape.IsDry()) return nullptr;
	if (!BareRock)
	{
		UMaterialInterface* Stone = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetStone.M_PlanetStone"));
		if (!Stone) return nullptr;
		BareRock = UMaterialInstanceDynamic::Create(Stone, this);
	}
	FLinearColor Tint = Shape.Tint(EPlanetBiome::Rock, FVector(0.6, 0.0, 0.8));
	if (Shape.Nature == PlanetSystem::EKind::Ice) Tint = FLinearColor(0.42f, 0.50f, 0.58f);
	BareRock->SetVectorParameterValue(TEXT("Tint"), Tint);
	return BareRock;
}

void AProceduralPlanet::DressWoods(const FVector& View)
{
	bUnderCrowns = PlanetQuality::IsUnderCrowns(bUnderCrowns, AltitudeAt(View) - FMath::Max(GroundAt(View), WaterLevelAt(View)));
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(View);
	if (const double Now = GetWorld()->GetTimeSeconds(); Now - AmongTreesAt > 0.5)
	{
		// In at 25 m from the edge, out at 5 m: walking along it swaps nothing.
		AmongTreesAt = Now;
		bAmongTrees = bUnderCrowns && PlanetDetail::IsDeepInWoods(Shape, Local.GetSafeNormal(), bAmongTrees ? 500.0 : 2500.0);
	}
	// The nearest square first; each plant whose look changes is sent to the card again, so one square a frame.
	FCell* Next = nullptr;
	double Nearest = UE_BIG_NUMBER;
	for (TPair<FPlanetKey, FCell>& Pair : Cells)
	{
		FCell& Cell = Pair.Value;
		if (!Cell.bBuilt || Cell.bWhole == IsDrawnWhole(Cell.bDeep, Cell.bEdge)) continue;
		const double Far = FVector::DistSquared(Cell.Center, Local);
		if (Far >= Nearest) continue;
		Nearest = Far;
		Next = &Cell;
	}
	if (!Next) return;
	Next->bWhole = !Next->bWhole;
	for (const TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>& Part : Next->Components)
	{
		UHierarchicalInstancedStaticMeshComponent* C = Part.Get();
		if (!C || !C->GetStaticMesh()) continue;
		const FString Name = C->GetStaticMesh()->GetName();
		const float Reach = PlanetQuality::WholeLeaves(Next->bWhole, Name.Contains(TEXT("Pine")) || Name.Contains(TEXT("Spruce")));
		if (C->NanitePixelProgrammableDistance == Reach) continue;
		C->NanitePixelProgrammableDistance = Reach;
		C->MarkRenderStateDirty();
	}
}

void AProceduralPlanet::UploadCell(FCell& Cell, const FPlanetScatterData& Data)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Planet.UploadCell);
	Cell.Center = Data.Center;
	Cell.bFar = Data.bFar;
	Cell.bDeep = Data.bDeep;
	Cell.bEdge = Data.bEdge;
	Cell.bWhole = IsDrawnWhole(Cell.bDeep, Cell.bEdge);
	for (int32 k = 0; k < Data.Instances.Num() && k < Species.Num(); ++k)
	{
		if (Data.Instances[k].Num() == 0) continue;
		const FPlanetSpecies& Sp = Species[k];
		const int32 Tier = Data.bFar ? FarTreeTier : Sp.Tier;
		UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Sp.Mesh);
		if (Sp.Material) C->SetMaterial(0, Sp.Material);
		if (UMaterialInterface* Bare = Sp.bMineral ? BarrenRock() : nullptr)
		{
			for (int32 m = 0; m < C->GetNumMaterials(); ++m) C->SetMaterial(m, Bare);
		}
		C->SetupAttachment(GetRootComponent());
		C->SetRelativeLocation(Data.Center);
		C->SetCollisionProfileName(Sp.bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
		C->ComponentTags.Add(Sp.bCollision ? TEXT("Solid") : TEXT("Soft"));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		if (IsGrassTier(Sp.Tier)) C->SetCastShadow(false);
		if (Sp.Tier == CarpetTier || Sp.Tier == FarGrassTier)
		{
			// Thousands of blades: keep them out of the lighting structures.
			C->SetVisibleInRayTracing(false);
			C->bAffectDynamicIndirectLighting = false;
			C->bAffectDistanceFieldLighting = false;
		}

		C->NanitePixelProgrammableDistance = PlanetQuality::WholeLeaves(Cell.bWhole, Sp.Mesh->GetName().Contains(TEXT("Pine")) || Sp.Mesh->GetName().Contains(TEXT("Spruce")));
		// Wind sways only the near plants: still ones keep their cached virtual shadow.
		C->SetWorldPositionOffsetDisableDistance(int32(PlanetQuality::WindReach(Sp.Tier == TreeTier)));
		// The sway must not redraw the cached shadow maps every frame: the shadows of the foliage hold still.
		C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
		SetPlantDistance(*C, Tier);
		// Above 1.5, all of it lies under the sea: no snow settles there.
		const bool bSunk = !Data.bFar && !Data.Instances[k].ContainsByPredicate([&](const FTransform& T) { return (Data.Center + T.GetLocation()).SizeSquared() > FMath::Square(Shape.Radius - 60.0); });
		C->SetDefaultCustomPrimitiveDataFloat(8, bSunk ? 2.f : Data.Water); // read by build_wetness.py
		C->RegisterComponent();
		if (Sp.bCollision && (Felled.Num() || Burst.Num()))
		{
			TArray<FTransform> Standing = Data.Instances[k];
			HideFelled(Data.Center, Standing);
			C->AddInstances(Standing, false, false);
		}
		else C->AddInstances(Data.Instances[k], false, false);
		Cell.Components.Add(C);
		const bool bRock = Sp.Mesh && (Sp.Mesh->GetName().Contains(TEXT("Rock")) ||
			Sp.Mesh->GetName() == TEXT("S_Cliff_Slab_01_Desert"));
		const bool bDead = PlanetWood::IsDeadWood(Sp.Mesh->GetName());
		const bool bTree = Sp.Tier == TreeTier && !bRock && !Sp.bMineral && !bDead;
		// A stump is no grass: it used to be flattened with the plants.
		Cell.Tiers.Add(uint8(Tier));
		Cell.Kinds.Add(bTree ? 1 : Data.bFar || bDead || Sp.Tier == TreeTier && !bRock ? 2 : bRock ? 3 : 0);
	}
}

namespace
{
	/** Instances whose pivot lies within Reach of World. The component's own sphere query missed most of them
	 *  (cluster tree built later, 2026-12-19), so every pivot is checked, in the component's space. */
	TArray<int32> InstancesNear(const UInstancedStaticMeshComponent& C, const FVector& World, double Reach)
	{
		TArray<int32> Found;
		const FVector P = C.GetComponentTransform().InverseTransformPosition(World);
		const double Reach2 = Reach * Reach;
		FTransform T;
		for (int32 Index = 0; Index < C.GetInstanceCount(); ++Index)
		{
			C.GetInstanceTransform(Index, T, false);
			if (FVector::DistSquared(T.GetLocation(), P) <= Reach2) Found.Add(Index);
		}
		return Found;
	}
}

void AProceduralPlanet::BreakRock(UHierarchicalInstancedStaticMeshComponent& C, int32 Index, const FTransform& World, const FVector& Velocity)
{
	UStaticMesh* Mesh = C.GetStaticMesh();
	if (!Mesh) return;
	const FVector Up = (World.GetLocation() - GetActorLocation()).GetSafeNormal();
	// The whole rock goes: shrunk to nothing under its own place (indices of the other rocks stay put).
	FTransform Gone = World;
	Gone.SetScale3D(FVector(0.001));
	Gone.AddToTranslation(-Up * 500.0);
	C.UpdateInstanceTransform(Index, Gone, true, false, true);

	// Replace only matching meshes. The cook includes /Game/ProceduralPlanet/Explorer.
	const bool bCliff = Mesh->GetName() == TEXT("S_Cliff_Slab_01_Desert");
	if (bCliff || Mesh->GetName() == TEXT("SM_BF_RockLarge_A"))
	{
		UGeometryCollection* Asset = LoadObject<UGeometryCollection>(nullptr, bCliff
			? TEXT("/Game/ProceduralPlanet/Explorer/GC_PlanetCliff.GC_PlanetCliff")
			: TEXT("/Game/ProceduralPlanet/Explorer/GC_PlanetRock.GC_PlanetRock"));
		if (Asset)
		{
			// A planted slab is partially buried. Start its loose pieces above the
			// one-sided terrain or the submerged pieces will fall through it.
			FTransform Release = World;
			if (bCliff)
			{
				const FBox Box = Mesh->GetBoundingBox();
				double Lift = 0.0;
				for (int32 Corner = 0; Corner < 8; ++Corner)
				{
					const FVector P = Release.TransformPosition(FVector(
						Corner & 1 ? Box.Max.X : Box.Min.X, Corner & 2 ? Box.Max.Y : Box.Min.Y,
						Corner & 4 ? Box.Max.Z : Box.Min.Z));
					Lift = FMath::Max(Lift, double(GroundAt(P) - AltitudeAt(P)) + 5.0);
				}
				Release.AddToTranslation(Up * Lift);
			}
			AGeometryCollectionActor* Debris = GetWorld()->SpawnActorDeferred<AGeometryCollectionActor>(
				AGeometryCollectionActor::StaticClass(), Release, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Debris)
			{
				UGeometryCollectionComponent* Parts = Debris->GetGeometryCollectionComponent();
				Parts->SetRestCollection(Asset);
				Parts->EnableClustering = false;
				Parts->InitialVelocityType = EInitialVelocityTypeEnum::Chaos_Initial_Velocity_User_Defined;
				Parts->InitialLinearVelocity = Velocity * 0.18 + Up * 160.0;
				Parts->InitialAngularVelocity = FVector::CrossProduct(Up, Velocity.GetSafeNormal()) * 1.8;
				Debris->FinishSpawning(Release);
				// Large, flat pieces can overlap the ground and the chassis at fracture.
				if (bCliff)
				{
					Parts->SetLinearDamping(3.f);
					Parts->SetAngularDamping(4.f);
				}
				Debris->SetLifeSpan(40.f);
				AddRider(Debris);
				++BrokenCount;
				LastBreak = GetActorTransform().InverseTransformPositionNoScale(World.GetLocation());
				return;
			}
		}
	}

	// Other rock meshes still use small rigid bodies.
	const FBoxSphereBounds Bounds = Mesh->GetBounds();
	const double Size = Bounds.SphereRadius * World.GetScale3D().GetMax();
	const int32 Count = PlanetDetail::FragmentCount(2.0 * Size);
	const FVector PieceScale = World.GetScale3D() * 0.4;
	FRandomStream Rng(PlanetRandom::Numbered(Index, int32(Size)));
	for (int32 k = 0; k < Count; ++k)
	{
		AActor* Shard = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
		if (!Shard) continue;
		USphereComponent* Body = NewObject<USphereComponent>(Shard, TEXT("Body"));
		Shard->SetRootComponent(Body);
		Body->SetSphereRadius(float(Size * 0.32));
		Body->SetCollisionProfileName(TEXT("PhysicsActor"));
		Body->RegisterComponent();
		UStaticMeshComponent* Look = NewObject<UStaticMeshComponent>(Shard, TEXT("Look"));
		Look->SetStaticMesh(Mesh);
		Look->SetupAttachment(Body);
		Look->SetRelativeScale3D(PieceScale);
		Look->SetRelativeLocation(-Bounds.Origin * PieceScale);
		Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Look->RegisterComponent();
		const FVector Out = Rng.GetUnitVector();
		const FQuat Spin = FQuat(Rng.GetUnitVector(), Rng.FRand() * PI) * World.GetRotation();
		Body->SetWorldLocationAndRotation(World.GetLocation() + Up * Size * 0.5 + Out * Size * 0.45, Spin, false, nullptr, ETeleportType::TeleportPhysics);
		// Des eclats qui roulent sans frein finissent a 70 m : on les freine pour qu'ils restent en tas.
		Body->SetLinearDamping(0.8f);
		Body->SetAngularDamping(3.0f);
		Body->SetSimulatePhysics(true);
		Body->SetPhysicsLinearVelocity(Velocity * 0.25 + Up * 200.0 + Out * 150.0);
		Shard->SetLifeSpan(40.f);
		AddRider(Shard);
	}
	++BrokenCount;
	LastBreak = GetActorTransform().InverseTransformPositionNoScale(World.GetLocation());
}

void AProceduralPlanet::UpdateDamage(float DeltaSeconds)
{
	using namespace PlanetDetail;
	for (const TWeakObjectPtr<APawn>& Weak : Vehicles)
	{
		const APawn* Vehicle = Weak.Get();
		if (!Vehicle) continue;
		const FVector Velocity = Vehicle->GetVelocity();
		const double Speed = Velocity.Size();
		if (!Mows(Speed)) continue;
		const FVector World = Vehicle->GetActorLocation();
		const double Reach = FMath::Clamp(double(Vehicle->GetSimpleCollisionRadius()) * 0.7, 150.0, 500.0);
		// Only on the ground: a plane passing low does not mow the meadow.
		if (AltitudeAt(World) - FMath::Max(GroundAt(World), WaterLevelAt(World)) > Reach + 200.0) continue;
		const FVector Local = GetActorTransform().InverseTransformPositionNoScale(World);
		const FVector Heading = Velocity.GetSafeNormal();
		// Rocks are looked for a fifth of a second ahead: a boulder stops the car the frame it is touched.
		const FVector Ahead = World + Heading * (Reach + Speed * 0.2);
		const FVector Up = (World - GetActorLocation()).GetSafeNormal();
		for (TPair<FPlanetKey, FCell>& Pair : Cells)
		{
			FCell& Cell = Pair.Value;
			if (!Cell.bBuilt || Cell.bFar) continue;
			if (FVector::Dist(Cell.Center, Local) > KeySize(Pair.Key, Shape.Radius) + Reach) continue;
			for (int32 i = 0; i < Cell.Components.Num() && i < Cell.Kinds.Num(); ++i)
			{
				UHierarchicalInstancedStaticMeshComponent* C = Cell.Components[i].Get();
				if (!C || Cell.Kinds[i] == 1 || Cell.Kinds[i] == 2) continue;
				if (FVector::Dist(C->Bounds.Origin, World) > C->Bounds.SphereRadius + Reach * 2.0) continue;
				if (Cell.Kinds[i] == 0)
				{
					for (int32 Index : InstancesNear(*C, World, Reach))
					{
						FTransform T;
						C->GetInstanceTransform(Index, T, false);
						if (IsCrushed(T.GetScale3D())) continue;
						T.SetScale3D(Crushed(T.GetScale3D()));
						C->UpdateInstanceTransform(Index, T, false, false, true);
						++CrushedCount;
					}
				}
				else if (Cell.Kinds[i] == 3)
				{
					if (!Fells(Speed)) continue;
					const UStaticMesh* Mesh = C->GetStaticMesh();
					for (int32 Index : InstancesNear(*C, Ahead, Reach * 1.5))
					{
						FTransform T;
						C->GetInstanceTransform(Index, T, true);
						const double Across = Mesh ? 2.0 * Mesh->GetBounds().SphereRadius * T.GetScale3D().GetMax() : 0.0;
						const bool bSlab = Mesh && Mesh->GetName() == TEXT("S_Cliff_Slab_01_Desert");
						if (T.GetScale3D().GetMax() < 0.01 || (bSlab ? Speed < 1500.0 || Across > 1200.0 : !Breaks(Speed, Across))) continue;
						BreakRock(*C, Index, T, Velocity);
					}
				}
			}
		}
	}
	UpdateWood(DeltaSeconds);
}
