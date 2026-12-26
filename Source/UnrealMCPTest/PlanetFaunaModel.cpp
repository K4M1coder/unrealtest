#include "PlanetFaunaModel.h"
#include "PlanetFauna.h"
#include "Async/ParallelFor.h"
#include "ImageUtils.h"

namespace PlanetFaunaModel
{
	namespace
	{
		using namespace PlanetSkin;

		constexpr float Sides[2] = { -1.f, 1.f };
		const Rgb Black(0.012f, 0.010f, 0.009f, 0.15f);
		const Rgb Horn(0.16f, 0.12f, 0.08f, 0.35f);
		const Rgb Ivory(0.62f, 0.54f, 0.40f, 0.45f);

		// ---- Four-legged animals ---------------------------------------------------------------------------------

		struct FBeast
		{
			float Withers = 0.6f;                 // height of the shoulders
			float Rump = 0.58f;                   // height of the hips' top
			float ChestX = 0.16f, RumpX = -0.30f;
			float Chest = 0.135f, Waist = 0.115f, Hips = 0.12f;  // radii, seen from the side
			float Flat = 0.72f;                   // width over height of the trunk
			V2 Poll = V2(0.40f, 0.80f);           // where the neck meets the skull
			float NeckR = 0.085f, NeckTop = 0.052f;
			V2 Nose = V2(0.56f, 0.68f);
			float Skull = 0.05f, Muzzle = 0.028f;
			float Leg = 0.026f;                   // radius at mid leg
			float Thigh = 0.075f;
			float Stance = 0.62f;                 // feet apart, share of the trunk's width
			float Foot = 1.25f;                   // foot radius over leg radius
			float EarLength = 0.06f, EarWidth = 0.014f;
			V2 TailEnd = V2(-0.42f, 0.30f);
			float TailR = 0.02f;
			Rgb Coat = Rgb(0.16f, 0.08f, 0.035f, 0.1f);
			Rgb Under = Rgb(0.28f, 0.18f, 0.10f, 0.1f);
			Rgb Points = Rgb(0.03f, 0.02f, 0.015f, 0.1f);   // lower legs, muzzle, tail
			Rgb Hoof = Rgb(0.03f, 0.025f, 0.02f, 0.3f);
			bool bHocks = true;                   // hind legs bent backwards at the hock
		};

		void Beast(FBody& M, const FBeast& B)
		{
			M.bStands = true;
			{
				// The neck turns about the shoulder until the nose is a hand above the ground, or as far as a neck goes.
				const V2 Shoulder(B.ChestX + B.Chest * 0.45f, B.Withers - B.Chest * 0.75f), To = B.Nose - Shoulder;
				const float Reach = To.Size(), Low = (0.035f + B.Muzzle - Shoulder.Y) / Reach;
				const float Bow = FMath::Atan2(To.Y, To.X) - FMath::Asin(FMath::Clamp(Low, -1.f, 1.f));
				M.Stance = FVector4f(Shoulder.X * 100.f, Shoulder.Y * 100.f, FMath::Clamp(Bow, 0.f, 1.9f), 100.f * FMath::Max(0.f, B.Withers - 2.f * B.Chest - 0.02f));
			}
			const V3 Chest(B.ChestX, 0, B.Withers - B.Chest), Rump(B.RumpX, 0, B.Rump - B.Hips);
			const V3 Waist = FMath::Lerp(Chest, Rump, 0.55f) - V3(0, 0, 0.012f);
			M.Cone(Chest, Waist, B.Chest, B.Waist, B.Coat, 0.05f, NoLimb, B.Flat);
			M.Cone(Waist, Rump, B.Waist, B.Hips, B.Coat, 0.05f, NoLimb, B.Flat);
			M.Ball(Chest + V3(0.01f, 0, -0.01f), V3(B.Chest * 0.95f, B.Chest * B.Flat * 1.06f, B.Chest * 1.02f), B.Coat, 0.05f);
			const V3 Poll(B.Poll.X, 0, B.Poll.Y), Nose(B.Nose.X, 0, B.Nose.Y);
			const V3 Base = Chest + V3(B.Chest * 0.45f, 0, B.Chest * 0.25f);
			M.Cone(Base, Poll, B.NeckR, B.NeckTop, B.Coat, 0.06f, NoLimb, 0.68f);
			const V3 Face = (Nose - Poll).GetSafeNormal();
			const V3 Up(-Face.Z, 0, Face.X);
			M.Ball(Poll + Face * B.Skull * 0.5f, V3(B.Skull * 1.1f, B.Skull * 0.72f, B.Skull), B.Coat, 0.03f);
			M.Cone(Poll + Face * B.Skull * 0.8f, Nose, B.Skull * 0.8f, B.Muzzle, B.Coat, 0.03f, NoLimb, 0.72f);
			M.Ball(Nose, V3(B.Muzzle * 1.0f, B.Muzzle * 0.8f, B.Muzzle * 0.95f), FMath::Lerp(B.Coat, B.Points, 0.75f), 0.015f);
			M.Cone(Poll + Face * B.Skull * 0.7f - Up * B.Skull * 0.45f, Nose - Face * B.Muzzle * 0.8f - Up * B.Muzzle * 0.6f, B.Skull * 0.5f, B.Muzzle * 0.6f, B.Under, 0.02f, NoLimb, 0.7f);
			M.Eyes(Poll + Face * B.Skull * 1.15f + Up * B.Skull * 0.32f + V3(0, B.Skull * 0.60f, 0), B.Skull * 0.17f);
			for (float S : Sides)
			{
				M.Ball(Nose + Face * B.Muzzle * 0.75f + V3(0, S * B.Muzzle * 0.4f, B.Muzzle * 0.25f), V3(B.Muzzle * 0.2f), Black, 0.004f);
				if (B.EarLength > 0.f)
				{
					const V3 Root = Poll - Face * B.Skull * 0.05f + Up * B.Skull * 0.65f + V3(0, S * B.Skull * 0.45f, 0);
					M.Cone(Root, Root + (Up * 0.9f - Face * 0.25f + V3(0, S * 0.45f, 0)).GetSafeNormal() * B.EarLength, B.EarWidth, B.EarWidth * 0.35f, B.Coat, 0.008f);
				}
			}
			for (float S : Sides)
			{
				// Walk: each hind foot lands a quarter of a cycle before the fore foot of its side.
				const float Y = S * B.Chest * B.Flat * B.Stance;
				const float FrontPhase = S > 0 ? 0.25f : 0.75f, HindPhase = S > 0 ? 0.f : 0.5f;
				const float ElbowZ = Chest.Z - B.Chest * 0.55f, KneeZ = ElbowZ * 0.52f;
				const int32 F = M.Leg(B.ChestX + 0.01f, Chest.Z - B.Chest * 0.1f, B.ChestX + 0.01f, KneeZ, FrontPhase, B.Chest * 1.1f);
				M.Cone(V3(B.ChestX + 0.02f, Y, Chest.Z - B.Chest * 0.1f), V3(B.ChestX + 0.005f, Y, ElbowZ), B.Leg * 2.5f, B.Leg * 1.9f, B.Coat, 0.04f, F);
				M.Cone(V3(B.ChestX + 0.005f, Y, ElbowZ), V3(B.ChestX + 0.012f, Y, KneeZ), B.Leg * 1.8f, B.Leg * 1.08f, B.Coat, 0.02f, F);
				M.Cone(V3(B.ChestX + 0.012f, Y, KneeZ), V3(B.ChestX + 0.004f, Y, B.Leg * 2.2f), B.Leg * 1.05f, B.Leg * 0.80f, B.Points, 0.012f, F);
				M.Cone(V3(B.ChestX + 0.006f, Y, B.Leg * 2.0f), V3(B.ChestX + 0.018f, Y, 0.f), B.Leg * 0.85f, B.Leg * B.Foot, B.Hoof, 0.008f, F);

				const float HipZ = Rump.Z, StifleZ = HipZ * 0.66f, HockZ = HipZ * (B.bHocks ? 0.40f : 0.36f);
				const float HockX = B.RumpX - (B.bHocks ? 0.055f : 0.01f);
				const int32 H = M.Leg(B.RumpX, HipZ, HockX, HockZ, HindPhase, B.Hips * 1.1f);
				M.Cone(V3(B.RumpX, Y * 0.9f, HipZ), V3(B.RumpX + (B.bHocks ? 0.035f : 0.01f), Y, StifleZ), B.Thigh, B.Thigh * 0.66f, B.Coat, 0.045f, H, 0.8f);
				M.Cone(V3(B.RumpX + (B.bHocks ? 0.03f : 0.01f), Y, StifleZ), V3(HockX, Y, HockZ), B.Thigh * 0.6f, B.Leg * 1.1f, B.Coat, 0.025f, H, 0.85f);
				M.Cone(V3(HockX, Y, HockZ), V3(HockX + 0.02f, Y, B.Leg * 2.2f), B.Leg * 1.1f, B.Leg * 0.85f, B.Points, 0.012f, H);
				M.Cone(V3(HockX + 0.022f, Y, B.Leg * 2.0f), V3(HockX + 0.034f, Y, 0.f), B.Leg * 0.85f, B.Leg * B.Foot, B.Hoof, 0.008f, H);
			}
			if (B.TailR > 0.f)
			{
				const V2 Root(B.RumpX - B.Hips * 0.85f, B.Rump - B.Hips * 0.45f);
				const int32 T = M.Swing(Root, 0.25f, 0.035f, 2.f);
				const V3 A(Root.X, 0, Root.Y), E(B.TailEnd.X, 0, B.TailEnd.Y), Mid = (A + E) * 0.5f + V3(-0.02f, 0, 0.03f);
				M.Cone(A, Mid, B.TailR * 0.8f, B.TailR, B.Coat, 0.02f, T);
				M.Cone(Mid, E, B.TailR, B.TailR * 0.5f, B.Points, 0.02f, T);
			}
			const Rgb Under = B.Under;
			const float Line = B.Withers - B.Chest * 1.3f, Depth = B.Chest * 0.7f;
			const float LegTop = (B.Withers - B.Chest * 2.f) * 0.85f;
			M.Paint = [Under, Line, Depth, LegTop](const V3& P, const V3& N, Rgb& C)
			{
				// Lighter belly, darker spine, a coat that is never one flat colour.
				if (P.Z > LegTop) C = FMath::Lerp(C, Under, 0.75f * Smooth01((Line - P.Z) / Depth) * Smooth01(0.3f - N.Z));
				const float Shade = 0.82f + 0.36f * Grain(P * 22.f) * (0.7f + 0.6f * Grain(V3(P.X * 60.f, P.Y * 60.f, P.Z * 25.f)));
				const float A = C.A;
				C *= Shade * (1.f - 0.18f * Smooth01(N.Z * 1.4f - 0.4f));
				C.A = A;
			};
		}

		/** Long hair hanging from the flanks: strands down the body, deeper below Top. */
		void Shag(FBody& M, float Top, float Bottom, float Depth)
		{
			M.Hair = [Top, Bottom, Depth](const V3& P)
			{
				const float Where = Smooth01((Top - P.Z) / 0.15f) * Smooth01((P.Z - Bottom) / 0.04f);
				const float Strand = Grain(V3(P.X * 70.f, P.Y * 70.f, P.Z * 9.f));
				const float Lock = Grain(V3(P.X * 24.f + 7.f, P.Y * 24.f, P.Z * 5.f));
				return Depth * ((0.25f + 0.75f * Where) * (0.65f * Strand + 0.6f * Lock) - 0.3f);
			};
		}

		void CurvedHorn(FBody& M, TArrayView<const V3> Path, float R, Rgb C)
		{
			for (float S : Sides)
			for (int32 i = 0; i + 1 < Path.Num(); ++i)
			{
				const V3 F(1, S, 1);
				const float A = 1.f - float(i) / (Path.Num() - 1), B = 1.f - float(i + 1) / (Path.Num() - 1);
				M.Cone(Path[i] * F, Path[i + 1] * F, R * (0.18f + 0.82f * A), R * (0.18f + 0.82f * B), C, 0.004f);
			}
		}

		void Elephantine(FBody& M, bool bMammoth)
		{
			FBeast B;
			B.Withers = 0.56f; B.Rump = bMammoth ? 0.49f : 0.54f;
			B.ChestX = 0.12f; B.RumpX = -0.26f;
			B.Chest = 0.165f; B.Waist = 0.175f; B.Hips = 0.15f; B.Flat = 0.80f;
			B.Poll = V2(0.30f, bMammoth ? 0.60f : 0.55f); B.Nose = V2(0.40f, 0.43f);
			B.NeckR = 0.13f; B.NeckTop = 0.10f; B.Skull = 0.095f; B.Muzzle = 0.05f;
			B.Leg = 0.044f; B.Thigh = 0.085f; B.Foot = 1.12f; B.EarLength = 0.f; B.bHocks = false; B.Stance = 0.66f;
			B.TailEnd = V2(-0.42f, 0.24f); B.TailR = 0.009f;
			B.Coat = bMammoth ? Rgb(0.075f, 0.036f, 0.017f, 0.05f) : Rgb(0.115f, 0.105f, 0.095f, 0.08f);
			B.Under = B.Coat * 0.85f; B.Points = B.Coat * 0.9f; B.Hoof = bMammoth ? B.Coat : Rgb(0.10f, 0.09f, 0.08f, 0.1f);
			Beast(M, B);
			const V3 Head(0.34f, 0, 0.52f);
			M.Ball(Head + V3(-0.02f, 0, bMammoth ? 0.09f : 0.05f), V3(0.075f, 0.075f, bMammoth ? 0.085f : 0.07f), B.Coat, 0.05f);
			const int32 T = M.Swing(V2(0.42f, 0.45f), 0.35f, 0.045f, 1.5f);
			const V3 Path[] = { V3(0.40f, 0, 0.46f), V3(0.455f, 0, 0.33f), V3(0.465f, 0, 0.20f), V3(0.455f, 0, 0.10f), V3(0.485f, 0, 0.055f) };
			const float R[] = { 0.052f, 0.038f, 0.029f, 0.022f, 0.016f };
			for (int32 i = 0; i < 4; ++i) M.Cone(Path[i], Path[i + 1], R[i], R[i + 1], B.Coat * (1.f - 0.04f * i), 0.02f, i == 0 ? NoLimb : T);
			if (bMammoth)
			{
				const V3 Tusk[] = { V3(0.40f, 0.05f, 0.42f), V3(0.47f, 0.085f, 0.30f), V3(0.56f, 0.115f, 0.23f), V3(0.66f, 0.10f, 0.24f), V3(0.71f, 0.055f, 0.31f), V3(0.70f, 0.02f, 0.37f) };
				CurvedHorn(M, Tusk, 0.021f, Ivory);
				for (float S : Sides) M.Ball(V3(0.255f, S * 0.115f, 0.55f), V3(0.045f, 0.018f, 0.055f), B.Coat, 0.015f);
				// A coat down to the knees.
				M.Cone(V3(0.14f, 0, 0.34f), V3(-0.26f, 0, 0.31f), 0.14f, 0.135f, B.Coat * 0.8f, 0.06f, NoLimb, 0.92f);
				Shag(M, 0.50f, 0.10f, 0.022f);
			}
			else
			{
				const V3 Tusk[] = { V3(0.405f, 0.05f, 0.42f), V3(0.45f, 0.075f, 0.35f), V3(0.51f, 0.085f, 0.315f), V3(0.57f, 0.075f, 0.32f) };
				CurvedHorn(M, Tusk, 0.015f, Ivory);
				for (float S : Sides)
				{
					// Ears like sails, spread backwards from the skull.
					M.Upright(V3(0.275f, S * 0.100f, 0.53f), S, 0.22f, { V2(0.02f, 0.09f), V2(-0.06f, 0.115f), V2(-0.145f, 0.09f), V2(-0.175f, 0.0f), V2(-0.135f, -0.12f), V2(-0.06f, -0.185f), V2(0.0f, -0.08f) }, B.Coat * 0.95f, 0.02f);
				}
				M.Hair = [](const V3& P) { return 0.0035f * (Grain(V3(P.X * 45.f, P.Y * 45.f, P.Z * 60.f)) - 0.5f) + 0.002f * (Grain(P * 110.f) - 0.5f); };
			}
		}

		/** Patches: how near P is to the border between two of them, 0 on it (cells of the noise, two nearest seeds). */
		float Patches(const V3& P, float* Which = nullptr)
		{
			const int32 X = FMath::FloorToInt32(P.X), Y = FMath::FloorToInt32(P.Y), Z = FMath::FloorToInt32(P.Z);
			float First = 9.f, Second = 9.f;
			for (int32 i = -1; i <= 1; ++i)
			for (int32 j = -1; j <= 1; ++j)
			for (int32 k = -1; k <= 1; ++k)
			{
				const int32 A = X + i, B = Y + j, C = Z + k;
				const V3 Seed(A + Hash3(A, B, C), B + Hash3(A + 57, B, C), C + Hash3(A, B + 91, C));
				const float D = (Seed - P).Size();
				if (D < First) { Second = First; First = D; if (Which) *Which = Hash3(A, B, C + 33); }
				else if (D < Second) Second = D;
			}
			return Second - First;
		}

		/** Paints over what a body already has. */
		void Over(FBody& M, TFunction<void(const V3&, const V3&, Rgb&)> More)
		{
			const TFunction<void(const V3&, const V3&, Rgb&)> Base = M.Paint;
			M.Paint = [Base, More](const V3& P, const V3& N, Rgb& C)
			{
				if (Base) Base(P, N, C);
				if (C.A < 0.9f) More(P, N, C);   // eyes stay as they are
			};
		}

		void Fur(FBody& M, float Depth, float From)
		{
			M.Hair = [Depth, From](const V3& P) { return Depth * Smooth01((P.Z - From) / 0.12f) * (Grain(V3(P.X * 34.f, P.Y * 85.f, (P.Z + P.X * 0.35f) * 85.f)) - 0.45f); };
		}

