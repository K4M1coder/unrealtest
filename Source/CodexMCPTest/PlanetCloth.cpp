#include "PlanetCloth.h"

namespace PlanetCloth
{
	// Wool at 0.5 kg/m2: half the density of air times the drag of a plate, over its mass (per cm).
	constexpr double Lift = 0.0156;
	constexpr double FastestAir = 2500.0;
	constexpr double StepRate = 120.0;
	constexpr int32 MostSteps = 12;
}

void PlanetCloth::FSheet::Cut(TConstArrayView<FVector> Top, double Length, int32 NumRows, double Flare)
{
	Columns = Top.Num();
	Rows = NumRows;
	Points.Reset();
	Threads.Reset();
	Reach.Reset();
	Hung = TArray<FVector>(Top);
	Age = 0.0;
	if (Columns < 2 || Rows < 2) return;
	FVector Centre = FVector::ZeroVector;
	for (const FVector& P : Top) Centre += P / Columns;
	for (int32 r = 0; r < Rows; ++r)
	{
		const double Down = double(r) / (Rows - 1);
		for (const FVector& P : Top)
		{
			const FVector Out = FVector::VectorPlaneProject(P - Centre, FVector::UpVector) * (FMath::Lerp(1.0, Flare, Down) - 1.0);
			Points.Add(P + Out - FVector(0.0, 0.0, Length * Down));
		}
	}
	for (int32 i = 0; i < Points.Num(); ++i) Reach.Add(FVector::Dist(Points[i], Points[i % Columns]) * 1.03);
	auto Sew = [this](int32 R, int32 C, int32 R2, int32 C2, double Hold)
	{
		if (R2 < 0 || R2 >= Rows || C2 < 0 || C2 >= Columns) return;
		const int32 A = R * Columns + C, B = R2 * Columns + C2;
		Threads.Add({ A, B, FVector::Dist(Points[A], Points[B]), Hold });
	};
	for (int32 r = 0; r < Rows; ++r)
	{
		for (int32 c = 0; c < Columns; ++c)
		{
			Sew(r, c, r + 1, c, 1.0);
			Sew(r, c, r, c + 1, 1.0);
			Sew(r, c, r + 1, c + 1, 0.5);
			Sew(r, c, r + 1, c - 1, 0.5);
			Sew(r, c, r + 2, c, 0.08);   // folds, but not like paper
			Sew(r, c, r, c + 2, 0.08);
		}
	}
	Before = Points;
}

void PlanetCloth::FSheet::Step(double Dt, TConstArrayView<FVector> Top, const FAir& Air, TConstArrayView<FCapsule> Body)
{
	if (Dt <= 0.0 || Top.Num() != Columns || Points.Num() == 0) return;
	const FVector Jump = Top[0] - Hung[0];
	if (Jump.SizeSquared() > FMath::Square(FMath::Max(200.0, 12000.0 * Dt)))
	{
		for (FVector& P : Points) P += Jump;
		for (FVector& P : Before) P += Jump;
		for (FVector& P : Hung) P += Jump;
	}
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Dt * StepRate), 1, MostSteps);
	const double H = FMath::Min(Dt, MostSteps / StepRate) / Steps;
	const FVector Travel = Top[Columns / 2] - Hung[Columns / 2];
	TArray<FVector> Push;
	Push.SetNumUninitialized(Points.Num());
	for (int32 s = 1; s <= Steps; ++s)
	{
		const double Share = double(s) / Steps;
		Age += H;
		for (int32 r = 0; r < Rows; ++r)
		{
			for (int32 c = 0; c < Columns; ++c)
			{
				const int32 i = r * Columns + c;
				const FVector Across = Points[r * Columns + FMath::Min(c + 1, Columns - 1)] - Points[r * Columns + FMath::Max(c - 1, 0)];
				const FVector Along = Points[FMath::Min(r + 1, Rows - 1) * Columns + c] - Points[FMath::Max(r - 1, 0) * Columns + c];
				const FVector N = FVector::CrossProduct(Across, Along).GetSafeNormal();
				const FVector Speed = (Points[i] - Before[i]) / H;
				FVector Rel = (Air.Flow - Speed).GetClampedToMaxSize(FastestAir);
				// Eddies a hand wide, carried past the cloth.
				const double Eddy = FMath::PerlinNoise3D(FVector(c * 0.31, r * 0.23 - Age * 2.6, Age * 1.1));
				Rel += N * (Eddy * 0.45 * Rel.Size());
				const double Through = FVector::DotProduct(Rel, N);
				// The air never throws the cloth faster than itself.
				const double Gain = FMath::Min(Air.Density * Lift * FMath::Abs(Through), 0.5 / H);
				Push[i] = Air.Gravity + N * (Through * Gain) + (Rel - N * Through) * FMath::Min(Gain * 0.05 + 0.2 * Air.Density, 0.5 / H);
			}
		}
		for (int32 i = Columns; i < Points.Num(); ++i)
		{
			const FVector Was = Points[i];
			Points[i] += (Points[i] - Before[i]) + Push[i] * (H * H);
			Before[i] = Was;
		}
		for (int32 c = 0; c < Columns; ++c)
		{
			Before[c] = Points[c];
			Points[c] = FMath::Lerp(Hung[c], Top[c], Share);
		}
		const FVector Late = Travel * (Share - 1.0);      // where the body was at this step
		for (int32 Pass = 0; Pass < 8; ++Pass)
		{
			for (const FThread& T : Threads)
			{
				const FVector D = Points[T.B] - Points[T.A];
				const double L = D.Size();
				if (L < 1.e-6) continue;
				const double Wa = T.A < Columns ? 0.0 : 1.0, Wb = T.B < Columns ? 0.0 : 1.0;
				if (Wa + Wb == 0.0) continue;
				const FVector Fix = D * ((L - T.Length) / L * T.Hold / (Wa + Wb));
				Points[T.A] += Fix * Wa;
				Points[T.B] -= Fix * Wb;
			}
			for (int32 i = Columns; i < Points.Num(); ++i)
			{
				const FVector D = Points[i] - Points[i % Columns];
				const double L = D.Size();
				if (L > Reach[i]) Points[i] -= D * (1.0 - Reach[i] / L);
			}
			if (Pass % 2 == 0) continue;
			for (int32 i = Columns; i < Points.Num(); ++i)
			{
				for (const FCapsule& B : Body)
				{
					const FVector On = FMath::ClosestPointOnSegment(Points[i], B.A + Late, B.B + Late);
					const FVector D = Points[i] - On;
					const double L = D.Size();
					if (L >= B.Radius) continue;
					Points[i] = On + (L > 1.e-6 ? D / L : FVector::ForwardVector) * B.Radius;
					// Cloth does not slide freely on cloth.
					Before[i] = FMath::Lerp(Before[i], Points[i], 0.15);
				}
			}
		}
	}
	Hung = TArray<FVector>(Top);
}

double PlanetCloth::FSheet::Stretch() const
{
	double Most = 0.0;
	for (const FThread& T : Threads)
	{
		if (T.Hold >= 1.0 && T.Length > 0.0) Most = FMath::Max(Most, FVector::Dist(Points[T.A], Points[T.B]) / T.Length);
	}
	return Most;
}
