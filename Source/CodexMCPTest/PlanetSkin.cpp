#include "PlanetSkin.h"
#include "Async/ParallelFor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshOperations.h"

namespace PlanetSkin
{
	FMesh MakeMesh(FBody& M, float Cell)
	{
		M.Thin = FMath::Max(M.Thin, Cell * 0.62f);
		const FBox3f Box = M.Bounds();
		const FIntVector N(FMath::CeilToInt32(Box.GetSize().X / Cell) + 1, FMath::CeilToInt32(Box.GetSize().Y / Cell) + 1, FMath::CeilToInt32(Box.GetSize().Z / Cell) + 1);
		auto Index = [&N](int32 X, int32 Y, int32 Z) { return X + N.X * (Y + N.Y * Z); };
		TArray<float> D;
		D.SetNumUninitialized(N.X * N.Y * N.Z);
		ParallelFor(N.Z, [&](int32 Z)
		{
			for (int32 Y = 0; Y < N.Y; ++Y)
			for (int32 X = 0; X < N.X; ++X) D[Index(X, Y, Z)] = M.Skin(Box.Min + V3(X, Y, Z) * Cell);
		});

		// Surface nets: one vertex in each cell the skin crosses, one quad across each crossed edge.
		FMesh Out;
		TArray<int32> At;
		At.Init(INDEX_NONE, D.Num());
		for (int32 Z = 0; Z + 1 < N.Z; ++Z)
		for (int32 Y = 0; Y + 1 < N.Y; ++Y)
		for (int32 X = 0; X + 1 < N.X; ++X)
		{
			float C[8];
			int32 Inside = 0;
			for (int32 i = 0; i < 8; ++i) { C[i] = D[Index(X + (i & 1), Y + ((i >> 1) & 1), Z + (i >> 2))]; Inside += C[i] < 0.f; }
			if (Inside == 0 || Inside == 8) continue;
			V3 Sum = V3::ZeroVector;
			int32 Count = 0;
			for (int32 i = 0; i < 8; ++i)
			for (int32 Axis = 0; Axis < 3; ++Axis)
			{
				const int32 j = i | (1 << Axis);
				if (j == i || (C[i] < 0.f) == (C[j] < 0.f)) continue;
				const float T = C[i] / (C[i] - C[j]);
				V3 P((i & 1), ((i >> 1) & 1), (i >> 2));
				P[Axis] += T;
				Sum += P;
				++Count;
			}
			At[Index(X, Y, Z)] = Out.Vertices.Num();
			Out.Vertices.AddDefaulted_GetRef().Position = Box.Min + (V3(X, Y, Z) + Sum / float(Count)) * Cell;
		}
		ParallelFor(Out.Vertices.Num(), [&](int32 i)
		{
			FVertex& V = Out.Vertices[i];
			const V3 Start = V.Position;
			for (int32 Step = 0; Step < 2; ++Step)
			{
				const V3 G = M.Gradient(V.Position, Cell * 0.35f);
				const V3 Moved = V.Position - G * (M.Skin(V.Position) / FMath::Max(0.25f, G.SizeSquared()));
				if ((Moved - Start).Size() < Cell * 0.6f) V.Position = Moved;
			}
			V.Normal = M.Gradient(V.Position, Cell * 0.5f).GetSafeNormal(1.0e-8f, V3::UpVector);
			V.Color = M.ColorAt(V.Position, V.Normal);
			M.MotionAt(V.Position, V);
		});
		auto Quad = [&](int32 A, int32 B, int32 C, int32 E, bool bFlip)
		{
			if (A < 0 || B < 0 || C < 0 || E < 0) return;
			if (bFlip) Swap(B, E);
			Out.Triangles.Append({ uint32(A), uint32(B), uint32(C), uint32(A), uint32(C), uint32(E) });
		};
		for (int32 Z = 1; Z + 1 < N.Z; ++Z)
		for (int32 Y = 1; Y + 1 < N.Y; ++Y)
		for (int32 X = 1; X + 1 < N.X; ++X)
		{
			const bool In = D[Index(X, Y, Z)] < 0.f;
			if (In != (D[Index(X + 1, Y, Z)] < 0.f)) Quad(At[Index(X, Y - 1, Z - 1)], At[Index(X, Y, Z - 1)], At[Index(X, Y, Z)], At[Index(X, Y - 1, Z)], In);
			if (In != (D[Index(X, Y + 1, Z)] < 0.f)) Quad(At[Index(X - 1, Y, Z - 1)], At[Index(X - 1, Y, Z)], At[Index(X, Y, Z)], At[Index(X, Y, Z - 1)], In);
			if (In != (D[Index(X, Y, Z + 1)] < 0.f)) Quad(At[Index(X - 1, Y - 1, Z)], At[Index(X, Y - 1, Z)], At[Index(X, Y, Z)], At[Index(X - 1, Y, Z)], In);
		}
		return Out;
	}