		bool NewLandBody(FBody& M, const FString& Name)
		{
			FBeast B;
			if (Name == TEXT("Zebra"))
			{
				B.Withers = 0.59f; B.Rump = 0.59f; B.ChestX = 0.12f; B.RumpX = -0.27f; B.Chest = 0.122f; B.Waist = 0.120f; B.Hips = 0.120f; B.Flat = 0.76f;
				B.Poll = V2(0.325f, 0.78f); B.Nose = V2(0.455f, 0.60f); B.NeckR = 0.092f; B.NeckTop = 0.052f; B.Skull = 0.050f; B.Muzzle = 0.029f;
				B.Leg = 0.0215f; B.Thigh = 0.082f; B.EarLength = 0.065f; B.EarWidth = 0.016f; B.TailEnd = V2(-0.42f, 0.24f); B.TailR = 0.014f;
				const Rgb W(0.62f, 0.60f, 0.55f, 0.15f), D(0.022f, 0.018f, 0.016f, 0.15f);
				B.Coat = B.Under = B.Points = W; B.Hoof = D;
				Beast(M, B);
				M.Cone(V3(0.315f, 0, 0.845f), V3(0.20f, 0, 0.725f), 0.013f, 0.020f, W, 0.010f, NoLimb, 0.55f);
				M.Cone(V3(0.20f, 0, 0.725f), V3(0.10f, 0, 0.625f), 0.020f, 0.012f, W, 0.010f, NoLimb, 0.55f);
				Over(M, [D](const V3& P, const V3& N, Rgb& C)
				{
					// Upright on the flanks, lying on the legs and the croup, across the neck and the face.
					const float Wild = 0.9f * (Grain(P * 9.f) - 0.5f);
					const float Neck = Smooth01((P.X - 0.15f) / 0.06f) * Smooth01((P.Z - 0.55f) / 0.06f);
					const float Legs = Smooth01((0.36f - P.Z) / 0.05f), Croup = Smooth01((-0.17f - P.X) / 0.08f);
					const float Flank = P.X * 95.f + Wild * 2.f;
					const float Lying = P.Z * 105.f + P.X * 28.f + Wild;
					const float Cross = (P.X * 0.72f + P.Z * 0.70f) * 120.f + Wild;
					float Wave = FMath::Lerp(FMath::Sin(Flank), FMath::Sin(Cross), Neck);
					Wave = FMath::Lerp(Wave, FMath::Sin(P.Z * 78.f - P.X * 46.f + Wild), Croup * (1.f - Neck));
					Wave = FMath::Lerp(Wave, FMath::Sin(Lying), Legs);
					const float Belly = Smooth01((0.40f - P.Z) / 0.04f) * Smooth01(-N.Z * 2.f) * (1.f - Legs);
					float Dark = Smooth01(0.5f + Wave * 2.2f) * (1.f - Belly);
					Dark = FMath::Max(Dark, Smooth01((P.X - 0.425f) / 0.02f) * (P.Z > 0.5f ? 1.f : 0.f));
					C = FMath::Lerp(C, D, Dark);
				});
				return true;
			}
			if (Name == TEXT("Giraffe"))
			{
				B.Withers = 1.02f; B.Rump = 0.86f; B.ChestX = 0.12f; B.RumpX = -0.25f; B.Chest = 0.155f; B.Waist = 0.130f; B.Hips = 0.118f; B.Flat = 0.68f;
				B.Poll = V2(0.40f, 1.545f); B.Nose = V2(0.545f, 1.455f); B.NeckR = 0.105f; B.NeckTop = 0.043f; B.Skull = 0.044f; B.Muzzle = 0.026f;
				B.Leg = 0.0265f; B.Thigh = 0.080f; B.EarLength = 0.062f; B.EarWidth = 0.014f; B.TailEnd = V2(-0.37f, 0.42f); B.TailR = 0.010f;
				const Rgb Cream(0.52f, 0.40f, 0.25f, 0.1f);
				B.Coat = B.Points = Cream; B.Under = Rgb(0.60f, 0.52f, 0.40f, 0.1f);
				Beast(M, B);
				for (float S : Sides)
				{
					M.Cone(V3(0.395f, S * 0.020f, 1.575f), V3(0.378f, S * 0.026f, 1.640f), 0.0095f, 0.0085f, Cream * 0.7f, 0.010f);
					M.Ball(V3(0.377f, S * 0.026f, 1.645f), V3(0.0125f), Black, 0.006f);
				}
				M.Cone(V3(0.365f, 0, 1.555f), V3(0.13f, 0, 1.04f), 0.013f, 0.016f, Rgb(0.13f, 0.055f, 0.022f, 0.1f), 0.012f, NoLimb, 0.6f);
				Over(M, [](const V3& P, const V3& N, Rgb& C)
				{
					if (P.X > 0.41f && P.Z > 1.3f) { C *= 0.9f; return; }
					float Which = 0.f;
					const float Up = Smooth01((P.Z - 1.05f) / 0.2f);
					const float Edge = Patches(P * V3(11.5f, 11.5f, 10.f) * (1.f + 0.35f * Up) + V3(0.3f * Grain(P * 30.f)), &Which);
					const float Legs = Smooth01((P.Z - 0.34f) / 0.16f);
					const Rgb Spot = FMath::Lerp(Rgb(0.165f, 0.062f, 0.020f, 0.1f), Rgb(0.26f, 0.105f, 0.034f, 0.1f), Which);
					C = FMath::Lerp(C, Spot, Smooth01((Edge - 0.10f) / 0.07f) * Legs * Smooth01(N.Z + 1.25f));
				});
				return true;
			}
			if (Name == TEXT("Gazelle"))
			{
				B.Withers = 0.60f; B.Rump = 0.62f; B.ChestX = 0.13f; B.RumpX = -0.25f; B.Chest = 0.098f; B.Waist = 0.084f; B.Hips = 0.096f; B.Flat = 0.70f;
				B.Poll = V2(0.30f, 0.86f); B.Nose = V2(0.435f, 0.785f); B.NeckR = 0.060f; B.NeckTop = 0.035f; B.Skull = 0.040f; B.Muzzle = 0.018f;
				B.Leg = 0.0138f; B.Thigh = 0.070f; B.EarLength = 0.095f; B.EarWidth = 0.018f; B.TailEnd = V2(-0.375f, 0.45f); B.TailR = 0.010f;
				B.Coat = Rgb(0.33f, 0.165f, 0.062f, 0.15f); B.Under = Rgb(0.66f, 0.62f, 0.55f, 0.1f); B.Points = Rgb(0.36f, 0.20f, 0.09f, 0.1f);
				Beast(M, B);
				const V3 H[] = { V3(0.310f, 0.018f, 0.895f), V3(0.285f, 0.034f, 0.965f), V3(0.245f, 0.058f, 1.03f), V3(0.225f, 0.066f, 1.09f), V3(0.240f, 0.050f, 1.14f) };
				CurvedHorn(M, H, 0.0125f, Horn * 0.5f);
				M.Ridges = [](const V3& P) { return P.Z > 0.915f && P.Z < 1.09f && P.X < 0.33f ? 0.0022f * FMath::Sin((P.Z - P.X * 0.4f) * 330.f) : 0.f; };
				Over(M, [](const V3& P, const V3& N, Rgb& C)
				{
					// A dark band between the fawn flank and the white belly, a white rump, a striped face.
					if (P.X < 0.20f && P.X > -0.24f && P.Z > 0.38f)
					{
						const float Z = P.Z - 0.455f - 0.05f * P.X;
						C = FMath::Lerp(C, Rgb(0.055f, 0.026f, 0.014f, 0.1f), Smooth01((0.021f - FMath::Abs(Z)) / 0.010f) * Smooth01((FMath::Abs(N.Y) - 0.2f) / 0.3f));
						if (Z < -0.015f) C = FMath::Lerp(C, Rgb(0.68f, 0.65f, 0.60f, 0.1f), Smooth01((-0.015f - Z) / 0.012f));
					}
					if (P.X < -0.30f && P.Z > 0.42f) C = FMath::Lerp(C, Rgb(0.68f, 0.65f, 0.60f, 0.1f), Smooth01((-0.30f - P.X) / 0.02f));
					if (P.X > 0.315f && P.Z > 0.76f && P.Z < 0.89f)
					{
						const float Down = P.Z - (0.845f - (P.X - 0.33f) * 0.6f);
						C = FMath::Lerp(C, Rgb(0.05f, 0.024f, 0.013f, 0.1f), 0.8f * Smooth01((0.007f - FMath::Abs(Down + 0.012f)) / 0.005f));
						C = FMath::Lerp(C, Rgb(0.64f, 0.60f, 0.54f, 0.1f), 0.8f * Smooth01((0.006f - FMath::Abs(Down - 0.004f)) / 0.005f));
					}
				});
				return true;
			}
			if (Name == TEXT("Reindeer"))
			{
				B.Withers = 0.56f; B.Rump = 0.55f; B.ChestX = 0.14f; B.RumpX = -0.28f; B.Chest = 0.130f; B.Waist = 0.115f; B.Hips = 0.112f; B.Flat = 0.74f;
				B.Poll = V2(0.345f, 0.655f); B.Nose = V2(0.495f, 0.555f); B.NeckR = 0.098f; B.NeckTop = 0.056f; B.Skull = 0.046f; B.Muzzle = 0.030f;
				B.Leg = 0.0205f; B.Thigh = 0.078f; B.Foot = 1.55f; B.EarLength = 0.050f; B.EarWidth = 0.016f; B.TailEnd = V2(-0.415f, 0.44f); B.TailR = 0.018f;
				B.Coat = Rgb(0.125f, 0.092f, 0.066f, 0.08f); B.Under = Rgb(0.34f, 0.30f, 0.25f, 0.08f); B.Points = Rgb(0.080f, 0.056f, 0.040f, 0.08f);
				Beast(M, B);
				const Rgb A(0.21f, 0.155f, 0.10f, 0.2f);
				const V3 Beam[] = { V3(0.335f, 0.024f, 0.705f), V3(0.265f, 0.095f, 0.785f), V3(0.215f, 0.155f, 0.895f), V3(0.245f, 0.175f, 1.01f), V3(0.325f, 0.150f, 1.09f) };
				CurvedHorn(M, Beam, 0.0135f, A);
				const V3 Brow[] = { V3(0.330f, 0.026f, 0.715f), V3(0.405f, 0.030f, 0.755f), V3(0.455f, 0.018f, 0.735f) };
				CurvedHorn(M, Brow, 0.0095f, A);
				const V3 Bez[] = { V3(0.290f, 0.070f, 0.755f), V3(0.350f, 0.105f, 0.825f), V3(0.405f, 0.105f, 0.855f) };
				CurvedHorn(M, Bez, 0.009f, A);
				const V3 Top[] = { V3(0.225f, 0.170f, 0.965f), V3(0.185f, 0.200f, 1.03f), V3(0.195f, 0.205f, 1.08f) };
				CurvedHorn(M, Top, 0.009f, A);
				// The pale mane hangs under the neck.
				M.Cone(V3(0.32f, 0, 0.565f), V3(0.215f, 0, 0.405f), 0.045f, 0.060f, Rgb(0.44f, 0.41f, 0.36f, 0.05f), 0.035f, NoLimb, 0.7f);
				Fur(M, 0.012f, 0.24f);
				Over(M, [](const V3& P, const V3& N, Rgb& C) { if (P.Z < 0.80f) C = FMath::Lerp(C, Rgb(0.46f, 0.43f, 0.38f, 0.05f), 0.8f * Smooth01((P.X - 0.17f) / 0.05f) * Smooth01((0.33f - P.X) / 0.04f) * Smooth01((P.Z - 0.34f) / 0.05f)); });
				return true;
			}
			if (Name == TEXT("Bison"))
			{
				B.Withers = 0.60f; B.Rump = 0.48f; B.ChestX = 0.11f; B.RumpX = -0.29f; B.Chest = 0.175f; B.Waist = 0.130f; B.Hips = 0.118f; B.Flat = 0.68f;
				B.Poll = V2(0.345f, 0.44f); B.Nose = V2(0.450f, 0.265f); B.NeckR = 0.135f; B.NeckTop = 0.090f; B.Skull = 0.075f; B.Muzzle = 0.044f;
				B.Leg = 0.0265f; B.Thigh = 0.080f; B.EarLength = 0.045f; B.EarWidth = 0.014f; B.TailEnd = V2(-0.435f, 0.20f); B.TailR = 0.011f;
				B.Coat = Rgb(0.092f, 0.050f, 0.026f, 0.06f); B.Under = Rgb(0.070f, 0.038f, 0.020f, 0.06f); B.Points = Rgb(0.026f, 0.016f, 0.011f, 0.06f);
				Beast(M, B);
				M.Ball(V3(0.10f, 0, 0.565f), V3(0.135f, 0.075f, 0.100f), B.Coat, 0.07f);
				M.Cone(V3(0.37f, 0, 0.335f), V3(0.36f, 0, 0.185f), 0.045f, 0.012f, B.Points, 0.030f, NoLimb, 0.7f);
				const V3 H[] = { V3(0.335f, 0.060f, 0.480f), V3(0.330f, 0.115f, 0.490f), V3(0.335f, 0.138f, 0.535f), V3(0.340f, 0.125f, 0.575f) };
				CurvedHorn(M, H, 0.0185f, Rgb(0.040f, 0.032f, 0.026f, 0.4f));
				// Woolly in front, short-haired behind.
				M.Hair = [](const V3& P)
				{
					const float Front = Smooth01((P.X + 0.04f) / 0.10f) * Smooth01((P.Z - 0.16f) / 0.08f);
					const float Lock = 0.6f * Grain(V3(P.X * 40.f, P.Y * 40.f, P.Z * 20.f)) + 0.5f * Grain(V3(P.X * 85.f, P.Y * 85.f, P.Z * 30.f));
					return 0.026f * Front * (Lock - 0.25f) + 0.003f * (Grain(P * 80.f) - 0.5f);
				};
				Over(M, [](const V3& P, const V3& N, Rgb& C) { C = FMath::Lerp(C, Rgb(0.030f, 0.017f, 0.011f, 0.05f), 0.75f * Smooth01((P.X - 0.16f) / 0.10f)); });
				return true;
			}
			if (Name == TEXT("Water Buffalo"))
			{
				B.Withers = 0.52f; B.Rump = 0.50f; B.ChestX = 0.13f; B.RumpX = -0.28f; B.Chest = 0.150f; B.Waist = 0.155f; B.Hips = 0.132f; B.Flat = 0.80f;
				B.Poll = V2(0.355f, 0.545f); B.Nose = V2(0.500f, 0.430f); B.NeckR = 0.105f; B.NeckTop = 0.072f; B.Skull = 0.060f; B.Muzzle = 0.042f;
				B.Leg = 0.0285f; B.Thigh = 0.082f; B.EarLength = 0.070f; B.EarWidth = 0.020f; B.TailEnd = V2(-0.425f, 0.19f); B.TailR = 0.010f;
				B.Coat = Rgb(0.040f, 0.037f, 0.036f, 0.35f); B.Under = Rgb(0.055f, 0.048f, 0.044f, 0.3f); B.Points = Rgb(0.030f, 0.027f, 0.026f, 0.3f);
				Beast(M, B);
				const V3 H[] = { V3(0.335f, 0.045f, 0.600f), V3(0.300f, 0.140f, 0.610f), V3(0.225f, 0.215f, 0.625f), V3(0.130f, 0.225f, 0.660f), V3(0.075f, 0.180f, 0.695f) };
				CurvedHorn(M, H, 0.0235f, Rgb(0.065f, 0.056f, 0.048f, 0.4f));
				M.Ridges = [](const V3& P) { return P.Z > 0.58f && FMath::Abs(P.Y) > 0.075f ? 0.0028f * FMath::Sin((FMath::Abs(P.Y) - P.X * 0.8f) * 210.f) : 0.f; };
				return true;
			}
			const bool bWolf = Name == TEXT("Grey Wolf"), bFox = Name == TEXT("Red Fox");
			if (bWolf || bFox)
			{
				B.Withers = bWolf ? 0.56f : 0.47f; B.Rump = bWolf ? 0.545f : 0.465f; B.ChestX = 0.12f; B.RumpX = -0.24f;
				B.Chest = bWolf ? 0.108f : 0.092f; B.Waist = bWolf ? 0.084f : 0.078f; B.Hips = bWolf ? 0.092f : 0.082f; B.Flat = 0.68f;
				B.Poll = bWolf ? V2(0.300f, 0.640f) : V2(0.285f, 0.560f); B.Nose = bWolf ? V2(0.465f, 0.575f) : V2(0.450f, 0.495f);
				B.NeckR = bWolf ? 0.088f : 0.068f; B.NeckTop = bWolf ? 0.066f : 0.052f; B.Skull = bWolf ? 0.060f : 0.056f; B.Muzzle = bWolf ? 0.022f : 0.014f;
				B.Leg = bWolf ? 0.0185f : 0.0150f; B.Thigh = bWolf ? 0.070f : 0.060f; B.Foot = 1.5f; B.EarLength = bWolf ? 0.066f : 0.085f; B.EarWidth = bWolf ? 0.026f : 0.030f;
				B.TailEnd = bWolf ? V2(-0.440f, 0.250f) : V2(-0.560f, 0.215f); B.TailR = bWolf ? 0.036f : 0.056f;
				B.Coat = bWolf ? Rgb(0.185f, 0.160f, 0.130f, 0.06f) : Rgb(0.42f, 0.135f, 0.032f, 0.08f);
				B.Under = bWolf ? Rgb(0.44f, 0.40f, 0.34f, 0.06f) : Rgb(0.66f, 0.62f, 0.56f, 0.06f);
				B.Points = bWolf ? Rgb(0.24f, 0.19f, 0.14f, 0.06f) : Rgb(0.022f, 0.015f, 0.012f, 0.08f);
				B.Hoof = bWolf ? B.Points * 0.7f : B.Points;
				Beast(M, B);
				M.Ball(V3(B.Nose.X + B.Muzzle * 0.7f, 0, B.Nose.Y + B.Muzzle * 0.25f), V3(B.Muzzle * 0.5f), Black, 0.004f);
				if (bFox) M.Ball(V3(-0.565f, 0, 0.205f), V3(0.038f, 0.030f, 0.030f), Rgb(0.72f, 0.70f, 0.66f, 0.05f), 0.02f);
				// The ruff.
				M.Cone(V3(0.265f, 0, B.Poll.Y - 0.055f), V3(0.185f, 0, B.Withers - 0.13f), B.NeckTop * 1.05f, B.NeckR * 0.9f, B.Under, 0.03f, NoLimb, 0.85f);
				Fur(M, bWolf ? 0.013f : 0.011f, 0.16f);
				Over(M, [bWolf](const V3& P, const V3& N, Rgb& C)
				{
					if (bWolf)
					{
						const float Saddle = Smooth01((N.Z + 0.1f) / 0.7f) * Smooth01((P.Z - 0.42f) / 0.06f) * Smooth01((0.34f - P.X) / 0.06f);
						C = FMath::Lerp(C, Rgb(0.050f, 0.044f, 0.040f, 0.06f), 0.75f * Saddle * (0.5f + 0.7f * Grain(V3(P.X * 26.f, P.Y * 60.f, P.Z * 60.f))));
						C = FMath::Lerp(C, Rgb(0.040f, 0.034f, 0.030f, 0.06f), 0.8f * Smooth01((-0.42f - P.X) / 0.04f));
					}
					else if (P.X < -0.50f && P.Z > 0.12f) C = FMath::Lerp(C, Rgb(0.72f, 0.70f, 0.66f, 0.05f), Smooth01((-0.50f - P.X) / 0.03f));
				});
				return true;
			}
			const bool bTiger = Name == TEXT("Tiger"), bLion = Name == TEXT("Lioness");
			if (bTiger || bLion)
			{
				B.Withers = 0.48f; B.Rump = 0.47f; B.ChestX = 0.14f; B.RumpX = -0.26f; B.Chest = 0.110f; B.Waist = 0.098f; B.Hips = 0.100f; B.Flat = 0.72f;
				B.Poll = V2(0.315f, 0.515f); B.Nose = V2(0.440f, 0.460f); B.NeckR = 0.088f; B.NeckTop = 0.074f; B.Skull = 0.072f; B.Muzzle = 0.040f;
				B.Leg = 0.0285f; B.Thigh = 0.082f; B.Foot = 1.42f; B.EarLength = 0.034f; B.EarWidth = 0.026f; B.TailEnd = V2(-0.540f, 0.135f); B.TailR = 0.0155f;
				B.Coat = bTiger ? Rgb(0.46f, 0.175f, 0.036f, 0.12f) : Rgb(0.36f, 0.225f, 0.105f, 0.10f);
				B.Under = bTiger ? Rgb(0.70f, 0.64f, 0.54f, 0.1f) : Rgb(0.52f, 0.41f, 0.27f, 0.1f);
				B.Points = bTiger ? Rgb(0.42f, 0.18f, 0.05f, 0.1f) : Rgb(0.34f, 0.215f, 0.105f, 0.1f); B.Hoof = B.Points;
				Beast(M, B);
				M.Ball(V3(0.470f, 0, 0.478f), V3(0.016f, 0.017f, 0.012f), Rgb(0.16f, 0.055f, 0.045f, 0.3f), 0.006f);
				for (float S : Sides) M.Ball(V3(0.445f, S * 0.020f, 0.442f), V3(0.030f, 0.024f, 0.022f), B.Under, 0.012f);
				if (bLion) M.Ball(V3(-0.545f, 0, 0.130f), V3(0.030f, 0.020f, 0.026f), Rgb(0.045f, 0.028f, 0.018f, 0.1f), 0.012f);
				Fur(M, 0.004f, 0.10f);
				if (bTiger) Over(M, [](const V3& P, const V3& N, Rgb& C)
				{
					const float Wild = Grain(V3(P.X * 11.f, P.Y * 6.f + 3.f, P.Z * 7.f)) - 0.5f;
					const float Head = Smooth01((P.X - 0.29f) / 0.04f), Tail = Smooth01((-0.37f - P.X) / 0.03f);
					const float Legs = Smooth01((0.27f - P.Z) / 0.05f) * (1.f - Tail);
					float Wave = FMath::Sin(P.X * 88.f + Wild * 9.f + P.Z * 7.f);
					Wave = FMath::Lerp(Wave, FMath::Sin(P.Z * 120.f + Wild * 5.f), Legs);
					Wave = FMath::Lerp(Wave, FMath::Sin((P.X * 0.55f + P.Z) * 150.f + Wild * 6.f), Head);
					// Stripes thin out and break towards the belly.
					const float Broken = 0.25f + 0.75f * Smooth01(0.4f - N.Z * 0.2f + 1.6f * Grain(P * 15.f) - 0.65f);
					const float Dark = Smooth01((Wave - 0.42f) * 3.4f) * Broken * (Head > 0.5f && P.X > 0.40f ? 0.f : 1.f);
					C = FMath::Lerp(C, Rgb(0.020f, 0.013f, 0.010f, 0.1f), Dark);
				});
				return true;
			}
			if (Name == TEXT("Harbour Seal"))
			{
				M.bStands = true;
				const Rgb C(0.145f, 0.135f, 0.120f, 0.55f), U(0.34f, 0.31f, 0.27f, 0.5f);
				M.bTrunkMoves = true; M.Trunk.Motion = EMotion::Heave; M.Trunk.Strength = 0.022f; M.Trunk.Wave = 1.1f; M.WaveFrom = 0.25f; M.WaveTo = -0.5f;
				M.Cone(V3(0.19f, 0, 0.150f), V3(0.00f, 0, 0.132f), 0.108f, 0.142f, C, 0.05f, NoLimb, 1.12f);
				M.Cone(V3(0.00f, 0, 0.132f), V3(-0.24f, 0, 0.098f), 0.142f, 0.094f, C, 0.05f, NoLimb, 1.12f);
				M.Cone(V3(-0.24f, 0, 0.098f), V3(-0.41f, 0, 0.050f), 0.092f, 0.038f, C, 0.05f, NoLimb, 1.1f);
				M.Cone(V3(0.19f, 0, 0.170f), V3(0.345f, 0, 0.255f), 0.100f, 0.072f, C, 0.05f);
				M.Ball(V3(0.375f, 0, 0.275f), V3(0.078f, 0.068f, 0.066f), C, 0.03f);
				M.Ball(V3(0.435f, 0, 0.258f), V3(0.042f, 0.040f, 0.034f), U, 0.022f);
				M.Ball(V3(0.474f, 0, 0.272f), V3(0.011f, 0.014f, 0.009f), Black, 0.004f);
				M.Eyes(V3(0.415f, 0.05f, 0.298f), 0.0155f);
				for (float S : Sides)
				{
					M.Sheet(V3(0.150f, S * 0.095f, 0.070f), S, -0.42f, { V2(0.035f, 0.0f), V2(0.015f, 0.075f), V2(-0.045f, 0.125f), V2(-0.075f, 0.110f), V2(-0.055f, 0.04f), V2(-0.045f, 0.0f) }, C * 0.8f, 0.014f);
					M.Sheet(V3(-0.400f, S * 0.012f, 0.045f), S, -0.1f, { V2(0.03f, 0.0f), V2(-0.035f, 0.055f), V2(-0.100f, 0.085f), V2(-0.115f, 0.050f), V2(-0.095f, 0.0f) }, C * 0.8f, 0.016f);
				}
				M.Paint = [U](const V3& P, const V3& N, Rgb& K)
				{
					if (K.A > 0.9f) return;
					K = FMath::Lerp(K, U, Smooth01((0.11f - P.Z) / 0.09f));
					K = FMath::Lerp(K, Rgb(0.032f, 0.030f, 0.028f, 0.55f), 0.85f * Smooth01(Grain(P * 30.f) * 4.f - 2.3f) * Smooth01(N.Z + 0.8f));
					K = FMath::Lerp(K, Rgb(0.42f, 0.40f, 0.36f, 0.5f), 0.55f * Smooth01(Grain(P * 21.f + V3(9.f)) * 4.f - 2.7f));
				};
				return true;
			}
			if (Name == TEXT("Emperor Penguin"))
			{
				M.bStands = true;
				const Rgb Back(0.045f, 0.050f, 0.060f, 0.3f), White(0.74f, 0.73f, 0.70f, 0.2f), Night(0.010f, 0.010f, 0.012f, 0.25f);
				M.Cone(V3(-0.020f, 0, 0.165f), V3(0.000f, 0, 0.430f), 0.128f, 0.150f, Back, 0.05f);
				M.Cone(V3(0.000f, 0, 0.430f), V3(-0.010f, 0, 0.690f), 0.150f, 0.098f, Back, 0.05f);
				M.Cone(V3(-0.010f, 0, 0.690f), V3(0.005f, 0, 0.850f), 0.088f, 0.056f, Night, 0.04f);
				M.Ball(V3(0.020f, 0, 0.895f), V3(0.066f, 0.054f, 0.056f), Night, 0.025f);
				M.Cone(V3(0.075f, 0, 0.900f), V3(0.150f, 0, 0.880f), 0.016f, 0.005f, Night, 0.010f, NoLimb, 0.7f);
				M.Eyes(V3(0.050f, 0.045f, 0.912f), 0.0070f);
				M.Cone(V3(-0.110f, 0, 0.115f), V3(-0.185f, 0, 0.030f), 0.045f, 0.012f, Back * 0.7f, 0.03f);
				for (float S : Sides)
				{
					// Flippers held along the body, webbed feet waddling under it.
					const int32 W = M.Swing(V2(0.0f, 0.66f), 0.35f, 0.012f, 0.f);
					M.Cone(V3(-0.005f, S * 0.122f, 0.645f), V3(-0.030f, S * 0.178f, 0.470f), 0.030f, 0.036f, Back, 0.022f, W, 0.42f);
					M.Cone(V3(-0.030f, S * 0.178f, 0.470f), V3(-0.045f, S * 0.172f, 0.335f), 0.036f, 0.012f, Back, 0.012f, W, 0.40f);
					const int32 F = M.Leg(0.0f, 0.13f, 0.01f, 0.06f, S > 0 ? 0.f : 0.5f, 0.08f);
					M.Cone(V3(0.000f, S * 0.062f, 0.090f), V3(0.012f, S * 0.066f, 0.030f), 0.045f, 0.026f, Back * 0.6f, 0.03f, F);
					for (int32 i = -1; i <= 1; ++i) M.Cone(V3(0.010f, S * 0.066f, 0.022f), V3(0.108f, S * 0.066f + i * 0.030f, 0.012f), 0.022f, 0.012f, Night, 0.012f, F);
				}
				M.Paint = [White, Night](const V3& P, const V3& N, Rgb& K)
				{
					if (K.A > 0.9f) return;
					const float Side = FMath::Abs(P.Y);
					if (Side < 0.150f && P.Z > 0.075f && P.Z < 0.80f)
					{
						// White shirt, gold at the collar, a black line between it and the back.
						const float Front = P.X - (0.020f + 0.25f * FMath::Max(0.f, P.Z - 0.62f));
						K = FMath::Lerp(K, Night, Smooth01((0.022f - FMath::Abs(Front + 0.012f)) / 0.012f));
						K = FMath::Lerp(K, White, Smooth01(Front / 0.012f));
						K = FMath::Lerp(K, Rgb(0.72f, 0.40f, 0.045f, 0.2f), 0.75f * Smooth01(Front / 0.012f) * Smooth01((P.Z - 0.64f) / 0.10f));
					}
					// The ear patch, and the rose line on the bill.
					const float Ear = FVector2f(P.X + 0.012f, (P.Z - 0.860f) * 0.65f).Size();
					if (Side > 0.026f) K = FMath::Lerp(K, Rgb(0.78f, 0.42f, 0.030f, 0.2f), Smooth01((0.036f - Ear) / 0.012f));
					if (P.X > 0.095f && P.Z < 0.888f && P.Z > 0.85f && Side > 0.004f) K = FMath::Lerp(K, Rgb(0.55f, 0.20f, 0.14f, 0.3f), 0.8f);
				};
				return true;
			}
			return false;
		}

