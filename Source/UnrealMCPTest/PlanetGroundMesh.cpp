#include "PlanetGroundMesh.h"

#include "DynamicMeshBuilder.h"
#include "LocalVertexFactory.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "PrimitiveSceneProxy.h"
#include "PrimitiveViewRelevance.h"
#include "SceneInterface.h"
#include "SceneManagement.h"
#include "StaticMeshResources.h"

namespace
{
	/** Coordinates 1 and 2 are those of the engine's mesh; the coarser look takes 0 and 3 to 7. */
	constexpr int32 GroundUvs = 8;

	struct FGroundPart
	{
		const UMaterialInterface* Material = nullptr;
		FStaticMeshVertexBuffers Vertices;
		FDynamicMeshIndexBuffer32 Indices;
		FLocalVertexFactory Factory;
		bool bShown = true;

		explicit FGroundPart(ERHIFeatureLevel::Type Level) : Factory(Level, "FPlanetGroundPart") {}

		~FGroundPart()
		{
			Vertices.PositionVertexBuffer.ReleaseResource();
			Vertices.StaticMeshVertexBuffer.ReleaseResource();
			Vertices.ColorVertexBuffer.ReleaseResource();
			Indices.ReleaseResource();
			Factory.ReleaseResource();
		}

		static void Tell(const FPlanetGroundBefore& B, FVector2f (&Uv)[GroundUvs])
		{
			// Read back by build_terrain.py, in this order.
			Uv[0] = FVector2f(B.Rise, B.Normal.X);
			Uv[3] = FVector2f(B.Normal.Y, B.Normal.Z);
			Uv[4] = FVector2f(B.Weights.R, B.Weights.G);
			Uv[5] = FVector2f(B.Weights.B, B.Weights.A);
			Uv[6] = FVector2f(B.Tint.R, B.Tint.G);
			Uv[7] = FVector2f(B.Tint.B, B.Tint.A);
		}

		static void Tell(const FPlanetSeaBefore& B, FVector2f (&Uv)[GroundUvs])
		{
			// The sea fills the first four itself. Two shares go in one number: the whole part, in 1023rds, and the rest. Read by build_materials.py.
			auto Pair = [](float A, float C) { return FMath::RoundToFloat(FMath::Clamp(A, 0.f, 1.f) * 1023.f) + FMath::Clamp(C, 0.f, 1.f) * 0.99f; };
			Uv[4] = FVector2f(B.Bed, Pair(B.Turbid, B.Mud));
			Uv[5] = FVector2f(B.Uphill.X, B.Uphill.Y);
			Uv[6] = FVector2f(B.Uphill.Z, Pair(B.Open, B.Apart));
			Uv[7] = FVector2f(B.Hs, B.Slope);
		}

		template <typename TBefore>
		void Fill(const FProcMeshSection& From, const TArray<TBefore>& Before)
		{
			const int32 Count = From.ProcVertexBuffer.Num();
			const bool bBefore = Before.Num() == Count;
			const int32 Uvs = bBefore ? GroundUvs : 4;
			Vertices.PositionVertexBuffer.Init(Count);
			// Heights in centimetres overflow half precision on the widest squares.
			Vertices.StaticMeshVertexBuffer.SetUseFullPrecisionUVs(true);
			Vertices.StaticMeshVertexBuffer.Init(Count, Uvs);
			Vertices.ColorVertexBuffer.Init(Count);
			for (int32 i = 0; i < Count; ++i)
			{
				const FProcMeshVertex& V = From.ProcVertexBuffer[i];
				const FVector3f Normal(V.Normal), Tangent(V.Tangent.TangentX);
				Vertices.PositionVertexBuffer.VertexPosition(i) = FVector3f(V.Position);
				Vertices.StaticMeshVertexBuffer.SetVertexTangents(i, Tangent, FVector3f::CrossProduct(Normal, Tangent) * (V.Tangent.bFlipTangentY ? -1.f : 1.f), Normal);
				Vertices.ColorVertexBuffer.VertexColor(i) = V.Color;
				FVector2f Uv[GroundUvs] = { FVector2f(V.UV0), FVector2f(V.UV1), FVector2f(V.UV2), FVector2f(V.UV3) };
				if (bBefore) Tell(Before[i], Uv);
				for (int32 k = 0; k < Uvs; ++k) Vertices.StaticMeshVertexBuffer.SetVertexUV(i, k, Uv[k]);
			}
			Indices.Indices = From.ProcIndexBuffer;
			ENQUEUE_RENDER_COMMAND(PlanetGroundPart)([this](FRHICommandListImmediate& List)
			{
				Vertices.PositionVertexBuffer.InitResource(List);
				Vertices.StaticMeshVertexBuffer.InitResource(List);
				Vertices.ColorVertexBuffer.InitResource(List);
				Indices.InitResource(List);
				FLocalVertexFactory::FDataType Data;
				Vertices.PositionVertexBuffer.BindPositionVertexBuffer(&Factory, Data);
				Vertices.StaticMeshVertexBuffer.BindTangentVertexBuffer(&Factory, Data);
				Vertices.StaticMeshVertexBuffer.BindPackedTexCoordVertexBuffer(&Factory, Data);
				Vertices.StaticMeshVertexBuffer.BindLightMapVertexBuffer(&Factory, Data, 0);
				Vertices.ColorVertexBuffer.BindColorVertexBuffer(&Factory, Data);
				Factory.SetData(List, Data);
				Factory.InitResource(List);
			});
		}
	};

