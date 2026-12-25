#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;

/**
 * Living bodies made of smooth volumes (round cones, ellipsoids, thin sheets) melted into one skin, coloured per
 * vertex, with the data a material needs to move them. Used by the animals and by what grows on the sea floor.
 */
namespace PlanetSkin
{
	/** How a vertex moves; read by M_Fauna. Leg: swings around Y at a hip, bends at a knee. Wing: flaps around X at a
	 *  shoulder, bends at a wrist. Sway and Heave: a wave running to the tail, sideways or up and down. */
	enum class EMotion : uint8 { Leg = 0, Wing = 1, Sway = 2, Heave = 3 };

	struct FVertex
	{
		FVector3f Position;
		FVector3f Normal;
		FLinearColor Color;      // alpha: gloss
		EMotion Motion = EMotion::Leg;
		float Phase = 0.f;       // share of a cycle this limb is ahead
		FVector2f Root = FVector2f::ZeroVector;   // hip (x,z) or shoulder (|y|,z)
		FVector2f Joint = FVector2f::ZeroVector;  // knee or wrist
		FVector2f Weight = FVector2f::ZeroVector; // share of the first and second joint; waves: amplitude, wave number
	};

	struct FMesh
	{
		TArray<FVertex> Vertices;
		TArray<uint32> Triangles;
	};

	using V3 = FVector3f;
	using V2 = FVector2f;
	using Rgb = FLinearColor;

	constexpr int32 NoLimb = -1;

	enum class EVolume : uint8 { Cone, Ball, Sheet, Upright, Spindle };

	/** Volumes joined this tightly are hard parts: horns, teeth, eyes. The coat does not cover them. */
	constexpr float HardMelt = 0.0045f;

	struct FVolume
	{
		EVolume Kind = EVolume::Ball;
		V3 A = V3::ZeroVector, B = V3::ZeroVector;   // cone ends; ball centre and radii; sheet origin
		float Ra = 0.f, Rb = 0.f;
		float Flat = 1.f;                            // cone: width over height
		float Slope = 0.f, Side = 1.f;               // sheet: rise per unit away from the body, and which side
		TArray<V2> Outline;                          // sheet: its edge; spindle: (x, radius) from tail to nose
		float Melt = 0.03f;
		Rgb Color = Rgb::Gray;
		int32 Limb = NoLimb;
	};

	struct FLimb
	{
		EMotion Motion = EMotion::Leg;
		float Phase = 0.f;
		V2 Root = V2::ZeroVector, Joint = V2(0.f, -10.f);
		float Fade = 0.08f;
		float Strength = 1.f;
		float Wave = 0.f;
	};