		bool LandBody(FBody& M, const FString& Name)
		{
			if (NewLandBody(M, Name)) return true;
			if (Name == TEXT("Elephant")) { Elephantine(M, false); return true; }
			if (Name == TEXT("Woolly Mammoth")) { Elephantine(M, true); return true; }
			FBeast B;
			if (Name == TEXT("Wild Horse"))
			{
				B.Withers = 0.62f; B.Rump = 0.615f; B.ChestX = 0.12f; B.RumpX = -0.27f; B.Chest = 0.118f; B.Waist = 0.108f; B.Hips = 0.115f; B.Flat = 0.74f;
				B.Poll = V2(0.335f, 0.835f); B.Nose = V2(0.47f, 0.665f); B.NeckR = 0.088f; B.NeckTop = 0.048f; B.Skull = 0.048f; B.Muzzle = 0.026f;
				B.Leg = 0.0215f; B.Thigh = 0.084f; B.EarLength = 0.05f; B.EarWidth = 0.011f; B.TailEnd = V2(-0.44f, 0.22f); B.TailR = 0.03f;
				B.Coat = Rgb(0.20f, 0.085f, 0.03f, 0.25f); B.Under = Rgb(0.24f, 0.12f, 0.055f, 0.2f);
				Beast(M, B);
				const Rgb Mane(0.014f, 0.010f, 0.008f, 0.15f);
				M.Cone(V3(0.355f, 0, 0.875f), V3(0.25f, 0, 0.79f), 0.016f, 0.024f, Mane, 0.012f, NoLimb, 0.6f);
				M.Cone(V3(0.25f, 0, 0.79f), V3(0.13f, 0, 0.64f), 0.024f, 0.014f, Mane, 0.012f, NoLimb, 0.6f);
				M.Cone(V3(0.30f, 0.030f, 0.80f), V3(0.20f, 0.052f, 0.64f), 0.020f, 0.016f, Mane, 0.012f, NoLimb, 0.5f);
				M.Cone(V3(0.35f, 0, 0.865f), V3(0.385f, 0, 0.80f), 0.013f, 0.007f, Mane, 0.008f);
				return true;
			}
			if (Name == TEXT("Red Deer"))
			{
				B.Withers = 0.60f; B.Rump = 0.60f; B.ChestX = 0.14f; B.RumpX = -0.27f; B.Chest = 0.115f; B.Waist = 0.098f; B.Hips = 0.108f; B.Flat = 0.70f;
				B.Poll = V2(0.34f, 0.83f); B.Nose = V2(0.49f, 0.745f); B.NeckR = 0.082f; B.NeckTop = 0.046f; B.Skull = 0.040f; B.Muzzle = 0.020f;
				B.Leg = 0.0175f; B.Thigh = 0.076f; B.EarLength = 0.075f; B.EarWidth = 0.017f; B.TailEnd = V2(-0.405f, 0.49f); B.TailR = 0.017f;
				B.Coat = Rgb(0.19f, 0.085f, 0.033f, 0.1f); B.Under = Rgb(0.36f, 0.26f, 0.17f, 0.1f); B.Points = Rgb(0.10f, 0.06f, 0.035f, 0.1f);
				Beast(M, B);
				const Rgb A(0.20f, 0.13f, 0.075f, 0.2f);
				const V3 Beam[] = { V3(0.335f, 0.020f, 0.865f), V3(0.285f, 0.075f, 0.955f), V3(0.265f, 0.135f, 1.06f), V3(0.30f, 0.155f, 1.17f) };
				CurvedHorn(M, Beam, 0.012f, A);
				const V3 Brow[] = { V3(0.325f, 0.030f, 0.885f), V3(0.395f, 0.055f, 0.925f), V3(0.425f, 0.06f, 0.975f) };
				CurvedHorn(M, Brow, 0.008f, A);
				const V3 Bez[] = { V3(0.285f, 0.075f, 0.955f), V3(0.345f, 0.115f, 1.005f), V3(0.365f, 0.125f, 1.05f) };
				CurvedHorn(M, Bez, 0.008f, A);
				const V3 Crown[] = { V3(0.268f, 0.135f, 1.07f), V3(0.225f, 0.165f, 1.13f), V3(0.225f, 0.175f, 1.17f) };
				CurvedHorn(M, Crown, 0.008f, A);
				// The stag's ruff.
				M.Cone(V3(0.30f, 0, 0.74f), V3(0.20f, 0, 0.56f), 0.045f, 0.075f, B.Coat * 0.6f, 0.03f, NoLimb, 0.8f);
				return true;
			}
			if (Name == TEXT("Mountain Ibex"))
			{
				B.Withers = 0.60f; B.Rump = 0.60f; B.ChestX = 0.14f; B.RumpX = -0.27f; B.Chest = 0.135f; B.Waist = 0.125f; B.Hips = 0.125f; B.Flat = 0.74f;
				B.Poll = V2(0.31f, 0.76f); B.Nose = V2(0.455f, 0.665f); B.NeckR = 0.095f; B.NeckTop = 0.058f; B.Skull = 0.048f; B.Muzzle = 0.026f;
				B.Leg = 0.025f; B.Thigh = 0.083f; B.EarLength = 0.05f; B.EarWidth = 0.013f; B.TailEnd = V2(-0.42f, 0.53f); B.TailR = 0.015f;
				B.Coat = Rgb(0.17f, 0.115f, 0.07f, 0.08f); B.Under = Rgb(0.30f, 0.24f, 0.17f, 0.08f); B.Points = Rgb(0.055f, 0.035f, 0.025f, 0.1f);
				Beast(M, B);
				const V3 H[] = { V3(0.335f, 0.022f, 0.80f), V3(0.315f, 0.050f, 0.92f), V3(0.245f, 0.080f, 1.02f), V3(0.145f, 0.105f, 1.06f), V3(0.045f, 0.125f, 1.02f), V3(-0.02f, 0.135f, 0.94f) };
				CurvedHorn(M, H, 0.024f, Horn);
				M.Cone(V3(0.405f, 0, 0.655f), V3(0.385f, 0, 0.575f), 0.018f, 0.006f, B.Points, 0.012f);
				// Ridges across the horns.
				M.Ridges = [](const V3& P) { return P.Z > 0.83f || (P.X < 0.1f && P.Z > 0.78f) ? 0.004f * FMath::Sin((P.X * 0.6f - P.Z) * 170.f) : 0.f; };
				return true;
			}
			if (Name == TEXT("Camel"))
			{
				B.Withers = 0.62f; B.Rump = 0.60f; B.ChestX = 0.11f; B.RumpX = -0.26f; B.Chest = 0.125f; B.Waist = 0.115f; B.Hips = 0.098f; B.Flat = 0.76f;
				B.Poll = V2(0.42f, 0.80f); B.Nose = V2(0.55f, 0.755f); B.NeckR = 0.062f; B.NeckTop = 0.040f; B.Skull = 0.042f; B.Muzzle = 0.029f;
				B.Leg = 0.0235f; B.Thigh = 0.066f; B.Foot = 1.75f; B.EarLength = 0.026f; B.EarWidth = 0.010f; B.TailEnd = V2(-0.40f, 0.34f); B.TailR = 0.010f;
				B.Coat = Rgb(0.34f, 0.205f, 0.10f, 0.05f); B.Under = Rgb(0.38f, 0.25f, 0.14f, 0.05f); B.Points = Rgb(0.27f, 0.16f, 0.08f, 0.05f); B.Hoof = Rgb(0.20f, 0.13f, 0.07f, 0.1f);
				Beast(M, B);
				M.Cone(V3(0.20f, 0, 0.50f), V3(0.335f, 0, 0.50f), 0.070f, 0.052f, B.Coat, 0.05f, NoLimb, 0.7f);
				M.Cone(V3(0.335f, 0, 0.50f), V3(0.40f, 0, 0.64f), 0.050f, 0.044f, B.Coat, 0.04f, NoLimb, 0.75f);
				M.Cone(V3(-0.07f, 0, 0.60f), V3(-0.080f, 0, 0.725f), 0.100f, 0.048f, B.Coat * 0.85f, 0.08f, NoLimb, 0.7f);
				M.Hair = [](const V3& P) { return 0.008f * Smooth01((P.Z - 0.6f) / 0.1f) * (Grain(V3(P.X * 70.f, P.Y * 70.f, P.Z * 25.f)) - 0.3f); };
				return true;
			}
			if (Name == TEXT("Wild Yak"))
			{
				B.Withers = 0.56f; B.Rump = 0.50f; B.ChestX = 0.13f; B.RumpX = -0.28f; B.Chest = 0.155f; B.Waist = 0.14f; B.Hips = 0.13f; B.Flat = 0.80f;
				B.Poll = V2(0.35f, 0.47f); B.Nose = V2(0.47f, 0.33f); B.NeckR = 0.115f; B.NeckTop = 0.075f; B.Skull = 0.062f; B.Muzzle = 0.040f;
				B.Leg = 0.030f; B.Thigh = 0.08f; B.EarLength = 0.05f; B.EarWidth = 0.014f; B.TailEnd = V2(-0.45f, 0.16f); B.TailR = 0.045f;
				B.Coat = Rgb(0.028f, 0.018f, 0.012f, 0.05f); B.Under = Rgb(0.024f, 0.015f, 0.010f, 0.05f); B.Points = Rgb(0.030f, 0.02f, 0.014f, 0.05f);
				Beast(M, B);
				M.Ball(V3(0.13f, 0, 0.55f), V3(0.11f, 0.075f, 0.085f), B.Coat, 0.07f);
				const V3 H[] = { V3(0.335f, 0.045f, 0.525f), V3(0.34f, 0.135f, 0.535f), V3(0.375f, 0.175f, 0.60f), V3(0.365f, 0.15f, 0.675f) };
				CurvedHorn(M, H, 0.020f, Rgb(0.07f, 0.06f, 0.05f, 0.4f));
				// The fleece hangs nearly to the ground.
				M.Cone(V3(0.15f, 0, 0.28f), V3(-0.28f, 0, 0.27f), 0.125f, 0.12f, B.Coat, 0.06f, NoLimb, 0.98f);
				Shag(M, 0.46f, 0.10f, 0.030f);
				return true;
			}
			if (Name == TEXT("Wild Boar"))
			{
				B.Withers = 0.56f; B.Rump = 0.49f; B.ChestX = 0.13f; B.RumpX = -0.27f; B.Chest = 0.155f; B.Waist = 0.14f; B.Hips = 0.128f; B.Flat = 0.68f;
				B.Poll = V2(0.29f, 0.45f); B.Nose = V2(0.52f, 0.27f); B.NeckR = 0.125f; B.NeckTop = 0.088f; B.Skull = 0.078f; B.Muzzle = 0.033f;
				B.Leg = 0.025f; B.Thigh = 0.085f; B.EarLength = 0.065f; B.EarWidth = 0.022f; B.TailEnd = V2(-0.43f, 0.25f); B.TailR = 0.010f;
				B.Coat = Rgb(0.052f, 0.037f, 0.026f, 0.05f); B.Under = Rgb(0.060f, 0.045f, 0.032f, 0.05f); B.Points = Rgb(0.020f, 0.015f, 0.012f, 0.05f);
				Beast(M, B);
				const V3 T[] = { V3(0.465f, 0.026f, 0.275f), V3(0.475f, 0.052f, 0.30f), V3(0.462f, 0.055f, 0.345f) };
				CurvedHorn(M, T, 0.010f, Ivory);
				M.Cone(V3(0.26f, 0, 0.55f), V3(-0.05f, 0, 0.56f), 0.022f, 0.012f, B.Points, 0.03f, NoLimb, 0.5f);
				M.Hair = [](const V3& P) { return 0.014f * Smooth01((P.Z - 0.18f) / 0.2f) * (Grain(V3((P.X + P.Z) * 30.f, P.Y * 80.f, (P.Z - P.X * 0.3f) * 80.f)) - 0.4f); };
				return true;
			}
			if (Name == TEXT("Tapir"))
			{
				B.Withers = 0.48f; B.Rump = 0.51f; B.ChestX = 0.14f; B.RumpX = -0.27f; B.Chest = 0.140f; B.Waist = 0.148f; B.Hips = 0.140f; B.Flat = 0.78f;
				B.Poll = V2(0.33f, 0.52f); B.Nose = V2(0.49f, 0.40f); B.NeckR = 0.110f; B.NeckTop = 0.075f; B.Skull = 0.062f; B.Muzzle = 0.028f;
				B.Leg = 0.031f; B.Thigh = 0.088f; B.EarLength = 0.045f; B.EarWidth = 0.020f; B.TailR = 0.f; B.bHocks = true;
				B.Coat = Rgb(0.062f, 0.042f, 0.032f, 0.2f); B.Under = Rgb(0.085f, 0.06f, 0.046f, 0.2f); B.Points = Rgb(0.035f, 0.025f, 0.02f, 0.2f);
				Beast(M, B);
				M.Cone(V3(0.485f, 0, 0.405f), V3(0.525f, 0, 0.335f), 0.026f, 0.017f, B.Coat, 0.015f);
				M.Cone(V3(0.34f, 0, 0.59f), V3(0.18f, 0, 0.50f), 0.015f, 0.010f, Black, 0.015f);
				return true;
			}
			if (Name == TEXT("Marsh Capybara"))
			{
				B.Withers = 0.45f; B.Rump = 0.47f; B.ChestX = 0.12f; B.RumpX = -0.27f; B.Chest = 0.150f; B.Waist = 0.162f; B.Hips = 0.155f; B.Flat = 0.80f;
				B.Poll = V2(0.28f, 0.47f); B.Nose = V2(0.45f, 0.42f); B.NeckR = 0.115f; B.NeckTop = 0.085f; B.Skull = 0.080f; B.Muzzle = 0.058f;
				B.Leg = 0.027f; B.Thigh = 0.083f; B.EarLength = 0.025f; B.EarWidth = 0.016f; B.TailR = 0.f;
				B.Coat = Rgb(0.18f, 0.095f, 0.042f, 0.05f); B.Under = Rgb(0.23f, 0.145f, 0.075f, 0.05f); B.Points = Rgb(0.085f, 0.05f, 0.028f, 0.08f);
				Beast(M, B);
				M.Hair = [](const V3& P) { return 0.010f * Smooth01((P.Z - 0.16f) / 0.1f) * (Grain(V3(P.X * 28.f, P.Y * 90.f, (P.Z + P.X * 0.4f) * 90.f)) - 0.5f); };
				return true;
			}
			if (Name == TEXT("Snow Hare"))
			{
				const Rgb W(0.70f, 0.70f, 0.68f, 0.05f), G(0.55f, 0.53f, 0.50f, 0.05f), Tip(0.02f, 0.018f, 0.016f, 0.05f);
				M.Cone(V3(0.15f, 0, 0.27f), V3(-0.17f, 0, 0.27f), 0.125f, 0.175f, W, 0.06f, NoLimb, 0.80f);
				M.Cone(V3(0.17f, 0, 0.32f), V3(0.29f, 0, 0.47f), 0.095f, 0.075f, W, 0.05f, NoLimb, 0.85f);
				M.Ball(V3(0.32f, 0, 0.50f), V3(0.095f, 0.070f, 0.075f), W, 0.04f);
				M.Cone(V3(0.35f, 0, 0.49f), V3(0.425f, 0, 0.465f), 0.055f, 0.032f, W, 0.03f);
				M.Ball(V3(0.455f, 0, 0.475f), V3(0.010f, 0.012f, 0.008f), Rgb(0.10f, 0.05f, 0.045f, 0.3f), 0.006f);
				M.Eyes(V3(0.362f, 0.056f, 0.525f), 0.0165f);
				M.Ball(V3(-0.34f, 0, 0.30f), V3(0.052f, 0.050f, 0.056f), W, 0.02f);
				for (float S : Sides)
				{
					M.Cone(V3(0.265f, S * 0.030f, 0.555f), V3(0.185f, S * 0.065f, 0.76f), 0.020f, 0.028f, W, 0.012f, NoLimb, 0.6f);
					M.Cone(V3(0.185f, S * 0.065f, 0.76f), V3(0.165f, S * 0.072f, 0.835f), 0.027f, 0.010f, Tip, 0.012f, NoLimb, 0.6f);
					// Hares bound: both fore feet together, then both hind feet.
					const int32 F = M.Leg(0.16f, 0.27f, 0.17f, 0.11f, 0.5f + 0.04f * S, 0.10f);
					M.Cone(V3(0.15f, S * 0.060f, 0.22f), V3(0.175f, S * 0.058f, 0.10f), 0.048f, 0.030f, W, 0.04f, F);
					M.Cone(V3(0.175f, S * 0.058f, 0.10f), V3(0.185f, S * 0.058f, 0.025f), 0.028f, 0.024f, G, 0.02f, F);
					M.Ball(V3(0.205f, S * 0.058f, 0.022f), V3(0.042f, 0.024f, 0.022f), G, 0.02f, F);
					const int32 H = M.Leg(-0.15f, 0.28f, -0.20f, 0.09f, 0.04f * S, 0.10f);
					M.Ball(V3(-0.13f, S * 0.105f, 0.23f), V3(0.120f, 0.058f, 0.130f), W, 0.04f, H);
					M.Cone(V3(-0.07f, S * 0.115f, 0.13f), V3(-0.20f, S * 0.115f, 0.06f), 0.050f, 0.034f, W, 0.03f, H);
					M.Cone(V3(-0.20f, S * 0.115f, 0.032f), V3(-0.005f, S * 0.120f, 0.026f), 0.031f, 0.026f, G, 0.02f, H);
				}
				M.Hair = [](const V3& P) { return 0.007f * (Grain(V3(P.X * 40.f, P.Y * 85.f, P.Z * 85.f)) - 0.4f); };
				return true;
			}
			if (Name == TEXT("Fire Lizard"))
			{
				const Rgb C(0.16f, 0.028f, 0.012f, 0.3f), U(0.42f, 0.17f, 0.05f, 0.25f), D(0.018f, 0.012f, 0.010f, 0.3f);
				M.bTrunkMoves = true; M.Trunk.Motion = EMotion::Sway; M.Trunk.Strength = 0.055f; M.Trunk.Wave = 1.1f; M.WaveFrom = 0.25f; M.WaveTo = -0.5f;
				M.Cone(V3(0.22f, 0, 0.075f), V3(0.05f, 0, 0.072f), 0.036f, 0.052f, C, 0.03f, NoLimb, 1.25f);
				M.Cone(V3(0.05f, 0, 0.072f), V3(-0.12f, 0, 0.065f), 0.052f, 0.038f, C, 0.03f, NoLimb, 1.2f);
				M.Cone(V3(-0.12f, 0, 0.062f), V3(-0.32f, 0, 0.032f), 0.036f, 0.017f, C, 0.02f);
				M.Cone(V3(-0.32f, 0, 0.032f), V3(-0.50f, 0, 0.012f), 0.017f, 0.005f, D, 0.015f);
				M.Cone(V3(0.22f, 0, 0.080f), V3(0.32f, 0, 0.095f), 0.034f, 0.038f, C, 0.02f, NoLimb, 1.25f);
				M.Cone(V3(0.33f, 0, 0.095f), V3(0.42f, 0, 0.082f), 0.037f, 0.017f, C, 0.02f, NoLimb, 1.25f);
				M.Eyes(V3(0.352f, 0.034f, 0.114f), 0.0085f);
				for (float S : Sides)
				for (int32 i = 0; i < 2; ++i)
				{
					const float X = i == 0 ? 0.15f : -0.09f;
					const int32 L = M.Leg(X, 0.07f, X, 0.02f, (i == 0) == (S > 0) ? 0.f : 0.5f, 0.05f);
					const V3 Elbow(X + (i == 0 ? -0.015f : 0.025f), S * 0.125f, 0.070f), Foot(X + (i == 0 ? 0.035f : -0.015f), S * 0.145f, 0.010f);
					M.Cone(V3(X, S * 0.04f, 0.065f), Elbow, 0.022f, 0.016f, C, 0.015f, L);
					M.Cone(Elbow, Foot, 0.015f, 0.010f, C, 0.01f, L);
					for (int32 t = -1; t <= 1; ++t) M.Cone(Foot, Foot + V3(0.035f, S * 0.004f + t * 0.016f, -0.004f), 0.007f, 0.004f, D, 0.005f, L);
				}
				M.Hair = [](const V3& P)
				{
					const float Crest = FMath::Abs(P.Y) < 0.012f && P.X < 0.3f ? 0.016f * FMath::Max(0.f, FMath::Sin(P.X * 190.f)) * (1.f - FMath::Abs(P.Y) / 0.012f) * Smooth01((P.Z - 0.06f) / 0.03f) : 0.f;
					return Crest + 0.0025f * (Grain(P * 130.f) - 0.5f);
				};
				M.Paint = [U, D](const V3& P, const V3& N, Rgb& K)
				{
					K = FMath::Lerp(K, U, Smooth01(-N.Z * 1.5f));
					const float Band = Smooth01(FMath::Sin(P.X * 42.f + 2.5f * Grain(P * 16.f)) * 2.f - 0.5f) * Smooth01(N.Z + 0.4f);
					K = FMath::Lerp(K, D, 0.85f * Band);
					K = FMath::Lerp(K, Rgb(0.75f, 0.22f, 0.02f, 0.35f), 0.8f * Smooth01(Grain(P * 60.f) * 4.f - 3.0f));
				};
				return true;
			}
			return false;
		}