	UStaticMesh* WriteAsset(const FString& Folder, const FString& Name, TArrayView<const FMesh> Levels, TArrayView<const float> Screens, UMaterialInterface* Material, const FVector& Room)
	{
#if WITH_EDITOR
		UPackage* Package = CreatePackage(*(Folder / Name));
		Package->FullyLoad();
		UStaticMesh* Mesh = FindObject<UStaticMesh>(Package, *Name);
		if (!Mesh) Mesh = NewObject<UStaticMesh>(Package, *Name, RF_Public | RF_Standalone);
		Mesh->Modify();
		Mesh->GetStaticMaterials().Reset();
		Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Skin"), TEXT("Skin")));
		Mesh->SetNumSourceModels(Levels.Num());
		for (int32 Lod = 0; Lod < Levels.Num(); ++Lod)
		{
			const FMesh& Body = Levels[Lod];
			FMeshDescription* Description = Mesh->CreateMeshDescription(Lod);
			FStaticMeshAttributes Attributes(*Description);
			Attributes.Register();
			TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
			TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
			TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
			TVertexInstanceAttributesRef<FVector2f> Uvs = Attributes.GetVertexInstanceUVs();
			Uvs.SetNumChannels(5);
			const FPolygonGroupID Group = Description->CreatePolygonGroup();
			Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Skin");
			TArray<FVertexInstanceID> Corners;
			for (const FVertex& V : Body.Vertices)
			{
				const FVertexID P = Description->CreateVertex();
				Positions[P] = V.Position * 100.f;
				const FVertexInstanceID I = Description->CreateVertexInstance(P);
				Corners.Add(I);
				Normals[I] = V.Normal;
				Colors[I] = FVector4f(V.Color.R, V.Color.G, V.Color.B, V.Color.A);
				Uvs.Set(I, 0, FVector2f(V.Position.X + V.Position.Y * 0.37f, V.Position.Z + V.Position.Y * 0.61f));
				Uvs.Set(I, 1, FVector2f(float(V.Motion), V.Phase));
				Uvs.Set(I, 2, V.Root);
				Uvs.Set(I, 3, V.Joint);
				Uvs.Set(I, 4, V.Weight);
			}
			for (int32 t = 0; t + 2 < Body.Triangles.Num(); t += 3)
			{
				uint32 A = Body.Triangles[t], B = Body.Triangles[t + 1], C = Body.Triangles[t + 2];
				if (A == B || B == C || A == C) continue;
				Description->CreateTriangle(Group, { Corners[A], Corners[B], Corners[C] });
			}
			FStaticMeshSourceModel& Source = Mesh->GetSourceModel(Lod);
			Source.BuildSettings.bRecomputeNormals = false;
			Source.BuildSettings.bRecomputeTangents = true;
			Source.BuildSettings.bUseFullPrecisionUVs = true;
			Source.BuildSettings.bGenerateLightmapUVs = false;
			Source.BuildSettings.bRemoveDegenerates = true;
			Source.ScreenSize.Default = Screens[Lod];
			// Each level is modelled at its own coarseness, not cut down from the first.
			Source.ReductionSettings.PercentTriangles = 1.f;
			Source.ReductionSettings.PercentVertices = 1.f;
			Source.ReductionSettings.BaseLODModel = Lod;
			Mesh->CommitMeshDescription(Lod);
		}
		Mesh->bAutoComputeLODScreenSize = false;
		Mesh->bGenerateMeshDistanceField = false;
		// Room for what the material moves out of the box at rest.
		Mesh->SetPositiveBoundsExtension(Room);
		Mesh->SetNegativeBoundsExtension(Room);
		Mesh->Build(true);
		Mesh->PostEditChange();
		Mesh->MarkPackageDirty();
		return Mesh;
#else
		return nullptr;
#endif
	}
}