	inline float Smooth01(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	inline float Hash3(int32 X, int32 Y, int32 Z)
	{
		uint32 H = uint32(X) * 374761393u + uint32(Y) * 668265263u + uint32(Z) * 2147483647u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return float((H ^ (H >> 16)) & 0xFFFFu) / 65535.f;
	}

	/** Smooth value noise in [0,1]. */
	inline float Grain(const V3& P)
	{
		const int32 X = FMath::FloorToInt32(P.X), Y = FMath::FloorToInt32(P.Y), Z = FMath::FloorToInt32(P.Z);
		const float U = Smooth01(P.X - X), V = Smooth01(P.Y - Y), W = Smooth01(P.Z - Z);
		auto Row = [&](int32 DY, int32 DZ) { return FMath::Lerp(Hash3(X, Y + DY, Z + DZ), Hash3(X + 1, Y + DY, Z + DZ), U); };
		return FMath::Lerp(FMath::Lerp(Row(0, 0), Row(1, 0), V), FMath::Lerp(Row(0, 1), Row(1, 1), V), W);
	}

	inline float ConeDistance(const V3& P, const V3& A, const V3& B, float Ra, float Rb)
	{
		const V3 BA = B - A, PA = P - A;
		const float L2 = FMath::Max(1.0e-8f, BA.SizeSquared());
		const float T = FMath::Clamp(V3::DotProduct(PA, BA) / L2, 0.f, 1.f);
		return (PA - BA * T).Size() - FMath::Lerp(Ra, Rb, T);
	}

	inline float OutlineDistance(const V2& P, const TArray<V2>& O)
	{
		float D = (P - O[0]).SizeSquared();
		float S = 1.f;
		for (int32 i = 0, j = O.Num() - 1; i < O.Num(); j = i, ++i)
		{
			const V2 E = O[j] - O[i], W = P - O[i];
			const V2 B = W - E * FMath::Clamp(V2::DotProduct(W, E) / FMath::Max(1.0e-9f, E.SizeSquared()), 0.f, 1.f);
			D = FMath::Min(D, B.SizeSquared());
			const bool C0 = P.Y >= O[i].Y, C1 = P.Y < O[j].Y, C2 = E.X * W.Y > E.Y * W.X;
			if ((C0 && C1 && C2) || (!C0 && !C1 && !C2)) S = -S;
		}
		return S * FMath::Sqrt(D);
	}

	/** A body being modelled. */
	struct FBody
	{
		TArray<FVolume> Volumes;
		TArray<FLimb> Limbs;
		FLimb Trunk;                                  // motion of everything that is not a limb
		bool bTrunkMoves = false;
		float WaveFrom = 0.f, WaveTo = -0.5f;         // x where a swimming body starts to bend, x of the tail
		TFunction<float(const V3&)> Hair;             // relief added to the skin
		TFunction<float(const V3&)> Ridges;           // relief of the hard parts
		TFunction<void(const V3&, const V3&, Rgb&)> Paint;
		bool bStands = false;                         // soles cut flat by the ground
		FVector4f Stance = FVector4f(0.f, 0.f, 0.f, 0.f);   // of a beast: shoulder, how far the neck bows, how far it sinks (PlanetFaunaModel::FStance)
		float Thin = 0.004f;                          // half thickness of the sheets, at least

		FVolume& Cone(V3 A, V3 B, float Ra, float Rb, Rgb C, float Melt = 0.03f, int32 Limb = NoLimb, float Flat = 1.f)
		{
			FVolume& V = Volumes.AddDefaulted_GetRef();
			V.Kind = EVolume::Cone; V.A = A; V.B = B; V.Ra = Ra; V.Rb = Rb; V.Color = C; V.Melt = Melt; V.Limb = Limb; V.Flat = Flat;
			return V;
		}
		FVolume& Ball(V3 At, V3 Radii, Rgb C, float Melt = 0.03f, int32 Limb = NoLimb)
		{
			FVolume& V = Volumes.AddDefaulted_GetRef();
			V.Kind = EVolume::Ball; V.A = At; V.B = Radii; V.Color = C; V.Melt = Melt; V.Limb = Limb;
			return V;
		}
		/** Lying sheet: outline in (x, away from the body); wings, flukes. */
		FVolume& Sheet(V3 At, float Side, float Slope, TArray<V2> O, Rgb C, float Melt = 0.015f, int32 Limb = NoLimb)
		{
			FVolume& V = Volumes.AddDefaulted_GetRef();
			V.Kind = EVolume::Sheet; V.A = At; V.Side = Side; V.Slope = Slope; V.Outline = MoveTemp(O); V.Color = C; V.Melt = Melt; V.Limb = Limb;
			return V;
		}
		/** Standing sheet: outline in (x, z); back fins, fish tails, ears. Slope leans it to its side. */
		FVolume& Upright(V3 At, float Side, float Slope, TArray<V2> O, Rgb C, float Melt = 0.015f, int32 Limb = NoLimb)
		{
			FVolume& V = Sheet(At, Side, Slope, MoveTemp(O), C, Melt, Limb);
			V.Kind = EVolume::Upright;
			return V;
		}
		/** A body of revolution through (x, radius) points given from tail to nose, smooth from one to the next. */
		FVolume& Spindle(TArray<V2> Profile, float Flat, Rgb C, float Melt = 0.03f)
		{
			FVolume& V = Volumes.AddDefaulted_GetRef();
			V.Kind = EVolume::Spindle; V.Outline = MoveTemp(Profile); V.Flat = Flat; V.Color = C; V.Melt = Melt;
			return V;
		}
		/** A pair of eyes, set into the skin wherever it lies at this height. */
		void Eyes(V3 At, float R)
		{
			float Y = 0.f;
			while (Y < 0.4f && Skin(V3(At.X, Y, At.Z)) < 0.f) Y += 0.0005f;
			if (Y == 0.f) Y = At.Y;
			for (float S : { -1.f, 1.f }) Ball(V3(At.X, (Y - R * 0.3f) * S, At.Z), V3(R), Rgb(0.004f, 0.003f, 0.002f, 1.f), 0.002f);
		}
		int32 Leg(float HipX, float HipZ, float KneeX, float KneeZ, float Phase, float Fade)
		{
			FLimb& L = Limbs.AddDefaulted_GetRef();
			L.Motion = EMotion::Leg; L.Root = V2(HipX, HipZ); L.Joint = V2(KneeX, KneeZ); L.Phase = Phase; L.Fade = Fade;
			return Limbs.Num() - 1;
		}
		int32 Wing(float RootY, float RootZ, float WristY, float Fade, float Phase = 0.f)
		{
			FLimb& L = Limbs.AddDefaulted_GetRef();
			L.Motion = EMotion::Wing; L.Root = V2(RootY, RootZ); L.Joint = V2(WristY, RootZ); L.Fade = Fade; L.Phase = Phase;
			return Limbs.Num() - 1;
		}
		/** A trunk or a tail hanging from Root: waves sideways, more towards its end. */
		int32 Swing(V2 Root, float Fade, float Amplitude, float Wave, EMotion Motion = EMotion::Sway)
		{
			FLimb& L = Limbs.AddDefaulted_GetRef();
			L.Motion = Motion; L.Root = Root; L.Fade = Fade; L.Strength = Amplitude; L.Wave = Wave;
			return Limbs.Num() - 1;
		}

		float Distance(const FVolume& V, const V3& P) const
		{
			switch (V.Kind)
			{
			case EVolume::Cone:
			{
				const float Ra = FMath::Max(V.Ra, Thin), Rb = FMath::Max(V.Rb, Thin);
				if (V.Flat == 1.f) return ConeDistance(P, V.A, V.B, Ra, Rb);
				const V3 Q(P.X, V.A.Y + (P.Y - V.A.Y) / V.Flat, P.Z);
				return ConeDistance(Q, V.A, V3(V.B.X, V.A.Y + (V.B.Y - V.A.Y) / V.Flat, V.B.Z), Ra, Rb) * FMath::Min(1.f, V.Flat);
			}
			case EVolume::Ball:
			{
				const V3 R(FMath::Max(V.B.X, Thin), FMath::Max(V.B.Y, Thin), FMath::Max(V.B.Z, Thin));
				const V3 Q = P - V.A;
				const float K0 = (Q / R).Size(), K1 = (Q / (R * R)).Size();
				return K1 > 1.0e-6f ? K0 * (K0 - 1.f) / K1 : -R.GetMin();
			}
			case EVolume::Spindle:
			{
				const TArray<V2>& O = V.Outline;
				const float X = FMath::Clamp(P.X, O[0].X, O.Last().X);
				int32 i = 0;
				while (i + 2 < O.Num() && X > O[i + 1].X) ++i;
				// Monotone slopes at the points: no bulge between them.
				auto Slope = [&O](int32 k)
				{
					if (k == 0 || k + 1 == O.Num()) return 0.f;
					const float A = (O[k].Y - O[k - 1].Y) / (O[k].X - O[k - 1].X), B = (O[k + 1].Y - O[k].Y) / (O[k + 1].X - O[k].X);
					return A * B <= 0.f ? 0.f : 2.f * A * B / (A + B);
				};
				const float W = O[i + 1].X - O[i].X, T = (X - O[i].X) / W, T2 = T * T, T3 = T2 * T;
				const float R = (2.f * T3 - 3.f * T2 + 1.f) * O[i].Y + (T3 - 2.f * T2 + T) * W * Slope(i) + (3.f * T2 - 2.f * T3) * O[i + 1].Y + (T3 - T2) * W * Slope(i + 1);
				const float Across = V2(P.Y / V.Flat, P.Z - V.A.Z).Size() * FMath::Min(1.f, V.Flat);
				const float Out = P.X - X, Edge = R * FMath::Min(1.f, V.Flat);
				return Out == 0.f ? (Across - Edge) * 0.92f : V2(Out, Across).Size() - Edge;
			}
			default:
			{
				const V3 Q = P - V.A;
				const bool bLying = V.Kind == EVolume::Sheet;
				const V2 U = bLying ? V2(Q.X, Q.Y * V.Side) : V2(Q.X, Q.Z);
				const float H = bLying ? Q.Z - V.Slope * U.Y : Q.Y - V.Slope * V.Side * FMath::Abs(Q.Z);
				const float Half = Thin;
				const V2 W(FMath::Max(0.f, OutlineDistance(U, V.Outline) + Half), FMath::Abs(H) / FMath::Sqrt(1.f + V.Slope * V.Slope));
				return W.Size() - Half;
			}
			}
		}

		float Skin(const V3& P) const
		{
			float Soft = 1.0e6f, Hard = 1.0e6f;
			for (const FVolume& V : Volumes)
			{
				float& D = V.Melt <= HardMelt ? Hard : Soft;
				const float E = Distance(V, P);
				const float K = FMath::Max(1.0e-5f, V.Melt);
				const float H = FMath::Max(0.f, K - FMath::Abs(D - E)) / K;
				D = FMath::Min(D, E) - H * H * K * 0.25f;
			}
			if (Hair && Soft < 0.08f) Soft -= Hair(P);
			if (Ridges && Hard < 0.08f) Hard -= Ridges(P);
			const float D = FMath::Min(Soft, Hard);
			return bStands ? FMath::Max(D, -P.Z) : D;
		}

		V3 Gradient(const V3& P, float E) const
		{
			const V3 G(Skin(P + V3(E, 0, 0)) - Skin(P - V3(E, 0, 0)), Skin(P + V3(0, E, 0)) - Skin(P - V3(0, E, 0)), Skin(P + V3(0, 0, E)) - Skin(P - V3(0, 0, E)));
			return G / (2.f * E);
		}

		Rgb ColorAt(const V3& P, const V3& N) const
		{
			float Best = 1.0e6f;
			TArray<float, TInlineAllocator<96>> D;
			for (const FVolume& V : Volumes) { D.Add(Distance(V, P)); Best = FMath::Min(Best, D.Last()); }
			Rgb C(0, 0, 0, 0);
			float Sum = 0.f;
			for (int32 i = 0; i < D.Num(); ++i)
			{
				const float W = FMath::Exp(-(D[i] - Best) / FMath::Clamp(Volumes[i].Melt * 0.25f, 0.0008f, 0.008f));
				C += Volumes[i].Color * W;
				Sum += W;
			}
			C *= 1.f / FMath::Max(1.0e-6f, Sum);
			if (Paint) Paint(P, N, C);
			for (int32 i = 0; i < D.Num(); ++i)
			{
				// Hard parts keep their own colour up to their edge.
				if (Volumes[i].Melt <= HardMelt) C = FMath::Lerp(C, Volumes[i].Color, Smooth01(1.5f - D[i] / 0.0025f));
			}
			return Rgb(FMath::Clamp(C.R, 0.f, 1.f), FMath::Clamp(C.G, 0.f, 1.f), FMath::Clamp(C.B, 0.f, 1.f), FMath::Clamp(C.A, 0.f, 1.f));
		}

		void MotionAt(const V3& P, FVertex& Out) const
		{
			float Body = 1.0e6f, Near = 1.0e6f, Melt = 0.02f;
			int32 Limb = NoLimb;
			for (const FVolume& V : Volumes)
			{
				const float D = Distance(V, P);
				if (V.Limb == NoLimb) Body = FMath::Min(Body, D);
				else if (D < Near) { Near = D; Limb = V.Limb; Melt = V.Melt; }
			}
			const float Own = Limb == NoLimb ? 0.f : Smooth01(0.5f + 0.5f * (Body - Near) / FMath::Max(0.01f, Melt));
			if (bTrunkMoves && Own < 0.5f)
			{
				Out.Motion = Trunk.Motion;
				Out.Phase = Trunk.Phase;
				const float T = FMath::Clamp((P.X - WaveFrom) / (WaveTo - WaveFrom), 0.f, 1.f);
				Out.Weight = V2(Trunk.Strength * (0.12f + 0.88f * T * T), Trunk.Wave);
				return;
			}
			if (Limb == NoLimb) return;
			const FLimb& L = Limbs[Limb];
			Out.Motion = L.Motion;
			Out.Phase = L.Phase;
			Out.Root = L.Root;
			Out.Joint = L.Joint;
			switch (L.Motion)
			{
			case EMotion::Leg:
				Out.Weight = V2(Own * Smooth01((L.Root.Y - P.Z) / L.Fade), Own * Smooth01(0.5f + (L.Joint.Y - P.Z) / (0.35f * L.Fade)));
				break;
			case EMotion::Wing:
				Out.Weight = V2(Smooth01((FMath::Abs(P.Y) - L.Root.X) / L.Fade), Smooth01(0.5f + (FMath::Abs(P.Y) - L.Joint.X) / L.Fade));
				break;
			default:
				Out.Weight = V2(Own * L.Strength * Smooth01((V2(P.X, P.Z) - L.Root).Size() / L.Fade), L.Wave);
				break;
			}
		}

		FBox3f Bounds() const
		{
			FBox3f Box(ForceInit);
			for (const FVolume& V : Volumes)
			{
				if (V.Kind == EVolume::Cone)
				{
					const V3 R(V.Ra + Thin), S(V.Rb + Thin);
					const float F = FMath::Max(1.f, V.Flat);
					Box += FBox3f(V.A - R * F, V.A + R * F);
					Box += FBox3f(V.B - S * F, V.B + S * F);
				}
				else if (V.Kind == EVolume::Spindle)
				{
					for (const V2& O : V.Outline) Box += FBox3f(V3(O.X - O.Y, -O.Y * V.Flat, V.A.Z - O.Y), V3(O.X + O.Y, O.Y * V.Flat, V.A.Z + O.Y));
				}
				else if (V.Kind == EVolume::Ball) Box += FBox3f(V.A - V.B, V.A + V.B);
				else for (const V2& O : V.Outline)
				{
					Box += V.Kind == EVolume::Sheet ? V.A + V3(O.X, O.Y * V.Side, V.Slope * O.Y) : V.A + V3(O.X, V.Slope * V.Side * FMath::Abs(O.Y), O.Y);
				}
			}
			return Box.ExpandBy(0.035f);
		}
	};

	/** The skin of a body, with a vertex about every Cell units. */
	FMesh MakeMesh(FBody& Body, float Cell);

	/** Writes one mesh asset, a level of detail per entry of Levels; null outside the editor. */
	UStaticMesh* WriteAsset(const FString& Folder, const FString& Name, TArrayView<const FMesh> Levels, TArrayView<const float> Screens, UMaterialInterface* Material, const FVector& Room);
}