		// ---- Armoured animals --------------------------------------------------------------------------------------

		void Crab(FBody& M, Rgb Shell, Rgb Limb, float Reach)
		{
			M.Ball(V3(0, 0, 0.16f), V3(0.165f, 0.235f, 0.085f), Shell, 0.02f);
			M.Ball(V3(0.02f, 0, 0.13f), V3(0.145f, 0.20f, 0.070f), FMath::Lerp(Shell, Rgb(0.5f, 0.4f, 0.3f, 0.3f), 0.6f), 0.02f);
			for (float S : Sides)
			{
				M.Cone(V3(0.145f, S * 0.055f, 0.19f), V3(0.175f, S * 0.062f, 0.245f), 0.010f, 0.010f, Limb, 0.006f);
				M.Ball(V3(0.177f, S * 0.063f, 0.255f), V3(0.018f), Rgb(0.006f, 0.005f, 0.004f, 1.f), 0.003f);
				for (int32 i = 0; i < 4; ++i)
				{
					const float A = 0.45f - 0.42f * i;
					const V3 Out(FMath::Sin(A), S * FMath::Cos(A), 0);
					const int32 L = M.Leg(Out.X * 0.15f, 0.16f, Out.X * 0.3f, 0.05f, 0.25f * i + (S > 0 ? 0.f : 0.5f), 0.14f);
					const V3 Root = Out * 0.17f + V3(0, 0, 0.14f), Knee = Out * (0.20f + 0.16f * Reach) + V3(0, 0, 0.245f), Shin = Out * (0.22f + 0.24f * Reach) + V3(0, 0, 0.13f), Tip = Out * (0.22f + 0.28f * Reach) + V3(0, 0, 0.004f);
					M.Cone(Root, Knee, 0.026f, 0.021f, Limb, 0.01f, L);
					M.Cone(Knee, Shin, 0.020f, 0.016f, Limb, 0.006f, L);
					M.Cone(Shin, Tip, 0.015f, 0.004f, Limb * 0.8f, 0.006f, L);
				}
				const V3 Elbow(0.20f, S * 0.27f, 0.17f), Wrist(0.31f, S * 0.19f, 0.15f);
				M.Cone(V3(0.10f, S * 0.15f, 0.14f), Elbow, 0.030f, 0.032f, Limb, 0.012f);
				M.Cone(Elbow, Wrist, 0.033f, 0.034f, Limb, 0.010f);
				const float Big = S > 0 ? 1.15f : 0.95f;
				M.Ball(Wrist + V3(0.055f, -S * 0.02f, 0), V3(0.078f, 0.045f, 0.052f) * Big, Shell, 0.012f);
				M.Cone(Wrist + V3(0.105f, -S * 0.045f, 0.018f), Wrist + V3(0.20f, -S * 0.075f, 0.008f), 0.025f * Big, 0.007f, Shell * 1.1f, 0.010f);
				M.Cone(Wrist + V3(0.105f, -S * 0.015f, -0.018f), Wrist + V3(0.19f, -S * 0.060f, -0.016f), 0.021f * Big, 0.006f, Shell * 0.9f, 0.006f);
			}
			M.Hair = [](const V3& P) { return 0.006f * (Grain(P * 45.f) - 0.5f) * Smooth01((P.Z - 0.15f) / 0.06f); };
			M.Paint = [](const V3& P, const V3& N, Rgb& C) { const float A = C.A; C *= 0.75f + 0.5f * Grain(P * 26.f); C.A = A; };
		}

		void Scorpion(FBody& M)
		{
			const Rgb C(0.17f, 0.095f, 0.028f, 0.5f), D(0.055f, 0.028f, 0.012f, 0.5f);
			M.Cone(V3(0.16f, 0, 0.075f), V3(0.05f, 0, 0.080f), 0.040f, 0.050f, D, 0.012f, NoLimb, 1.3f);
			for (int32 i = 0; i < 6; ++i) M.Ball(V3(0.02f - 0.042f * i, 0, 0.080f), V3(0.030f, 0.070f - 0.005f * i, 0.040f - 0.002f * i), i % 2 ? C : D, 0.008f);
			const V3 Tail[] = { V3(-0.22f, 0, 0.085f), V3(-0.33f, 0, 0.13f), V3(-0.40f, 0, 0.22f), V3(-0.39f, 0, 0.32f), V3(-0.31f, 0, 0.39f), V3(-0.215f, 0, 0.385f) };
			for (int32 i = 0; i + 1 < UE_ARRAY_COUNT(Tail); ++i)
			{
				M.Cone(FMath::Lerp(Tail[i], Tail[i + 1], 0.12f), FMath::Lerp(Tail[i], Tail[i + 1], 0.88f), 0.026f - 0.001f * i, 0.028f - 0.001f * i, C, 0.004f);
			}
			M.Ball(V3(-0.19f, 0, 0.375f), V3(0.036f, 0.027f, 0.028f), D, 0.006f);
			M.Cone(V3(-0.165f, 0, 0.370f), V3(-0.125f, 0, 0.325f), 0.013f, 0.003f, D, 0.008f);
			for (float S : Sides)
			{
				M.Ball(V3(0.150f, S * 0.012f, 0.118f), V3(0.008f), Rgb(0.004f, 0.004f, 0.004f, 1.f), 0.002f);
				for (int32 i = 0; i < 4; ++i)
				{
					const float A = 0.75f - 0.47f * i;
					const V3 Out(FMath::Sin(A), S * FMath::Cos(A), 0), Root(0.13f - 0.035f * i, S * 0.05f, 0.07f);
					const int32 L = M.Leg(Root.X, 0.07f, Root.X, 0.03f, 0.25f * i + (S > 0 ? 0.f : 0.5f), 0.06f);
					M.Cone(Root, Root + Out * 0.10f + V3(0, 0, 0.055f), 0.015f, 0.011f, C, 0.006f, L);
					M.Cone(Root + Out * 0.10f + V3(0, 0, 0.055f), Root + Out * 0.20f + V3(0, 0, -0.066f), 0.011f, 0.004f, C, 0.004f, L);
				}
				const V3 E(0.235f, S * 0.155f, 0.10f), W(0.335f, S * 0.115f, 0.085f);
				M.Cone(V3(0.15f, S * 0.05f, 0.075f), E, 0.015f, 0.018f, C, 0.008f);
				M.Cone(E, W, 0.018f, 0.020f, C, 0.006f);
				M.Ball(W + V3(0.045f, -S * 0.004f, 0), V3(0.056f, 0.030f, 0.030f), D, 0.010f);
				M.Cone(W + V3(0.085f, S * 0.010f, 0), W + V3(0.165f, -S * 0.012f, 0), 0.013f, 0.003f, D, 0.008f);
				M.Cone(W + V3(0.085f, -S * 0.018f, 0), W + V3(0.155f, -S * 0.026f, 0), 0.011f, 0.003f, D, 0.005f);
			}
		}

		void Locust(FBody& M)
		{
			const Rgb C(0.20f, 0.23f, 0.045f, 0.35f), B(0.15f, 0.09f, 0.035f, 0.3f), W(0.30f, 0.24f, 0.13f, 0.3f);
			M.Cone(V3(0.24f, 0, 0.21f), V3(0.10f, 0, 0.22f), 0.066f, 0.080f, C, 0.02f, NoLimb, 0.8f);
			M.Ball(V3(0.345f, 0, 0.20f), V3(0.066f, 0.058f, 0.085f), C, 0.012f);
			M.Cone(V3(0.10f, 0, 0.21f), V3(-0.36f, 0, 0.165f), 0.066f, 0.026f, B, 0.02f, NoLimb, 0.85f);
			for (float S : Sides)
			{
				M.Ball(V3(0.365f, S * 0.048f, 0.238f), V3(0.024f, 0.016f, 0.032f), Rgb(0.03f, 0.012f, 0.008f, 1.f), 0.003f);
				M.Cone(V3(0.385f, S * 0.02f, 0.27f), V3(0.50f, S * 0.07f, 0.36f), 0.006f, 0.003f, B, 0.004f);
				M.Upright(V3(0.12f, S * 0.062f, 0.22f), S, 0.f, { V2(0.03f, 0.055f), V2(-0.30f, 0.045f), V2(-0.56f, 0.0f), V2(-0.50f, -0.035f), V2(-0.20f, -0.03f), V2(0.02f, -0.01f) }, W, 0.010f);
				const int32 H = M.Leg(0.02f, 0.18f, -0.2f, 0.30f, S > 0 ? 0.f : 0.5f, 0.2f);
				M.Cone(V3(0.02f, S * 0.085f, 0.17f), V3(-0.22f, S * 0.12f, 0.375f), 0.038f, 0.014f, C, 0.010f, H);
				M.Cone(V3(-0.22f, S * 0.12f, 0.375f), V3(-0.30f, S * 0.125f, 0.015f), 0.012f, 0.008f, B, 0.006f, H);
				M.Cone(V3(-0.30f, S * 0.125f, 0.012f), V3(-0.24f, S * 0.13f, 0.008f), 0.008f, 0.005f, B, 0.004f, H);
				for (int32 i = 0; i < 2; ++i)
				{
					const float X = i ? 0.12f : 0.22f;
					const int32 L = M.Leg(X, 0.16f, X, 0.08f, 0.5f * i + (S > 0 ? 0.25f : 0.75f), 0.1f);
					M.Cone(V3(X, S * 0.05f, 0.155f), V3(X + 0.03f, S * 0.13f, 0.175f), 0.013f, 0.010f, C, 0.006f, L);
					M.Cone(V3(X + 0.03f, S * 0.13f, 0.175f), V3(X + 0.05f, S * 0.16f, 0.006f), 0.009f, 0.005f, B, 0.004f, L);
				}
			}
			M.Paint = [](const V3& P, const V3& N, Rgb& K) { const float A = K.A; K *= 0.6f + 0.8f * Grain(P * 38.f); K.A = A; };
		}