	class FPlanetGroundProxy final : public FPrimitiveSceneProxy
	{
	public:
		explicit FPlanetGroundProxy(UPlanetGroundMesh* Mesh)
			: FPrimitiveSceneProxy(Mesh)
			, Relevance(Mesh->GetMaterialRelevance(GetScene().GetShaderPlatform()))
		{
			EnableGPUSceneSupportFlags();
			for (int32 i = 0; i < Mesh->GetNumSections(); ++i)
			{
				const FProcMeshSection* From = Mesh->GetProcMeshSection(i);
				TUniquePtr<FGroundPart>& Part = Parts.AddDefaulted_GetRef();
				if (!From || From->ProcIndexBuffer.Num() == 0 || From->ProcVertexBuffer.Num() == 0) continue;
				Part = MakeUnique<FGroundPart>(GetScene().GetFeatureLevel());
				Part->Material = Mesh->GetMaterial(i) ? Mesh->GetMaterial(i) : UMaterial::GetDefaultMaterial(MD_Surface);
				Part->bShown = From->bSectionVisible;
				if (i == 0) Part->Fill(*From, Mesh->Before);
				else Part->Fill(*From, Mesh->SeaBefore[i == 1 ? 0 : 1]);
			}
		}

		virtual SIZE_T GetTypeHash() const override
		{
			static size_t Unique;
			return reinterpret_cast<size_t>(&Unique);
		}

		/** The sea comes and goes with the eye and the floods: it stays out of the cached commands. */
		void Show(int32 Section, bool bShow)
		{
			check(IsInRenderingThread());
			if (Parts.IsValidIndex(Section) && Parts[Section]) Parts[Section]->bShown = bShow;
		}

		virtual void DrawStaticElements(FStaticPrimitiveDrawInterface* List) override
		{
			if (Parts.Num() == 0 || !Parts[0] || !Parts[0]->bShown) return;
			FMeshBatch Batch;
			Describe(*Parts[0], 0, Batch);
			List->DrawMesh(Batch, FLT_MAX);
		}

		virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily& Family, uint32 Seen, FMeshElementCollector& Collector) const override
		{
			for (int32 i = IsStatic(Family) ? 1 : 0; i < Parts.Num(); ++i)
			{
				if (!Parts[i] || !Parts[i]->bShown) continue;
				for (int32 View = 0; View < Views.Num(); ++View)
				{
					if (!(Seen & (1u << View))) continue;
					FMeshBatch& Batch = Collector.AllocateMesh();
					Describe(*Parts[i], i, Batch);
					Collector.AddMesh(View, Batch);
				}
			}
		}

		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
		{
			FPrimitiveViewRelevance Out;
			Out.bDrawRelevance = IsShown(View);
			Out.bShadowRelevance = IsShadowCast(View);
			Out.bStaticRelevance = IsStatic(*View->Family);
			Out.bDynamicRelevance = !Out.bStaticRelevance || Parts.Num() > 1;
			Out.bRenderInMainPass = ShouldRenderInMainPass();
			Out.bRenderCustomDepth = ShouldRenderCustomDepth();
			Out.bUsesLightingChannels = GetLightingChannelMask() != GetDefaultLightingChannelMask();
			Relevance.SetPrimitiveViewRelevance(Out);
			Out.bVelocityRelevance = DrawsVelocity() && Out.bOpaque && Out.bRenderInMainPass;
			return Out;
		}

		virtual bool CanBeOccluded() const override { return !Relevance.bDisableDepthTest; }
		virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }

	private:
		/** The debug views of the engine swap materials at each frame. */
		static bool IsStatic(const FSceneViewFamily& Family) { return !Family.EngineShowFlags.Wireframe; }

		void Describe(const FGroundPart& Part, int32 Section, FMeshBatch& Batch) const
		{
			Batch.VertexFactory = &Part.Factory;
			Batch.MaterialRenderProxy = Part.Material->GetRenderProxy();
			Batch.ReverseCulling = IsLocalToWorldDeterminantNegative();
			Batch.Type = PT_TriangleList;
			Batch.DepthPriorityGroup = SDPG_World;
			Batch.SegmentIndex = uint8(Section);
			Batch.LODIndex = 0;
			Batch.bCanApplyViewModeOverrides = false;
			FMeshBatchElement& Element = Batch.Elements[0];
			Element.IndexBuffer = &Part.Indices;
			Element.PrimitiveUniformBuffer = GetUniformBuffer();
			Element.FirstIndex = 0;
			Element.NumPrimitives = Part.Indices.Indices.Num() / 3;
			Element.MinVertexIndex = 0;
			Element.MaxVertexIndex = Part.Vertices.PositionVertexBuffer.GetNumVertices() - 1;
		}

		TArray<TUniquePtr<FGroundPart>> Parts;
		FMaterialRelevance Relevance;
	};
}

FPrimitiveSceneProxy* UPlanetGroundMesh::CreateSceneProxy()
{
	return GetNumSections() > 0 ? new FPlanetGroundProxy(this) : nullptr;
}

void UPlanetGroundMesh::SetBlend(float Share)
{
	if (Share == Blend) return;
	Blend = Share;
	SetCustomPrimitiveDataFloat(BlendSlot, Share);
}

void UPlanetGroundMesh::SetMeshSectionVisible(int32 Section, bool bShow)
{
	FProcMeshSection* Own = GetProcMeshSection(Section);
	if (!Own || Own->bSectionVisible == bShow) return;
	Own->bSectionVisible = bShow;
	if (!SceneProxy) return;
	FPlanetGroundProxy* Proxy = static_cast<FPlanetGroundProxy*>(SceneProxy);
	ENQUEUE_RENDER_COMMAND(PlanetGroundShow)([Proxy, Section, bShow](FRHICommandListImmediate&) { Proxy->Show(Section, bShow); });
}