		void Isopod(FBody& M)
		{
			M.bStands = true;
			const Rgb C(0.36f, 0.30f, 0.27f, 0.45f), D(0.24f, 0.19f, 0.17f, 0.45f);
			for (int32 i = 0; i < 10; ++i)
			{
				const float T = i / 9.f, X = 0.34f - 0.68f * T;
				const float W = 0.205f * FMath::Sqrt(FMath::Max(0.1f, 1.f - FMath::Square((T - 0.45f) * 1.55f)));
				M.Ball(V3(X, 0, 0.080f), V3(0.055f, W, W * 0.52f), i % 2 ? C : D, 0.006f);
			}
			M.Ball(V3(0.40f, 0, 0.085f), V3(0.065f, 0.115f, 0.060f), C, 0.008f);
			M.Ball(V3(-0.40f, 0, 0.07f), V3(0.095f, 0.115f, 0.040f), C, 0.008f);
			for (float S : Sides)
			{
				M.Ball(V3(0.425f, S * 0.082f, 0.105f), V3(0.022f, 0.026f, 0.014f), Rgb(0.02f, 0.02f, 0.02f, 1.f), 0.003f);
				M.Cone(V3(0.44f, S * 0.04f, 0.085f), V3(0.60f, S * 0.18f, 0.075f), 0.010f, 0.004f, D, 0.006f);
				M.Cone(V3(0.45f, S * 0.025f, 0.085f), V3(0.54f, S * 0.07f, 0.065f), 0.008f, 0.004f, D, 0.006f);
				M.Sheet(V3(-0.44f, S * 0.05f, 0.06f), S, 0.f, { V2(0.0f, 0.0f), V2(-0.02f, 0.085f), V2(-0.09f, 0.10f), V2(-0.11f, 0.03f) }, D, 0.008f);
				for (int32 i = 0; i < 6; ++i)
				{
					const float X = 0.25f - 0.095f * i;
					const int32 L = M.Leg(X, 0.07f, X, 0.03f, 0.17f * i + (S > 0 ? 0.f : 0.5f), 0.07f);
					M.Cone(V3(X, S * 0.13f, 0.065f), V3(X - 0.005f, S * 0.235f, 0.062f), 0.016f, 0.012f, D, 0.006f, L);
					M.Cone(V3(X - 0.005f, S * 0.235f, 0.062f), V3(X + 0.01f, S * 0.265f, 0.004f), 0.011f, 0.004f, D, 0.004f, L);
				}
			}
		}

		// ---- Wings ---------------------------------------------------------------------------------------------------

		struct FBird
		{
			float Length = 0.42f;                 // bill to tail, share of the wingspan
			float Girth = 0.050f;
			float Chord = 0.16f;                  // width of the wing at its root
			float Sweep = 0.02f;                  // how far back the tip lies
			float Point = 0.35f;                  // width of the hand over the root's: small for falcons and swifts
			bool bFingers = false;                // spread feathers at the tip, as soaring birds
			float Neck = 0.03f, NeckR = 0.028f;
			float Head = 0.034f;
			float Bill = 0.035f, BillR = 0.010f;
			bool bHooked = false;
			float Tail = 0.12f, TailWidth = 0.055f, Fork = 0.f;
			float Legs = 0.f;                     // legs stretched behind
			Rgb Back = Rgb(0.10f, 0.06f, 0.03f, 0.1f), Belly = Rgb(0.3f, 0.24f, 0.17f, 0.1f), Tip = Rgb(0.02f, 0.016f, 0.013f, 0.1f);
			Rgb HeadColor = Rgb(0.10f, 0.06f, 0.03f, 0.1f), BillColor = Rgb(0.5f, 0.3f, 0.03f, 0.4f), TailColor = Rgb(0.10f, 0.06f, 0.03f, 0.1f);
			float Bars = 0.f;                     // strength of the dark bars across the feathers
		};

		void Bird(FBody& M, const FBird& B)
		{
			M.Thin = 0.0035f;
			const float Trunk = B.Length - B.Tail - B.Neck - B.Head * 1.6f - B.Bill;
			const float Front = Trunk * 0.5f;
			const V3 Shoulder(Front * 0.6f, 0, 0.0f), Vent(-Front, 0, -0.002f);
			M.Spindle({ V2(-Front, B.Girth * 0.36f), V2(-Front * 0.55f, B.Girth * 0.74f), V2(0.0f, B.Girth), V2(Front * 0.55f, B.Girth * 0.88f), V2(Front, B.Girth * 0.5f) }, 1.f, B.Back, 0.03f).A.Z = -0.006f;
			const V3 Head(Front + B.Neck + B.Head * 0.6f, 0, 0.012f + B.Neck * 0.12f);
			M.Cone(Shoulder, Head, B.Girth * 0.7f, FMath::Min(B.NeckR, B.Head * 0.9f), B.HeadColor, 0.03f);
			M.Ball(Head, V3(B.Head * 1.12f, B.Head * 0.9f, B.Head * 0.94f), B.HeadColor, 0.015f);
			const V3 Bill = Head + V3(B.Head * 0.85f, 0, -B.Head * 0.08f);
			if (B.bHooked)
			{
				M.Cone(Bill, Bill + V3(B.Bill * 0.62f, 0, 0.0f), B.BillR * 1.15f, B.BillR * 0.85f, B.BillColor, 0.004f, NoLimb, 0.6f);
				M.Cone(Bill + V3(B.Bill * 0.62f, 0, 0.f), Bill + V3(B.Bill * 0.95f, 0, -B.BillR * 1.5f), B.BillR * 0.85f, B.BillR * 0.2f, B.BillColor * 0.6f, 0.004f, NoLimb, 0.6f);
			}
			else M.Cone(Bill, Bill + V3(B.Bill, 0, -B.BillR * 0.3f), B.BillR, B.BillR * 0.25f, B.BillColor, 0.004f, NoLimb, 0.7f);
			M.Eyes(Head + V3(B.Head * 0.42f, B.Head * 0.74f, B.Head * 0.22f), B.Head * 0.19f);

			// The tail fans out; a fork digs into it.
			const float TW = B.TailWidth;
			for (float S : Sides)
			{
				M.Sheet(Vent + V3(0.01f, 0, 0), S, 0.f, { V2(0.02f, -0.002f), V2(0.0f, 0.016f), V2(-B.Tail, TW), V2(-B.Tail * 1.04f + B.Fork * 0.4f, TW * 0.6f), V2(-B.Tail * 1.06f + B.Fork, -0.002f) }, B.TailColor, 0.012f);
				const float C = B.Chord, K = B.Point;
				const float WristX = Front * 0.55f + C * 0.22f, TipX = Front * 0.55f - B.Sweep;
				const int32 W = M.Wing(B.Girth * 0.5f, 0.008f, 0.23f, 0.06f);
				const V3 At(0, 0, 0.012f);
				M.Sheet(At, S, 0.02f, { V2(Front * 0.55f + C * 0.05f, 0.0f), V2(WristX, 0.20f), V2(WristX - C * 0.12f, 0.30f), V2(TipX + C * 0.06f, B.bFingers ? 0.40f : 0.47f), V2(TipX - C * 0.05f, B.bFingers ? 0.42f : 0.50f),
					V2(TipX - C * 0.35f * K - 0.01f, B.bFingers ? 0.40f : 0.44f), V2(Front * 0.55f + C * 0.15f - C * (0.35f + K), 0.28f), V2(Front * 0.55f - C * 0.86f, 0.14f), V2(Front * 0.55f - C * 0.95f, 0.0f) }, B.Back, 0.012f, W);
				// Arm bones under the leading edge give the wing its thickness.
				M.Cone(V3(Front * 0.5f, S * 0.02f, 0.010f), V3(WristX - 0.012f, S * 0.20f, 0.012f), 0.017f, 0.009f, B.Back, 0.03f, W);
				M.Cone(V3(WristX - 0.012f, S * 0.20f, 0.012f), V3(TipX + C * 0.1f, S * 0.40f, 0.016f), 0.009f, 0.003f, B.Back, 0.02f, W);
				if (B.bFingers)
				for (int32 i = 0; i < 6; ++i)
				{
					const float T = i / 5.f, A = 0.30f - 0.85f * T;
					const V2 Root(TipX + C * (0.10f - 0.42f * T), 0.385f), Out(FMath::Sin(A), FMath::Cos(A));
					const V2 Side(Out.Y, -Out.X);
					const float L = 0.120f - 0.030f * FMath::Abs(T - 0.3f);
					M.Sheet(At, S, 0.05f, { Root + Side * 0.009f, Root + Out * L * 0.85f + Side * 0.007f, Root + Out * L, Root + Out * L * 0.85f - Side * 0.007f, Root - Side * 0.009f }, B.Tip, 0.003f, W);
				}
				if (B.Legs > 0.f)
				{
					M.Cone(V3(-Front * 0.7f, S * 0.014f, -0.018f), V3(-Front - B.Legs, S * 0.010f, -0.016f), 0.0065f, 0.005f, B.BillColor * 0.5f, 0.008f);
					M.Cone(V3(-Front - B.Legs, S * 0.010f, -0.016f), V3(-Front - B.Legs - 0.045f, S * 0.016f, -0.022f), 0.005f, 0.003f, B.BillColor * 0.5f, 0.004f);
				}
			}
			const FBird Q = B;
			M.Paint = [Q, Front](const V3& P, const V3& N, Rgb& C)
			{
				const float Y = FMath::Abs(P.Y);
				const bool bHead = P.X > Front + Q.Neck * 0.5f && Y < 0.06f;
				if (!bHead)
				{
					C = FMath::Lerp(C, Q.Belly, Smooth01(-N.Z * 1.6f + 0.1f));
					const float Far = Smooth01((Y - 0.33f) / 0.09f);
					const float Edge = Smooth01((Front * 0.55f - Q.Chord * 0.62f - P.X) / 0.04f) * Smooth01((Y - 0.05f) / 0.04f);
					C = FMath::Lerp(C, Q.Tip, FMath::Max(Far, 0.55f * Edge));
					// Feathers: narrow lines along the wing, bars across.
					const float Line = FMath::Abs(FMath::Frac((Y - 0.35f * P.X) * 34.f) - 0.5f) * 2.f;
					const float A = C.A;
					C *= Y > 0.05f ? 0.78f + 0.30f * Smooth01(Line * 2.2f) : 0.85f + 0.3f * Grain(V3(P.X * 70.f, P.Y * 110.f, P.Z * 110.f));
					C *= 1.f - Q.Bars * Smooth01(FMath::Sin(P.X * 130.f + Y * 18.f) * 2.f - 0.2f);
					C.A = A;
				}
			};
		}

		void Insect(FBody& M, bool bDragonfly)
		{
			M.Thin = 0.003f;
			if (bDragonfly)
			{
				const Rgb C(0.02f, 0.16f, 0.17f, 0.8f), D(0.008f, 0.02f, 0.025f, 0.7f), W(0.20f, 0.23f, 0.23f, 0.9f);
				M.Ball(V3(0.20f, 0, 0), V3(0.075f, 0.048f, 0.052f), C, 0.02f);
				M.Ball(V3(0.305f, 0, 0.0f), V3(0.035f, 0.052f, 0.038f), D, 0.008f);
				for (int32 i = 0; i < 8; ++i) M.Cone(V3(0.13f - 0.075f * i, 0, 0), V3(0.065f - 0.075f * i, 0, -0.001f * i), 0.019f, 0.016f + (i == 6 ? 0.006f : 0.f), i % 2 ? C : D, 0.004f);
				for (float S : Sides)
				{
					M.Ball(V3(0.315f, S * 0.036f, 0.014f), V3(0.034f, 0.032f, 0.036f), Rgb(0.10f, 0.03f, 0.015f, 1.f), 0.003f);
					for (int32 i = 0; i < 2; ++i)
					{
						const int32 L = M.Wing(0.03f, 0.03f, 0.9f, 0.05f, 0.5f * i);
						const float X = i ? 0.155f : 0.24f, Back = i ? 1.35f : 1.f, Tilt = i ? -0.05f : 0.05f;
						M.Sheet(V3(X, S * 0.02f, 0.035f), S, 0.06f, { V2(0.015f, 0.0f), V2(0.02f + Tilt, 0.25f), V2(0.005f + Tilt, 0.46f), V2(-0.025f + Tilt, 0.48f), V2(-0.055f * Back + Tilt, 0.36f), V2(-0.065f * Back, 0.12f), V2(-0.025f, 0.0f) }, W, 0.004f, L);
					}
				}
				M.Paint = [](const V3& P, const V3& N, Rgb& K)
				{
					const float Y = FMath::Abs(P.Y);
					if (Y > 0.07f)
					{
						const float Vein = FMath::Min(FMath::Abs(FMath::Frac(Y * 26.f) - 0.5f), FMath::Abs(FMath::Frac(P.X * 42.f) - 0.5f));
						K = FMath::Lerp(Rgb(0.06f, 0.05f, 0.04f, 0.8f), K, Smooth01(Vein * 9.f));
						if (Y > 0.42f && Y < 0.46f && P.X > 0.15f) K = Rgb(0.05f, 0.02f, 0.01f, 0.8f);
					}
				};
				return;
			}
			const Rgb C(0.030f, 0.020f, 0.014f, 0.1f), W(0.62f, 0.20f, 0.02f, 0.2f);
			M.Cone(V3(0.12f, 0, 0), V3(0.02f, 0, 0), 0.030f, 0.034f, C, 0.012f);
			M.Cone(V3(0.02f, 0, 0), V3(-0.20f, 0, -0.012f), 0.028f, 0.014f, C, 0.012f);
			M.Ball(V3(0.155f, 0, 0.004f), V3(0.026f), C, 0.008f);
			for (float S : Sides)
			{
				M.Cone(V3(0.17f, S * 0.01f, 0.015f), V3(0.30f, S * 0.085f, 0.05f), 0.004f, 0.003f, C, 0.004f);
				M.Ball(V3(0.303f, S * 0.087f, 0.051f), V3(0.009f), C, 0.004f);
				const int32 L = M.Wing(0.012f, 0.01f, 0.9f, 0.04f);
				M.Sheet(V3(0.06f, 0, 0.012f), S, 0.05f, { V2(0.03f, 0.0f), V2(0.15f, 0.20f), V2(0.23f, 0.40f), V2(0.22f, 0.47f), V2(0.15f, 0.49f), V2(0.06f, 0.43f), V2(0.0f, 0.36f), V2(-0.04f, 0.14f), V2(-0.03f, 0.0f) }, W, 0.006f, L);
				M.Sheet(V3(0.06f, 0, 0.008f), S, 0.05f, { V2(0.0f, 0.0f), V2(0.0f, 0.30f), V2(-0.07f, 0.37f), V2(-0.18f, 0.36f), V2(-0.27f, 0.27f), V2(-0.28f, 0.16f), V2(-0.20f, 0.05f), V2(-0.06f, 0.0f) }, W, 0.006f, L);
			}
			M.Paint = [](const V3& P, const V3& N, Rgb& K)
			{
				const float Y = FMath::Abs(P.Y);
				if (Y < 0.045f) return;
				const Rgb D(0.018f, 0.012f, 0.010f, 0.2f);
				const float A = FMath::Atan2(P.X - 0.04f, Y) * 7.f, R = FMath::Sqrt(FMath::Square(P.X - 0.04f) + Y * Y);
				const float Rim = Smooth01((R - (P.X > 0.04f ? 0.40f : 0.31f)) / 0.05f);
				const float Vein = Smooth01(1.f - FMath::Abs(FMath::Frac(A) - 0.5f) * 9.f);
				K = FMath::Lerp(K, D, FMath::Max(Rim, 0.85f * Vein));
				if (Rim > 0.6f && FMath::Abs(FMath::Frac(A * 1.7f) - 0.5f) < 0.16f && FMath::Abs(R - (P.X > 0.04f ? 0.455f : 0.36f)) < 0.014f) K = Rgb(0.75f, 0.72f, 0.65f, 0.2f);
			};
		}

		/** Bees, midges and fireflies: a few millimetres of legs, eyes and veiled wings. */
		void SmallFly(FBody& M, const FString& Name)
		{
			const bool bBee = Name == TEXT("Honey Bee"), bFire = Name == TEXT("Firefly");
			M.Thin = 0.004f;
			const Rgb C = bBee ? Rgb(0.22f, 0.105f, 0.022f, 0.15f) : bFire ? Rgb(0.055f, 0.030f, 0.018f, 0.5f) : Rgb(0.050f, 0.042f, 0.036f, 0.2f);
			const Rgb D(0.018f, 0.013f, 0.010f, 0.4f), W(0.30f, 0.30f, 0.29f, 0.85f);
			const float Fat = bBee ? 1.f : bFire ? 0.80f : 0.42f;
			M.Ball(V3(0.115f, 0, 0), V3(0.095f, 0.085f * Fat, 0.082f * Fat), C, 0.02f);
			M.Ball(V3(0.235f, 0, -0.012f), V3(0.048f, 0.066f * Fat, 0.058f * Fat), D, 0.010f);
			M.Cone(V3(0.010f, 0, -0.005f), V3(-0.140f, 0, -0.022f), 0.066f * Fat, 0.072f * Fat, C, 0.012f);
			// A firefly's last rings are its lamp: fully glossy and bright, which the material lights.
			M.Cone(V3(-0.140f, 0, -0.022f), V3(-0.275f, 0, -0.045f), 0.070f * Fat, 0.024f * Fat, bFire ? Rgb(0.62f, 1.0f, 0.22f, 1.f) : C, bFire ? 0.004f : 0.012f);
			for (float S : Sides)
			{
				M.Ball(V3(0.248f, S * 0.044f * Fat, 0.004f), V3(0.030f, 0.026f * Fat, 0.038f * Fat), Rgb(0.010f, 0.008f, 0.007f, 0.95f), 0.003f);
				M.Cone(V3(0.270f, S * 0.018f, 0.018f), V3(0.350f, S * 0.055f, 0.040f), 0.0055f, 0.0045f, D, 0.004f);
				for (int32 i = 0; i < 3; ++i)
				{
					const float X = 0.155f - 0.050f * i;
					M.Cone(V3(X, S * 0.045f * Fat, -0.045f * Fat), V3(X - 0.030f, S * 0.110f, -0.095f), 0.0085f, 0.0065f, D, 0.006f);
					M.Cone(V3(X - 0.030f, S * 0.110f, -0.095f), V3(X - 0.090f, S * 0.100f, -0.165f), 0.0065f, 0.0045f, D, 0.004f);
				}
				for (int32 i = 0; i < 2; ++i)
				{
					const int32 L = M.Wing(0.035f, 0.04f, 0.9f, 0.05f);
					const float X = i ? 0.070f : 0.125f, Q = i ? 0.68f : 1.f;
					M.Sheet(V3(X, S * 0.020f, 0.055f * Fat), S, 0.10f, { V2(0.020f, 0.0f), V2(0.040f * Q, 0.24f * Q), V2(0.010f * Q, 0.455f * Q), V2(-0.050f * Q, 0.475f * Q), V2(-0.115f * Q, 0.34f * Q), V2(-0.095f * Q, 0.13f * Q), V2(-0.020f, 0.0f) }, W, 0.004f, L);
				}
			}
			if (bBee) M.Hair = [](const V3& P) { return FMath::Abs(P.Y) < 0.10f && P.X > 0.01f && P.X < 0.20f && P.Z > -0.05f ? 0.012f * (Grain(P * 95.f) - 0.3f) : 0.f; };
			M.Paint = [bBee](const V3& P, const V3& N, Rgb& K)
			{
				const float Y = FMath::Abs(P.Y);
				if (Y > 0.10f && P.Z > 0.0f)
				{
					const float Vein = FMath::Min(FMath::Abs(FMath::Frac(Y * 11.f) - 0.5f), FMath::Abs(FMath::Frac(P.X * 24.f) - 0.5f));
					K = FMath::Lerp(Rgb(0.07f, 0.05f, 0.035f, 0.8f), K, Smooth01(Vein * 8.f));
				}
				else if (bBee && P.X < 0.0f && K.A < 0.9f) K = FMath::Lerp(K * 1.6f, Rgb(0.016f, 0.011f, 0.008f, 0.4f), Smooth01(FMath::Sin(P.X * 125.f) * 2.f + 0.5f));
			};
		}

		bool AirBody(FBody& M, const FString& Name)
		{
			if (Name == TEXT("Honey Bee") || Name == TEXT("Midge") || Name == TEXT("Firefly")) { SmallFly(M, Name); return true; }
			if (Name == TEXT("Forest Butterfly")) { Insect(M, false); return true; }
			if (Name == TEXT("Marsh Dragonfly")) { Insect(M, true); return true; }
			FBird B;
			if (Name == TEXT("Seagull") || Name == TEXT("Snow Petrel"))
			{
				const bool bGull = Name == TEXT("Seagull");
				B.Length = 0.43f; B.Girth = 0.050f; B.Chord = 0.115f; B.Sweep = 0.05f; B.Point = 0.25f; B.Head = 0.030f; B.Bill = 0.034f; B.BillR = 0.0085f; B.Tail = 0.095f; B.TailWidth = 0.045f;
				B.Back = bGull ? Rgb(0.34f, 0.37f, 0.41f, 0.1f) : Rgb(0.74f, 0.75f, 0.77f, 0.1f);
				B.Belly = Rgb(0.74f, 0.74f, 0.73f, 0.1f); B.HeadColor = B.TailColor = Rgb(0.76f, 0.76f, 0.75f, 0.1f);
				B.Tip = bGull ? Rgb(0.015f, 0.015f, 0.018f, 0.1f) : Rgb(0.66f, 0.68f, 0.71f, 0.1f);
				B.BillColor = bGull ? Rgb(0.62f, 0.33f, 0.02f, 0.5f) : Rgb(0.02f, 0.02f, 0.025f, 0.5f);
			}
			else if (Name == TEXT("Desert Falcon"))
			{
				B.Length = 0.43f; B.Girth = 0.052f; B.Chord = 0.145f; B.Sweep = 0.085f; B.Point = 0.22f; B.Head = 0.033f; B.Bill = 0.018f; B.BillR = 0.010f; B.bHooked = true; B.Tail = 0.15f; B.TailWidth = 0.038f;
				B.Back = Rgb(0.20f, 0.125f, 0.07f, 0.1f); B.Belly = Rgb(0.46f, 0.37f, 0.26f, 0.1f); B.Tip = Rgb(0.035f, 0.025f, 0.02f, 0.1f); B.HeadColor = Rgb(0.30f, 0.17f, 0.08f, 0.1f); B.TailColor = B.Back; B.Bars = 0.35f;
			}
			else if (Name == TEXT("Skylark"))
			{
				B.Length = 0.52f; B.Girth = 0.062f; B.Chord = 0.19f; B.Sweep = 0.02f; B.Point = 0.40f; B.Neck = 0.015f; B.Head = 0.042f; B.Bill = 0.032f; B.BillR = 0.009f; B.Tail = 0.15f; B.TailWidth = 0.045f; B.Fork = 0.02f;
				B.Back = Rgb(0.17f, 0.11f, 0.055f, 0.05f); B.Belly = Rgb(0.46f, 0.38f, 0.27f, 0.05f); B.Tip = Rgb(0.06f, 0.04f, 0.025f, 0.05f); B.HeadColor = Rgb(0.20f, 0.13f, 0.07f, 0.05f); B.TailColor = B.Tip; B.BillColor = Rgb(0.12f, 0.09f, 0.06f, 0.3f); B.Bars = 0.3f;
			}
			else if (Name == TEXT("Forest Owl") || Name == TEXT("Snowy Owl"))
			{
				const bool bSnow = Name == TEXT("Snowy Owl");
				B.Length = 0.40f; B.Girth = 0.066f; B.Chord = 0.20f; B.Sweep = 0.0f; B.Point = 0.62f; B.Neck = 0.0f; B.NeckR = 0.055f; B.Head = 0.056f; B.Bill = 0.008f; B.BillR = 0.009f; B.bHooked = true; B.Tail = 0.09f; B.TailWidth = 0.055f;
				B.Back = bSnow ? Rgb(0.74f, 0.74f, 0.73f, 0.05f) : Rgb(0.14f, 0.085f, 0.045f, 0.05f); B.Belly = bSnow ? Rgb(0.78f, 0.78f, 0.77f, 0.05f) : Rgb(0.36f, 0.27f, 0.18f, 0.05f);
				B.Tip = bSnow ? Rgb(0.60f, 0.59f, 0.57f, 0.05f) : Rgb(0.06f, 0.04f, 0.025f, 0.05f); B.HeadColor = bSnow ? B.Belly : Rgb(0.22f, 0.15f, 0.09f, 0.05f); B.TailColor = B.Back; B.BillColor = Rgb(0.06f, 0.05f, 0.04f, 0.3f); B.Bars = bSnow ? 0.22f : 0.45f;
			}
			else if (Name == TEXT("Golden Eagle") || Name == TEXT("Forest Hawk"))
			{
				const bool bHawk = Name == TEXT("Forest Hawk");
				B.Length = 0.42f; B.Girth = 0.050f; B.Chord = bHawk ? 0.185f : 0.165f; B.Sweep = 0.01f; B.Point = 0.60f; B.bFingers = true; B.Neck = 0.02f; B.Head = 0.032f; B.Bill = 0.027f; B.BillR = 0.0125f; B.bHooked = true; B.Tail = bHawk ? 0.16f : 0.12f; B.TailWidth = bHawk ? 0.045f : 0.065f;
				B.Back = bHawk ? Rgb(0.12f, 0.095f, 0.08f, 0.1f) : Rgb(0.075f, 0.043f, 0.022f, 0.1f); B.Belly = bHawk ? Rgb(0.42f, 0.34f, 0.26f, 0.1f) : Rgb(0.095f, 0.055f, 0.028f, 0.1f);
				B.Tip = Rgb(0.020f, 0.014f, 0.011f, 0.1f); B.HeadColor = bHawk ? B.Back : Rgb(0.28f, 0.155f, 0.05f, 0.1f); B.TailColor = B.Back; B.Bars = bHawk ? 0.4f : 0.15f;
			}
			else if (Name == TEXT("Vulture") || Name == TEXT("Plateau Condor"))
			{
				const bool bCondor = Name == TEXT("Plateau Condor");
				B.Length = 0.37f; B.Girth = 0.050f; B.Chord = 0.175f; B.Sweep = 0.0f; B.Point = 0.72f; B.bFingers = true; B.Neck = 0.035f; B.NeckR = 0.017f; B.Head = 0.021f; B.Bill = 0.026f; B.BillR = 0.009f; B.bHooked = true; B.Tail = 0.085f; B.TailWidth = 0.060f;
				B.Back = bCondor ? Rgb(0.014f, 0.013f, 0.014f, 0.15f) : Rgb(0.10f, 0.068f, 0.042f, 0.1f); B.Belly = bCondor ? Rgb(0.018f, 0.016f, 0.016f, 0.1f) : Rgb(0.17f, 0.12f, 0.075f, 0.1f);
				B.Tip = Rgb(0.012f, 0.010f, 0.010f, 0.1f); B.HeadColor = bCondor ? Rgb(0.28f, 0.12f, 0.09f, 0.2f) : Rgb(0.42f, 0.30f, 0.24f, 0.2f); B.TailColor = B.Tip; B.BillColor = Rgb(0.30f, 0.27f, 0.20f, 0.4f);
			}
			else if (Name == TEXT("Marsh Heron"))
			{
				B.Length = 0.55f; B.Girth = 0.042f; B.Chord = 0.185f; B.Sweep = 0.0f; B.Point = 0.62f; B.bFingers = false; B.Neck = 0.085f; B.NeckR = 0.016f; B.Head = 0.021f; B.Bill = 0.085f; B.BillR = 0.0085f; B.Tail = 0.06f; B.TailWidth = 0.035f; B.Legs = 0.13f;
				B.Back = Rgb(0.20f, 0.23f, 0.27f, 0.1f); B.Belly = Rgb(0.46f, 0.47f, 0.48f, 0.1f); B.Tip = Rgb(0.025f, 0.028f, 0.035f, 0.1f); B.HeadColor = Rgb(0.62f, 0.62f, 0.61f, 0.1f); B.TailColor = B.Back; B.BillColor = Rgb(0.52f, 0.33f, 0.06f, 0.4f);
			}
			else if (Name == TEXT("Starling"))
			{
				B.Length = 0.56f; B.Girth = 0.066f; B.Chord = 0.185f; B.Sweep = 0.060f; B.Point = 0.24f; B.Neck = 0.010f; B.NeckR = 0.042f; B.Head = 0.042f; B.Bill = 0.055f; B.BillR = 0.0095f; B.Tail = 0.135f; B.TailWidth = 0.040f;
				B.Back = Rgb(0.022f, 0.026f, 0.030f, 0.6f); B.Belly = Rgb(0.030f, 0.026f, 0.036f, 0.6f); B.Tip = Rgb(0.040f, 0.030f, 0.024f, 0.3f); B.HeadColor = Rgb(0.024f, 0.030f, 0.034f, 0.6f); B.TailColor = B.Tip; B.BillColor = Rgb(0.42f, 0.30f, 0.06f, 0.4f);
			}
			else if (Name == TEXT("Weaver Finch"))
			{
				B.Length = 0.62f; B.Girth = 0.076f; B.Chord = 0.20f; B.Sweep = 0.030f; B.Point = 0.36f; B.Neck = 0.0f; B.NeckR = 0.05f; B.Head = 0.054f; B.Bill = 0.044f; B.BillR = 0.0205f; B.Tail = 0.17f; B.TailWidth = 0.042f; B.Fork = 0.02f;
				B.Back = Rgb(0.20f, 0.135f, 0.070f, 0.05f); B.Belly = Rgb(0.52f, 0.43f, 0.31f, 0.05f); B.Tip = Rgb(0.055f, 0.038f, 0.024f, 0.05f); B.HeadColor = Rgb(0.38f, 0.22f, 0.10f, 0.05f); B.TailColor = B.Tip; B.BillColor = Rgb(0.52f, 0.055f, 0.030f, 0.5f); B.Bars = 0.35f;
			}
			else if (Name == TEXT("Alpine Chough"))
			{
				B.Length = 0.49f; B.Girth = 0.052f; B.Chord = 0.185f; B.Sweep = 0.01f; B.Point = 0.62f; B.bFingers = true; B.Neck = 0.015f; B.NeckR = 0.034f; B.Head = 0.035f; B.Bill = 0.032f; B.BillR = 0.0085f; B.Tail = 0.165f; B.TailWidth = 0.045f;
				B.Back = Rgb(0.013f, 0.013f, 0.015f, 0.45f); B.Belly = Rgb(0.015f, 0.015f, 0.016f, 0.35f); B.Tip = Rgb(0.010f, 0.010f, 0.011f, 0.35f); B.HeadColor = B.TailColor = B.Back; B.BillColor = Rgb(0.66f, 0.42f, 0.03f, 0.5f);
			}
			else if (Name == TEXT("Wild Goose"))
			{
				B.Length = 0.55f; B.Girth = 0.060f; B.Chord = 0.150f; B.Sweep = 0.035f; B.Point = 0.42f; B.Neck = 0.125f; B.NeckR = 0.021f; B.Head = 0.026f; B.Bill = 0.036f; B.BillR = 0.0125f; B.Tail = 0.070f; B.TailWidth = 0.050f;
				B.Back = Rgb(0.185f, 0.150f, 0.115f, 0.1f); B.Belly = Rgb(0.46f, 0.42f, 0.36f, 0.1f); B.Tip = Rgb(0.045f, 0.038f, 0.034f, 0.1f); B.HeadColor = Rgb(0.165f, 0.125f, 0.090f, 0.1f); B.TailColor = Rgb(0.62f, 0.60f, 0.56f, 0.1f); B.BillColor = Rgb(0.64f, 0.26f, 0.05f, 0.4f); B.Bars = 0.25f;
			}
			else if (Name == TEXT("Flamingo"))
			{
				B.Length = 0.62f; B.Girth = 0.044f; B.Chord = 0.150f; B.Sweep = 0.01f; B.Point = 0.48f; B.Neck = 0.250f; B.NeckR = 0.0125f; B.Head = 0.018f; B.Bill = 0.042f; B.BillR = 0.0125f; B.bHooked = true; B.Tail = 0.045f; B.TailWidth = 0.030f; B.Legs = 0.250f;
				B.Back = Rgb(0.70f, 0.29f, 0.25f, 0.1f); B.Belly = Rgb(0.74f, 0.34f, 0.29f, 0.1f); B.Tip = Rgb(0.014f, 0.011f, 0.011f, 0.1f); B.HeadColor = Rgb(0.74f, 0.40f, 0.35f, 0.1f); B.TailColor = B.Back; B.BillColor = Rgb(0.58f, 0.22f, 0.20f, 0.3f);
			}
			else if (Name == TEXT("Macaw"))
			{
				B.Length = 0.86f; B.Girth = 0.054f; B.Chord = 0.17f; B.Sweep = 0.04f; B.Point = 0.35f; B.Neck = 0.01f; B.NeckR = 0.04f; B.Head = 0.043f; B.Bill = 0.040f; B.BillR = 0.024f; B.bHooked = true; B.Tail = 0.46f; B.TailWidth = 0.022f;
				B.Back = Rgb(0.46f, 0.012f, 0.010f, 0.2f); B.Belly = Rgb(0.50f, 0.018f, 0.012f, 0.2f); B.Tip = Rgb(0.010f, 0.050f, 0.36f, 0.25f); B.HeadColor = B.Back; B.TailColor = Rgb(0.40f, 0.02f, 0.03f, 0.2f); B.BillColor = Rgb(0.58f, 0.50f, 0.40f, 0.4f);
			}
			else
			{
				// Swift: a sickle.
				B.Length = 0.37f; B.Girth = 0.036f; B.Chord = 0.095f; B.Sweep = 0.105f; B.Point = 0.24f; B.Neck = 0.0f; B.Head = 0.027f; B.Bill = 0.007f; B.BillR = 0.005f; B.Tail = 0.10f; B.TailWidth = 0.030f; B.Fork = 0.045f;
				B.Back = Rgb(0.030f, 0.026f, 0.025f, 0.1f); B.Belly = Rgb(0.050f, 0.044f, 0.041f, 0.1f); B.Tip = Rgb(0.014f, 0.012f, 0.012f, 0.1f); B.HeadColor = B.Back; B.TailColor = B.Back; B.BillColor = Black;
			}
			Bird(M, B);
			if (Name == TEXT("Macaw"))
			{
				const TFunction<void(const V3&, const V3&, Rgb&)> Base = M.Paint;
				M.Paint = [Base](const V3& P, const V3& N, Rgb& C)
				{
					Base(P, N, C);
					const float Y = FMath::Abs(P.Y);
					const float Band = Smooth01((Y - 0.10f) / 0.04f) * Smooth01((0.30f - Y) / 0.05f) * Smooth01((0.07f - P.X) / 0.03f) * Smooth01(N.Z * 2.f);
					C = FMath::Lerp(C, Rgb(0.60f, 0.36f, 0.01f, 0.2f), Band);
				};
			}
			return true;
		}

		// ---- Swimmers --------------------------------------------------------------------------------------------------

		struct FFish
		{
			float Deep = 0.11f, Flat = 0.6f;       // radius at the thickest, width over height
			float Thick = 0.12f;                   // x of the thickest section
			float Snout = 0.02f, Stem = 0.018f;    // radii at the nose and before the tail
			float StemX = -0.36f;
			float Tail = 0.13f, TailLow = 0.11f;   // lobes of the tail fin
			bool bFlukes = false;                  // lying tail, as whales
			V2 Dorsal = V2(0.02f, 0.10f);          // x of its front, height
			float DorsalLength = 0.12f;
			V2 Pectoral = V2(0.22f, 0.16f);        // x, length
			float Sway = 0.06f;
			Rgb Back = Rgb(0.06f, 0.075f, 0.09f, 0.7f), Belly = Rgb(0.6f, 0.62f, 0.62f, 0.7f);
			float Line = 0.f;                      // height where back turns into belly
			float Soft = 0.05f;
		};

		void Fish(FBody& M, const FFish& F)
		{
			M.bTrunkMoves = true;
			M.Trunk.Motion = F.bFlukes ? EMotion::Heave : EMotion::Sway;
			M.Trunk.Strength = F.Sway;
			M.Trunk.Wave = 0.9f;
			M.WaveFrom = 0.30f;
			M.WaveTo = -0.5f;
			const V3 Stem(F.StemX, 0, 0);
			const float Ahead = 0.5f - F.Snout - F.Thick, Behind = F.Thick - F.StemX;
			M.Spindle({ V2(F.StemX, F.Stem), V2(F.StemX + Behind * 0.28f, F.Deep * 0.42f), V2(F.StemX + Behind * 0.62f, F.Deep * 0.82f), V2(F.Thick, F.Deep),
				V2(F.Thick + Ahead * 0.5f, F.Deep * 0.84f), V2(F.Thick + Ahead * 0.83f, F.Deep * 0.48f), V2(0.5f - F.Snout, F.Snout) }, F.Flat, F.Back, 0.03f);
			const V3 Root(F.StemX + 0.02f, 0, 0);
			const float E = -0.5f - F.StemX;
			if (F.bFlukes)
			{
				M.Cone(Stem, V3(-0.45f, 0, 0), F.Stem, F.Stem * 0.5f, F.Back, 0.03f);
				for (float S : Sides) M.Sheet(Root, S, 0.f, { V2(-0.01f, -0.004f), V2(E * 0.45f, F.Tail * 0.45f), V2(E * 0.95f, F.Tail), V2(E * 1.05f, F.Tail * 0.95f), V2(E * 0.98f, F.Tail * 0.45f), V2(E * 0.84f, -0.004f) }, F.Back, 0.02f);
			}
			else M.Upright(Root, 1.f, 0.f, { V2(-0.0f, F.Stem * 0.7f), V2(E * 0.8f, F.Tail * 0.85f), V2(E * 1.05f, F.Tail), V2(E * 0.92f, F.Tail * 0.5f), V2(E * 0.72f, 0.0f), V2(E * 0.90f, -F.TailLow * 0.5f), V2(E * 1.0f, -F.TailLow), V2(E * 0.75f, -F.TailLow * 0.85f), V2(-0.0f, -F.Stem * 0.7f) }, F.Back, 0.02f);
			if (F.Dorsal.Y > 0.f)
			{
				const float L = F.DorsalLength, H = F.Dorsal.Y, Z = F.Deep * 0.75f;
				M.Upright(V3(F.Dorsal.X, 0, Z), 1.f, 0.f, { V2(0.0f, 0.0f), V2(-L * 0.45f, H * 0.75f), V2(-L * 0.78f, H), V2(-L * 0.90f, H * 0.92f), V2(-L * 0.80f, H * 0.45f), V2(-L, 0.f), V2(-L * 0.5f, -0.02f) }, F.Back * 0.9f, 0.025f);
			}
			if (F.Pectoral.Y > 0.f)
			for (float S : Sides)
			{
				const float L = F.Pectoral.Y;
				M.Sheet(V3(F.Pectoral.X, S * F.Deep * F.Flat * 0.75f, -F.Deep * 0.45f), S, -0.35f, { V2(0.03f, 0.0f), V2(-L * 0.10f, L * 0.45f), V2(-L * 0.55f, L), V2(-L * 0.68f, L * 0.96f), V2(-L * 0.52f, L * 0.45f), V2(-L * 0.36f, 0.0f) }, F.Back, 0.012f);
			}
			const FFish Q = F;
			M.Paint = [Q](const V3& P, const V3& N, Rgb& C)
			{
				const float Up = Smooth01((P.Z - Q.Line + 0.04f * (Grain(V3(P.X * 9.f, 0, 3.f)) - 0.5f)) / Q.Soft * 0.5f + 0.5f);
				if (FMath::Abs(P.Y) < Q.Deep * Q.Flat * 1.35f && FMath::Abs(P.Z) < Q.Deep * 1.1f && P.X > Q.StemX) C = FMath::Lerp(Q.Belly, C, Up);
				const float A = C.A;
				C *= 0.88f + 0.24f * Grain(P * 24.f);
				C.A = A;
			};
		}

		void Squid(FBody& M)
		{
			const Rgb C(0.42f, 0.085f, 0.055f, 0.8f), L(0.50f, 0.17f, 0.12f, 0.8f);
			M.bTrunkMoves = true; M.Trunk.Motion = EMotion::Heave; M.Trunk.Strength = 0.012f; M.Trunk.Wave = 0.6f; M.WaveFrom = 0.4f;
			// It swims fins first: the mantle leads, the arms trail.
			M.Cone(V3(0.49f, 0, 0), V3(0.36f, 0, 0), 0.008f, 0.045f, C, 0.02f);
			M.Cone(V3(0.36f, 0, 0), V3(0.12f, 0, 0), 0.045f, 0.066f, C, 0.02f);
			M.Cone(V3(0.12f, 0, 0), V3(0.02f, 0, 0), 0.066f, 0.058f, C, 0.01f);
			M.Ball(V3(-0.01f, 0, 0), V3(0.055f, 0.050f, 0.045f), L, 0.012f);
			for (float S : Sides)
			{
				M.Ball(V3(-0.015f, S * 0.044f, 0.004f), V3(0.024f, 0.014f, 0.024f), Rgb(0.008f, 0.008f, 0.010f, 1.f), 0.003f);
				M.Sheet(V3(0.33f, S * 0.02f, 0), S, 0.f, { V2(0.15f, 0.0f), V2(0.04f, 0.145f), V2(-0.03f, 0.150f), V2(-0.12f, 0.02f), V2(-0.12f, 0.0f) }, C, 0.015f);
				const int32 T = M.Swing(V2(-0.05f, 0), 0.4f, 0.05f, 1.6f, EMotion::Sway);
				M.Cone(V3(-0.05f, S * 0.018f, 0.0f), V3(-0.48f, S * 0.070f, -0.01f), 0.008f, 0.006f, L, 0.006f, T);
				M.Ball(V3(-0.52f, S * 0.074f, -0.01f), V3(0.050f, 0.012f, 0.014f), L, 0.01f, T);
			}
			for (int32 i = 0; i < 8; ++i)
			{
				const float A = (i + 0.5f) * 2.f * PI / 8.f;
				const V3 O(0, FMath::Cos(A), FMath::Sin(A));
				const int32 T = M.Swing(V2(-0.04f, 0), 0.3f, 0.03f, 1.8f, i % 2 ? EMotion::Sway : EMotion::Heave);
				M.Cone(V3(-0.045f, 0, 0) + O * 0.028f, V3(-0.19f, 0, 0) + O * 0.050f, 0.016f, 0.011f, C, 0.008f, T);
				M.Cone(V3(-0.19f, 0, 0) + O * 0.050f, V3(-0.335f, 0, 0) + O * 0.034f, 0.011f, 0.003f, C, 0.006f, T);
			}
			M.Paint = [](const V3& P, const V3& N, Rgb& K) { if (K.A < 0.95f) { K = FMath::Lerp(K, Rgb(0.16f, 0.018f, 0.015f, 0.8f), Smooth01(Grain(P * 70.f) * 3.f - 1.7f)); } };
		}

		void Turtle(FBody& M)
		{
			const Rgb Shell(0.075f, 0.045f, 0.018f, 0.55f), Skin(0.15f, 0.16f, 0.085f, 0.4f), Plate(0.50f, 0.43f, 0.24f, 0.4f);
			M.Ball(V3(-0.03f, 0, 0.005f), V3(0.315f, 0.245f, 0.105f), Shell, 0.015f);
			M.Ball(V3(-0.02f, 0, -0.030f), V3(0.275f, 0.205f, 0.060f), Plate, 0.015f);
			M.Cone(V3(0.25f, 0, 0.0f), V3(0.36f, 0, 0.018f), 0.052f, 0.045f, Skin, 0.02f);
			M.Ball(V3(0.395f, 0, 0.026f), V3(0.072f, 0.048f, 0.048f), Skin, 0.015f);
			M.Cone(V3(0.43f, 0, 0.018f), V3(0.475f, 0, 0.004f), 0.030f, 0.012f, Skin * 0.7f, 0.012f);
			M.Eyes(V3(0.425f, 0.039f, 0.040f), 0.011f);
			for (float S : Sides)
			{
				const int32 W = M.Wing(0.17f, 0.0f, 0.34f, 0.08f);
				M.Sheet(V3(0.185f, S * 0.14f, -0.005f), S, -0.05f, { V2(0.055f, 0.0f), V2(0.075f, 0.13f), V2(0.01f, 0.28f), V2(-0.095f, 0.385f), V2(-0.115f, 0.365f), V2(-0.06f, 0.20f), V2(-0.055f, 0.0f) }, Skin, 0.02f, W);
				M.Cone(V3(0.19f, S * 0.14f, -0.005f), V3(0.215f, S * 0.28f, -0.012f), 0.030f, 0.013f, Skin, 0.02f, W);
				M.Sheet(V3(-0.25f, S * 0.12f, -0.015f), S, -0.08f, { V2(0.04f, 0.0f), V2(-0.03f, 0.10f), V2(-0.12f, 0.145f), V2(-0.135f, 0.10f), V2(-0.06f, 0.0f) }, Skin, 0.02f);
			}
			M.Cone(V3(-0.33f, 0, -0.01f), V3(-0.385f, 0, -0.015f), 0.016f, 0.005f, Skin, 0.015f);
			auto Scute = [](const V3& P) { const float A = FMath::Abs(FMath::Frac(P.X * 8.f + 0.25f) - 0.5f), B = FMath::Min(FMath::Abs(FMath::Abs(P.Y) - 0.085f) * 8.f, FMath::Abs(FMath::Abs(P.Y) - 0.195f) * 8.f); return FMath::Min(A, B); };
			M.Hair = [Scute](const V3& P) { const bool bShell = P.Z > 0.015f && P.X < 0.27f && FMath::Abs(P.Y) < 0.235f; return bShell ? -0.006f * (1.f - Smooth01(Scute(P) * 9.f)) : 0.f; };
			M.Paint = [Scute, Plate](const V3& P, const V3& N, Rgb& K)
			{
				const bool bShell = P.Z > 0.0f && P.X < 0.27f && FMath::Abs(P.Y) < 0.24f;
				if (bShell)
				{
					K = FMath::Lerp(K, Rgb(0.26f, 0.15f, 0.045f, 0.55f), 0.8f * Smooth01(Grain(V3(P.X * 46.f, P.Y * 20.f, 0)) * 3.f - 1.3f));
					K = FMath::Lerp(Rgb(0.30f, 0.26f, 0.15f, 0.4f), K, Smooth01(Scute(P) * 9.f));
				}
				else if (K.A < 0.9f && N.Z > -0.4f)
				{
					const float Cell = Smooth01(Grain(P * 48.f) * 4.f - 1.4f);
					K = FMath::Lerp(Plate, Rgb(0.055f, 0.050f, 0.028f, 0.4f), Cell);
				}
			};
		}

		bool SeaBody(FBody& M, const FString& Name)
		{
			if (Name == TEXT("Deep Squid")) { Squid(M); return true; }
			if (Name == TEXT("Sea Turtle")) { Turtle(M); return true; }
			if (Name == TEXT("Deep Sea Crab")) { Crab(M, Rgb(0.34f, 0.055f, 0.022f, 0.5f), Rgb(0.30f, 0.07f, 0.035f, 0.45f), 1.5f); return true; }
			if (Name == TEXT("Giant Isopod")) { Isopod(M); return true; }
			if (Name == TEXT("Bluefin Tuna") || Name == TEXT("Atlantic Cod") || Name == TEXT("Reef Fish") || Name == TEXT("Lanternfish"))
			{
				FFish F;
				if (Name == TEXT("Bluefin Tuna"))
				{
					F.Deep = 0.128f; F.Flat = 0.74f; F.Thick = 0.13f; F.Snout = 0.016f; F.Stem = 0.0125f; F.StemX = -0.40f; F.Tail = 0.170f; F.TailLow = 0.170f;
					F.Dorsal = V2(0.150f, 0.070f); F.DorsalLength = 0.150f; F.Pectoral = V2(0.210f, 0.120f); F.Sway = 0.045f;
					F.Back = Rgb(0.022f, 0.042f, 0.075f, 0.9f); F.Belly = Rgb(0.56f, 0.59f, 0.61f, 0.92f); F.Line = 0.030f; F.Soft = 0.045f;
					Fish(M, F);
					M.Upright(V3(-0.040f, 0, 0.085f), 1.f, 0.f, { V2(0.02f, 0), V2(-0.060f, 0.075f), V2(-0.085f, 0.115f), V2(-0.080f, 0.050f), V2(-0.070f, -0.01f) }, F.Back, 0.012f);
					M.Upright(V3(-0.060f, 0, -0.085f), 1.f, 0.f, { V2(0.02f, 0), V2(-0.060f, -0.075f), V2(-0.085f, -0.115f), V2(-0.080f, -0.050f), V2(-0.070f, 0.01f) }, F.Back, 0.012f);
					for (int32 i = 0; i < 7; ++i)
					for (float S : Sides)
					{
						const float X = -0.165f - 0.032f * i, Z = 0.079f - 0.0095f * i;
						M.Upright(V3(X, 0, S * Z), 1.f, 0.f, { V2(0.010f, -S * 0.012f), V2(-0.012f, S * 0.016f), V2(-0.016f, S * 0.010f), V2(-0.010f, -S * 0.012f) }, Rgb(0.60f, 0.46f, 0.05f, 0.6f), 0.004f);
					}
					M.Eyes(V3(0.395f, 0.040f, 0.010f), 0.0125f);
					return true;
				}
				if (Name == TEXT("Atlantic Cod"))
				{
					F.Deep = 0.108f; F.Flat = 0.78f; F.Thick = 0.17f; F.Snout = 0.026f; F.Stem = 0.018f; F.StemX = -0.385f; F.Tail = 0.082f; F.TailLow = 0.082f;
					F.Dorsal = V2(0.170f, 0.085f); F.DorsalLength = 0.120f; F.Pectoral = V2(0.200f, 0.095f); F.Sway = 0.070f;
					F.Back = Rgb(0.140f, 0.112f, 0.062f, 0.5f); F.Belly = Rgb(0.54f, 0.52f, 0.45f, 0.5f); F.Line = -0.035f; F.Soft = 0.060f;
					Fish(M, F);
					for (int32 i = 0; i < 2; ++i) M.Upright(V3(0.010f - 0.170f * i, 0, 0.068f - 0.022f * i), 1.f, 0.f, { V2(0.03f, -0.01f), V2(-0.025f, 0.062f), V2(-0.120f, 0.022f), V2(-0.135f, -0.015f) }, F.Back * 0.9f, 0.014f);
					for (int32 i = 0; i < 2; ++i) M.Upright(V3(-0.040f - 0.150f * i, 0, -0.066f + 0.020f * i), 1.f, 0.f, { V2(0.03f, 0.01f), V2(-0.020f, -0.052f), V2(-0.105f, -0.018f), V2(-0.120f, 0.015f) }, F.Back, 0.014f);
					M.Cone(V3(0.420f, 0, -0.050f), V3(0.405f, 0, -0.100f), 0.0065f, 0.0025f, F.Belly, 0.006f);
					M.Eyes(V3(0.395f, 0.040f, 0.030f), 0.0165f);
					Over(M, [](const V3& P, const V3& N, Rgb& C)
					{
						if (P.Z > -0.04f) C = FMath::Lerp(C, Rgb(0.055f, 0.042f, 0.022f, 0.5f), 0.7f * Smooth01(Grain(P * 42.f) * 4.f - 2.1f));
						// The pale line along the flank, arched over the fin.
						const float Line = P.Z - (0.012f + 0.045f * Smooth01((P.X - 0.02f) / 0.15f));
						if (FMath::Abs(P.Y) > 0.02f && P.X < 0.27f) C = FMath::Lerp(C, Rgb(0.60f, 0.57f, 0.48f, 0.5f), Smooth01((0.0055f - FMath::Abs(Line)) / 0.003f));
					});
					return true;
				}
				if (Name == TEXT("Reef Fish"))
				{
					// A blue tang's outline: a deep disc, a long back fin, a yellow tail.
					F.Deep = 0.215f; F.Flat = 0.34f; F.Thick = 0.08f; F.Snout = 0.018f; F.Stem = 0.026f; F.StemX = -0.345f; F.Tail = 0.150f; F.TailLow = 0.150f;
					F.Dorsal = V2(0.0f, 0.0f); F.Pectoral = V2(0.190f, 0.130f); F.Sway = 0.060f;
					F.Back = Rgb(0.012f, 0.095f, 0.52f, 0.55f); F.Belly = Rgb(0.020f, 0.150f, 0.58f, 0.55f); F.Line = -0.06f; F.Soft = 0.09f;
					Fish(M, F);
					M.Upright(V3(0, 0, 0), 1.f, 0.f, { V2(0.235f, 0.150f), V2(0.140f, 0.250f), V2(-0.080f, 0.262f), V2(-0.285f, 0.165f), V2(-0.290f, 0.070f), V2(-0.050f, 0.150f) }, F.Back, 0.012f);
					M.Upright(V3(0, 0, 0), 1.f, 0.f, { V2(0.100f, -0.190f), V2(0.020f, -0.250f), V2(-0.140f, -0.235f), V2(-0.285f, -0.160f), V2(-0.290f, -0.070f), V2(-0.050f, -0.150f) }, F.Back, 0.012f);
					M.Eyes(V3(0.355f, 0.030f, 0.055f), 0.0225f);
					Over(M, [](const V3& P, const V3& N, Rgb& C)
					{
						const Rgb Ink(0.008f, 0.009f, 0.020f, 0.5f), Sun(0.80f, 0.52f, 0.02f, 0.5f);
						const float Fork = FMath::Abs(P.Z) * 0.75f;
						if (P.X < -0.345f - 0.03f) C = FMath::Lerp(Ink, Sun, Smooth01((0.120f + 0.10f * (P.X + 0.35f) - Fork) / 0.03f));
						else
						{
							// The palette on the flank: a dark loop open around blue.
							const float Oval = FVector2f((P.X + 0.035f) / 0.255f, (P.Z - 0.075f) / 0.115f).Size();
							C = FMath::Lerp(C, Ink, Smooth01((0.24f - FMath::Abs(Oval - 1.f)) / 0.08f) * Smooth01((P.Z + 0.030f) / 0.02f));
						}
					});
					return true;
				}
				F.Deep = 0.115f; F.Flat = 0.52f; F.Thick = 0.20f; F.Snout = 0.045f; F.Stem = 0.020f; F.StemX = -0.355f; F.Tail = 0.105f; F.TailLow = 0.105f;
				F.Dorsal = V2(0.060f, 0.080f); F.DorsalLength = 0.110f; F.Pectoral = V2(0.200f, 0.130f); F.Sway = 0.080f;
				F.Back = Rgb(0.026f, 0.032f, 0.044f, 0.85f); F.Belly = Rgb(0.24f, 0.27f, 0.31f, 0.9f); F.Line = 0.030f; F.Soft = 0.040f;
				Fish(M, F);
				// Two rows of lights along the belly, a lamp in front of the eye.
				for (float S : Sides)
				{
					for (int32 i = 0; i < 9; ++i)
					{
						const float X = 0.300f - 0.068f * i, Z = -0.070f + 0.0052f * i;
						float Y = 0.f;
						while (Y < 0.2f && M.Skin(V3(X, Y, Z)) < 0.f) Y += 0.001f;
						M.Ball(V3(X, S * Y, Z), V3(0.0105f), Rgb(0.32f, 0.80f, 1.0f, 1.f), 0.002f);
					}
					M.Ball(V3(0.445f, S * 0.026f, -0.004f), V3(0.012f), Rgb(0.32f, 0.80f, 1.0f, 1.f), 0.002f);
				}
				M.Eyes(V3(0.385f, 0.040f, 0.020f), 0.0330f);
				return true;
			}
			if (Name == TEXT("Manta Ray"))
			{
				const Rgb C(0.020f, 0.022f, 0.027f, 0.55f), U(0.66f, 0.66f, 0.64f, 0.5f);
				M.Thin = 0.006f;
				M.Ball(V3(0.110f, 0, 0), V3(0.215f, 0.150f, 0.052f), C, 0.05f);
				M.Cone(V3(-0.060f, 0, 0), V3(-0.210f, 0, 0.004f), 0.040f, 0.014f, C, 0.05f);
				const int32 T = M.Swing(V2(-0.19f, 0.004f), 0.3f, 0.030f, 0.6f);
				M.Cone(V3(-0.200f, 0, 0.004f), V3(-0.600f, 0, 0.010f), 0.0095f, 0.003f, C, 0.012f, T);
				for (float S : Sides)
				{
					const int32 W = M.Wing(0.100f, 0.0f, 0.330f, 0.16f);
					M.Sheet(V3(0.080f, S * 0.030f, 0.0f), S, 0.02f, { V2(0.200f, 0.0f), V2(0.155f, 0.150f), V2(0.060f, 0.330f), V2(-0.060f, 0.500f), V2(-0.110f, 0.560f), V2(-0.095f, 0.440f), V2(-0.115f, 0.300f), V2(-0.170f, 0.150f), V2(-0.230f, 0.040f), V2(-0.230f, 0.0f) }, C, 0.05f, W);
					M.Cone(V3(0.190f, S * 0.060f, 0.0f), V3(0.090f, S * 0.330f, 0.0f), 0.030f, 0.010f, C, 0.05f, W);
					// The horns in front of the mouth.
					M.Upright(V3(0.290f, S * 0.112f, -0.012f), S, 0.10f, { V2(-0.03f, 0.022f), V2(0.060f, 0.018f), V2(0.125f, -0.005f), V2(0.115f, -0.028f), V2(0.050f, -0.030f), V2(-0.03f, -0.022f) }, C, 0.012f);
					M.Ball(V3(0.245f, S * 0.140f, 0.006f), V3(0.0125f), Rgb(0.006f, 0.006f, 0.006f, 1.f), 0.004f);
				}
				M.Hair = [](const V3& P)
				{
					// The wide mouth, and the gills under the body.
					const float Mouth = P.X > 0.27f && FMath::Abs(P.Y) < 0.088f ? -0.030f * Smooth01((0.016f - FMath::Abs(P.Z + 0.004f)) / 0.008f) : 0.f;
					const bool bGills = P.Z < -0.012f && P.X > 0.0f && P.X < 0.20f && FMath::Abs(P.Y) > 0.045f && FMath::Abs(P.Y) < 0.105f;
					return Mouth - (bGills ? 0.006f * Smooth01(1.f - FMath::Abs(FMath::Frac(P.X * 26.f) - 0.5f) * 6.f) : 0.f);
				};
				M.Paint = [U](const V3& P, const V3& N, Rgb& K)
				{
					if (K.A > 0.9f) return;
					K = FMath::Lerp(K, U, Smooth01(-N.Z * 2.2f) * Smooth01((0.44f - FMath::Abs(P.Y)) / 0.10f));
					// Pale shoulders, dark spots under the belly.
					const float Shoulder = FVector2f((P.X - 0.170f) / 0.060f, (FMath::Abs(P.Y) - 0.150f) / 0.080f).Size();
					if (N.Z > 0.2f) K = FMath::Lerp(K, U * 0.8f, 0.8f * Smooth01((1.f - Shoulder) * 2.f));
					if (N.Z < -0.2f && P.X < 0.05f) K = FMath::Lerp(K, Rgb(0.030f, 0.030f, 0.033f, 0.5f), Smooth01(Grain(P * 28.f) * 6.f - 4.2f));
				};
				return true;
			}
			if (Name == TEXT("Moon Jellyfish"))
			{
				// Upright: one body length from the crown of the bell to the end of the arms.
				const Rgb C(0.50f, 0.56f, 0.64f, 0.9f), L(0.60f, 0.46f, 0.58f, 0.85f);
				M.Thin = 0.004f;
				M.Ball(V3(0, 0, 0.300f), V3(0.330f, 0.330f, 0.170f), C, 0.02f);
				for (int32 i = 0; i < 4; ++i)
				{
					const float A = (i + 0.5f) * PI * 0.5f;
					const V3 O(FMath::Cos(A), FMath::Sin(A), 0);
					const int32 T = M.Swing(V2(0.0f, 0.24f), 0.5f, 0.045f, 0.4f, i % 2 ? EMotion::Sway : EMotion::Heave);
					M.Cone(V3(0, 0, 0.220f) + O * 0.060f, V3(0, 0, 0.000f) + O * 0.110f, 0.034f, 0.026f, L, 0.02f, T, 0.7f);
					M.Cone(V3(0, 0, 0.000f) + O * 0.110f, V3(0, 0, -0.320f) + O * 0.080f, 0.026f, 0.007f, L, 0.012f, T, 0.7f);
				}
				for (int32 i = 0; i < 24; ++i)
				{
					const float A = i * 2.f * PI / 24.f, Long = 0.10f + 0.10f * Hash3(i, 3, 7);
					const V3 O(FMath::Cos(A), FMath::Sin(A), 0);
					const int32 T = M.Swing(V2(0.0f, 0.24f), 0.6f, 0.060f, 0.7f, i % 2 ? EMotion::Sway : EMotion::Heave);
					M.Cone(V3(0, 0, 0.225f) + O * 0.300f, V3(0, 0, 0.225f - Long) + O * 0.310f, 0.0065f, 0.0035f, C, 0.006f, T);
				}
				// Hollow below, scalloped at the rim.
				M.Hair = [](const V3& P)
				{
					const float Q = FVector2f(P.X, P.Y).Size();
					const float Under = P.Z < 0.262f && P.Z > 0.10f ? 0.115f * Smooth01((0.285f - Q) / 0.10f) * Smooth01((0.262f - P.Z) / 0.03f) * (Q > 0.13f ? 1.f : 0.3f) : 0.f;
					return -Under + (Q > 0.24f && P.Z > 0.2f ? 0.007f * FMath::Sin(FMath::Atan2(P.Y, P.X) * 16.f) : 0.f);
				};
				M.Paint = [L](const V3& P, const V3& N, Rgb& K)
				{
					const float Q = FVector2f(P.X, P.Y).Size(), A = FMath::Atan2(P.Y, P.X);
					if (P.Z > 0.27f)
					{
						// The four horseshoes seen through the bell.
						const V3 In(FMath::Abs(P.X), FMath::Abs(P.Y), 0);
						const float Ring = FMath::Abs((In - V3(0.082f, 0.082f, 0)).Size() - 0.052f);
						K = FMath::Lerp(K, Rgb(0.52f, 0.24f, 0.46f, 0.85f), 0.85f * Smooth01((0.018f - Ring) / 0.010f));
						K = FMath::Lerp(K, Rgb(0.74f, 0.78f, 0.84f, 0.9f), 0.35f * Smooth01(FMath::Abs(FMath::Sin(A * 16.f)) * 3.f - 2.f) * Smooth01((Q - 0.15f) / 0.05f));
					}
				};
				return true;
			}
			FFish F;
			if (Name == TEXT("Blue Whale"))
			{
				F.Deep = 0.070f; F.Flat = 0.98f; F.Thick = 0.16f; F.Snout = 0.030f; F.Stem = 0.016f; F.StemX = -0.41f; F.Tail = 0.12f; F.bFlukes = true;
				F.Dorsal = V2(-0.24f, 0.012f); F.DorsalLength = 0.05f; F.Pectoral = V2(0.24f, 0.115f); F.Sway = 0.045f;
				F.Back = Rgb(0.085f, 0.125f, 0.165f, 0.6f); F.Belly = Rgb(0.22f, 0.27f, 0.30f, 0.6f); F.Line = -0.03f;
				Fish(M, F);
				// Broad lower jaw with its throat pleats.
				M.Cone(V3(0.455f, 0, -0.012f), V3(0.24f, 0, -0.022f), 0.030f, 0.060f, F.Belly, 0.03f, NoLimb, 1.12f);
				M.Eyes(V3(0.335f, 0.061f, -0.016f), 0.0035f);
				M.Hair = [](const V3& P) { return P.Z < -0.028f && P.X > 0.02f ? 0.0030f * FMath::Sin(FMath::Atan2(P.Y, -P.Z) * 34.f) * Smooth01((P.X - 0.02f) / 0.08f) : 0.f; };
				const TFunction<void(const V3&, const V3&, Rgb&)> Base = M.Paint;
				M.Paint = [Base](const V3& P, const V3& N, Rgb& C) { Base(P, N, C); C = FMath::Lerp(C, Rgb(0.27f, 0.33f, 0.37f, 0.6f), 0.55f * Smooth01(Grain(P * 55.f) * 3.5f - 1.9f)); };
				return true;
			}
			if (Name == TEXT("Dolphin"))
			{
				F.Deep = 0.092f; F.Flat = 0.92f; F.Thick = 0.13f; F.Snout = 0.016f; F.Stem = 0.017f; F.StemX = -0.40f; F.Tail = 0.125f; F.bFlukes = true;
				F.Dorsal = V2(0.04f, 0.095f); F.DorsalLength = 0.14f; F.Pectoral = V2(0.24f, 0.125f); F.Sway = 0.065f;
				F.Back = Rgb(0.095f, 0.115f, 0.135f, 0.85f); F.Belly = Rgb(0.62f, 0.62f, 0.62f, 0.85f); F.Line = -0.015f; F.Soft = 0.035f;
				Fish(M, F);
				M.Ball(V3(0.355f, 0, 0.018f), V3(0.065f, 0.052f, 0.052f), F.Back, 0.03f);
				M.Cone(V3(0.40f, 0, -0.012f), V3(0.49f, 0, -0.018f), 0.026f, 0.014f, F.Back, 0.012f, NoLimb, 1.15f);
				M.Eyes(V3(0.365f, 0.053f, 0.0f), 0.0075f);
				return true;
			}
			if (Name == TEXT("Great White Shark"))
			{
				F.Deep = 0.098f; F.Flat = 0.84f; F.Thick = 0.12f; F.Snout = 0.014f; F.Stem = 0.018f; F.StemX = -0.36f; F.Tail = 0.175f; F.TailLow = 0.145f;
				F.Dorsal = V2(0.10f, 0.115f); F.DorsalLength = 0.135f; F.Pectoral = V2(0.20f, 0.205f); F.Sway = 0.075f;
				F.Back = Rgb(0.105f, 0.115f, 0.12f, 0.45f); F.Belly = Rgb(0.66f, 0.66f, 0.64f, 0.45f); F.Line = -0.018f; F.Soft = 0.012f;
				Fish(M, F);
				M.Eyes(V3(0.405f, 0.040f, 0.012f), 0.0085f);
				M.Upright(V3(-0.24f, 0, 0.045f), 1.f, 0.f, { V2(0, 0), V2(-0.03f, 0.028f), V2(-0.045f, 0.026f), V2(-0.035f, 0) }, F.Back, 0.01f);
				M.Upright(V3(-0.25f, 0, -0.045f), 1.f, 0.f, { V2(0, 0), V2(-0.03f, -0.028f), V2(-0.045f, -0.026f), V2(-0.035f, 0) }, F.Back, 0.01f);
				// A mouth set back under the snout, and gill slits.
				M.Hair = [](const V3& P)
				{
					const float Side = FMath::Abs(P.Y);
					if (Side > 0.035f && P.X > 0.205f && P.X < 0.285f && FMath::Abs(P.Z) < 0.045f) return -0.007f * Smooth01(1.f - FMath::Abs(FMath::Frac((P.X + P.Z * 0.2f) * 62.f) - 0.5f) * 6.f);
					const float Jaw = FMath::Abs((P.X - 0.43f) + Side * Side * 22.f + (P.Z + 0.045f) * 0.2f);
					return P.Z < -0.012f && P.X > 0.33f && Jaw < 0.007f ? -0.010f * (1.f - Jaw / 0.007f) : 0.f;
				};
				return true;
			}
			if (Name == TEXT("Sardine School"))
			{
				F.Deep = 0.088f; F.Flat = 0.52f; F.Thick = 0.10f; F.Snout = 0.016f; F.Stem = 0.017f; F.StemX = -0.36f; F.Tail = 0.105f; F.TailLow = 0.105f;
				F.Dorsal = V2(0.05f, 0.060f); F.DorsalLength = 0.095f; F.Pectoral = V2(0.24f, 0.075f); F.Sway = 0.085f;
				F.Back = Rgb(0.035f, 0.10f, 0.13f, 0.95f); F.Belly = Rgb(0.70f, 0.72f, 0.72f, 0.95f); F.Line = 0.030f; F.Soft = 0.012f;
				Fish(M, F);
				M.Eyes(V3(0.40f, 0.030f, 0.012f), 0.0150f);
				const TFunction<void(const V3&, const V3&, Rgb&)> Base = M.Paint;
				M.Paint = [Base](const V3& P, const V3& N, Rgb& C)
				{
					Base(P, N, C);
					const V2 Spot((FMath::Frac(P.X * 13.f) - 0.5f) / 13.f, P.Z - 0.012f);
					if (P.X < 0.28f && P.X > -0.28f && Spot.Size() < 0.0085f) C = Rgb(0.02f, 0.035f, 0.045f, 0.9f);
				};
				return true;
			}
			if (Name == TEXT("Flatfish"))
			{
				const Rgb C(0.17f, 0.115f, 0.062f, 0.35f);
				M.bTrunkMoves = true; M.Trunk.Motion = EMotion::Heave; M.Trunk.Strength = 0.05f; M.Trunk.Wave = 1.4f; M.WaveFrom = 0.35f;
				M.Ball(V3(0.06f, 0, 0), V3(0.36f, 0.205f, 0.036f), C, 0.02f);
				M.Cone(V3(0.30f, 0, 0), V3(0.445f, 0.010f, 0.002f), 0.050f, 0.022f, C, 0.03f, NoLimb, 1.5f);
				for (float S : Sides)
				{
					M.Sheet(V3(0, 0, 0), S, 0.f, { V2(0.33f, 0.08f), V2(0.20f, 0.225f), V2(0.02f, 0.275f), V2(-0.16f, 0.21f), V2(-0.28f, 0.055f), V2(-0.2f, 0.0f), V2(0.3f, 0.0f) }, C * 0.85f, 0.02f);
					M.Sheet(V3(-0.28f, 0, 0), S, 0.f, { V2(0.02f, -0.004f), V2(0.0f, 0.03f), V2(-0.16f, 0.085f), V2(-0.20f, 0.055f), V2(-0.21f, -0.004f) }, C * 0.85f, 0.02f);
				}
				// Both eyes on the upper side.
				for (float Y : { 0.0f, 0.062f })
				{
					M.Ball(V3(0.345f, Y, 0.036f), V3(0.024f, 0.022f, 0.022f), C * 1.2f, 0.012f);
					M.Ball(V3(0.350f, Y, 0.052f), V3(0.011f), Rgb(0.006f, 0.006f, 0.005f, 1.f), 0.002f);
				}
				M.Paint = [](const V3& P, const V3& N, Rgb& K)
				{
					if (N.Z < -0.3f) { K = Rgb(0.62f, 0.60f, 0.55f, 0.35f); return; }
					if (K.A > 0.9f) return;
					K = FMath::Lerp(K, Rgb(0.055f, 0.036f, 0.022f, 0.35f), Smooth01(Grain(P * 17.f) * 3.f - 1.4f));
					K = FMath::Lerp(K, Rgb(0.42f, 0.33f, 0.21f, 0.35f), Smooth01(Grain(P * 38.f + V3(5.f)) * 4.f - 2.8f));
				};
				return true;
			}
			// Anglerfish: a mouth with a lantern.
			const Rgb C(0.030f, 0.020f, 0.018f, 0.45f);
			M.bTrunkMoves = true; M.Trunk.Motion = EMotion::Sway; M.Trunk.Strength = 0.07f; M.Trunk.Wave = 0.8f; M.WaveFrom = 0.0f;
			M.Ball(V3(0.10f, 0, 0), V3(0.28f, 0.200f, 0.235f), C, 0.04f);
			M.Cone(V3(-0.08f, 0, 0), V3(-0.32f, 0, 0.0f), 0.15f, 0.045f, C, 0.06f, NoLimb, 0.7f);
			M.Cone(V3(0.16f, 0, -0.15f), V3(0.36f, 0, -0.075f), 0.085f, 0.055f, C, 0.03f, NoLimb, 1.7f);
			M.Upright(V3(-0.30f, 0, 0), 1.f, 0.f, { V2(0, 0.04f), V2(-0.17f, 0.115f), V2(-0.22f, 0.06f), V2(-0.20f, 0.0f), V2(-0.22f, -0.06f), V2(-0.17f, -0.115f), V2(0, -0.04f) }, C * 1.5f, 0.02f);
			M.Upright(V3(-0.08f, 0, 0.14f), 1.f, 0.f, { V2(0.03f, 0), V2(-0.06f, 0.10f), V2(-0.15f, 0.07f), V2(-0.16f, -0.02f) }, C * 1.5f, 0.02f);
			M.Upright(V3(-0.10f, 0, -0.13f), 1.f, 0.f, { V2(0.0f, 0), V2(-0.08f, -0.08f), V2(-0.14f, -0.05f), V2(-0.12f, 0.02f) }, C * 1.5f, 0.02f);
			for (int32 i = 0; i < 9; ++i)
			{
				const float A = (i - 4) * 0.27f, X = 0.14f + 0.235f * FMath::Cos(A), Y = 0.17f * FMath::Sin(A), L = 0.07f + 0.035f * ((i * 7) % 3);
				M.Cone(V3(X, Y, -0.07f), V3(X + 0.008f, Y * 0.97f, -0.07f + L), 0.0085f, 0.003f, Rgb(0.55f, 0.55f, 0.48f, 0.8f), 0.003f);
				M.Cone(V3(X - 0.02f, Y * 0.92f, 0.060f), V3(X - 0.012f, Y * 0.92f, 0.060f - L * 0.75f), 0.0080f, 0.003f, Rgb(0.55f, 0.55f, 0.48f, 0.8f), 0.003f);
			}
			M.Cone(V3(0.22f, 0, 0.20f), V3(0.34f, 0, 0.36f), 0.011f, 0.007f, C, 0.02f);
			M.Cone(V3(0.34f, 0, 0.36f), V3(0.49f, 0, 0.315f), 0.007f, 0.006f, C, 0.01f);
			M.Ball(V3(0.505f, 0, 0.295f), V3(0.026f), Rgb(0.45f, 1.0f, 0.85f, 1.f), 0.006f);
			M.Eyes(V3(0.285f, 0.125f, 0.115f), 0.017f);
			for (float S : Sides) M.Sheet(V3(-0.05f, S * 0.13f, -0.04f), S, 0.1f, { V2(0.04f, 0), V2(0.02f, 0.10f), V2(-0.06f, 0.12f), V2(-0.09f, 0.06f), V2(-0.05f, 0) }, C * 1.5f, 0.02f);
			M.Hair = [](const V3& P)
			{
				// The gape: a deep slot between the jaws.
				const float Gape = FMath::Abs(P.Z + 0.005f - 0.10f * (P.X - 0.2f));
				const float Slot = P.X > 0.18f ? -0.07f * Smooth01((P.X - 0.18f) / 0.08f) * Smooth01((0.055f - Gape) / 0.03f) : 0.f;
				return (P.Z < 0.22f && FMath::Abs(P.Y) < 0.19f ? Slot : 0.f) + 0.006f * (Grain(P * 36.f) - 0.5f);
			};
			return true;
		}

		FBody Model(int32 Species)
		{
			const FString Name(PlanetFauna::GetSpecies(Species).Name);
			FBody M;
			if (LandBody(M, Name)) return M;
			if (Name == TEXT("Sand Crab")) Crab(M, Rgb(0.46f, 0.30f, 0.16f, 0.4f), Rgb(0.50f, 0.36f, 0.22f, 0.4f), 1.f);
			else if (Name == TEXT("Desert Scorpion")) Scorpion(M);
			else if (Name == TEXT("Plains Locust")) Locust(M);
			else if (PlanetFauna::GetSpecies(Species).Medium == PlanetFauna::EHabitat::Air) AirBody(M, Name);
			else SeaBody(M, Name);
			return M;
		}
	}

	FString AssetName(int32 Species)
	{
		return FString(TEXT("SM_Fauna_")) + FString(PlanetFauna::GetSpecies(Species).Name).Replace(TEXT(" "), TEXT(""));
	}

	FStance StanceOf(int32 Species)
	{
		const FVector4f S = Model(Species).Stance;
		return { S.X, S.Y, S.Z, S.W };
	}

	PlanetSkin::FMesh Build(int32 Species, float Cell)
	{
		FBody M = Model(Species);
		return PlanetSkin::MakeMesh(M, Cell);
	}
}

int32 UPlanetFaunaModelLibrary::SpeciesCount()
{
	return PlanetFauna::NumSpecies();
}

UStaticMesh* UPlanetFaunaModelLibrary::BuildAsset(int32 Species, const FString& Folder, UMaterialInterface* Material)
{
	const float Cells[] = { 1.f / 130.f, 1.f / 64.f, 1.f / 34.f };
	const float Screens[] = { 1.f, 0.16f, 0.05f };
	TArray<PlanetSkin::FMesh> Levels;
	for (float Cell : Cells) Levels.Add(PlanetFaunaModel::Build(Species, Cell));
	// Wings, legs and tails leave the box of the body at rest.
	return PlanetSkin::WriteAsset(Folder, PlanetFaunaModel::AssetName(Species), Levels, Screens, Material, FVector(15.0, 15.0, 40.0));
}

bool UPlanetFaunaModelLibrary::Picture(int32 Species, const FString& File, int32 Width, int32 Height)
{
	using namespace PlanetFaunaModel;
	const PlanetSkin::FBody M = Model(Species);
	const FBox3f Box = M.Bounds();
	const FVector3f Middle = Box.GetCenter();
	const float Size = Box.GetExtent().Size();
	const FVector3f Back = FVector3f(0.62f, -0.70f, 0.36f).GetSafeNormal();
	const FVector3f Right = FVector3f::CrossProduct(FVector3f::UpVector, Back).GetSafeNormal() * -1.f;
	const FVector3f Up = FVector3f::CrossProduct(Right, Back).GetSafeNormal() * -1.f;
	const FVector3f Sun = FVector3f(0.45f, -0.45f, 0.8f).GetSafeNormal();
	TArray<FColor> Pixels;
	Pixels.SetNumUninitialized(Width * Height);
	ParallelFor(Height, [&](int32 Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			const float U = (X + 0.5f - Width * 0.5f) / (Height * 0.5f), V = -(Y + 0.5f - Height * 0.5f) / (Height * 0.5f);
			FVector3f P = Middle + (Right * U + Up * V * (Up.Z >= 0.f ? 1.f : -1.f)) * Size * 0.80f + Back * Size * 1.5f;
			FLinearColor C(0.35f, 0.40f, 0.46f);
			float Along = 0.f;
			for (int32 Step = 0; Step < 220 && Along < Size * 3.f; ++Step)
			{
				const float D = M.Skin(P);
				if (D < 0.0007f)
				{
					const FVector3f N = M.Gradient(P, 0.0015f).GetSafeNormal();
					const FLinearColor K = M.ColorAt(P, N);
					const float Lit = FMath::Max(0.f, FVector3f::DotProduct(N, Sun)), Sky = 0.5f + 0.5f * N.Z;
					const float Shine = FMath::Pow(FMath::Max(0.f, FVector3f::DotProduct(N, (Sun + Back).GetSafeNormal())), 40.f) * K.A * 0.35f;
					C = K * (Lit * 1.7f + Sky * 0.55f) + FLinearColor(Shine, Shine, Shine);
					break;
				}
				const float Go = FMath::Clamp(D * 0.6f, 0.0006f, 0.05f);
				P -= Back * Go;
				Along += Go;
			}
			C.A = 1.f;
			Pixels[Y * Width + X] = C.ToFColor(true);
		}
	});
	return FImageUtils::SaveImageByExtension(*File, FImageView(Pixels.GetData(), Width, Height));
}
