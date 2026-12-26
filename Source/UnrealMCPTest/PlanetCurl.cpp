#include "PlanetCurl.h"
#include "NiagaraComponent.h"
#include "PlanetDrift.h"
#include "PlanetHydrology.h"
#include "PlanetWaves.h"
#include "ProceduralPlanet.h"
#include "ProceduralMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "RenderingThread.h"
#include "TextureResource.h"

static TAutoConsoleVariable<int32> CVarCurls(TEXT("planet.Curls"), 1, TEXT("Breaking waves with a lip that folds over near the eye. 0: plain rollers."));

double PlanetCurl::Skew(double Xi)
{
	return FMath::Lerp(0.3, 0.85, FMath::SmoothStep(0.4, 0.8, Xi)) * (1.0 - FMath::SmoothStep(3.3, 4.5, Xi));
}

double PlanetCurl::CrestPhase(double Skew)
{
	double Phase = 1.0;
	for (int32 i = 0; i < 6; ++i) Phase = UE_DOUBLE_HALF_PI - Skew * FMath::Sin(Phase);
	return Phase;
}

double PlanetCurl::BreakDepth(double HsCm)
{
	// Hs (15 / d)^(1/4) = 0.78 d, in metres (PlanetSurf::IsBreaking).
	return 100.0 * FMath::Pow(FMath::Max(HsCm, 0.0) / 100.0 * FMath::Pow(15.0, 0.25) / 0.78, 0.8);
}

double PlanetCurl::Share(double DepthCm, double HsCm, double Xi)
{
	const double Broken = BreakDepth(HsCm);
	return FMath::SmoothStep(Small, Full, HsCm) * (1.0 - FMath::SmoothStep(1.25 * Broken, 1.5 * Broken, DepthCm))
		* FMath::SmoothStep(18.0, 50.0, DepthCm) * (1.0 - FMath::SmoothStep(3.3, 4.5, Xi));
}

double PlanetCurl::Age(double DepthCm, double Slope, double HsCm, double HeightCm)
{
	const double Run = (BreakDepth(HsCm) - DepthCm) / FMath::Max(Slope, 1.0e-3);
	const double Fall = FMath::Sqrt(2.0 * FMath::Max(HeightCm, 5.0) / 981.0);
	return Run / FMath::Max(1.5 * Fall * FMath::Sqrt(981.0 * FMath::Max(DepthCm, 5.0)), 1.0);
}

double PlanetCurl::Throw(double Xi)
{
	return FMath::Lerp(0.45, 1.25, FMath::SmoothStep(0.3, 0.8, Xi));
}

double PlanetCurl::Handed(double Skin)
{
	return FMath::SmoothStep(0.5, 1.0, Skin);
}

FVector PlanetCurl::Facing(const FVector& Over, const FVector& Down, const FVector& Up)
{
	// Along is Up x Sea and the section runs to the shore: this way it points out of the water.
	const FVector N = FVector::CrossProduct(Over, Down).GetSafeNormal(1.0e-6, Up);
	return (N + Up * FMath::Max(0.0, 0.15 - (N | Up))).GetSafeNormal(1.0e-6, Up);
}

int32 PlanetCurl::Slot(double Number, int32 Slots)
{
	const int32 Rest = int32(FMath::Fmod(Number, double(Slots)));
	return Rest < 0 ? Rest + Slots : Rest;
}

double PlanetCurl::Room(double Past, double Crest)
{
	if (Past < -2.0 * Crest) return 0.0;
	return 1.0 - FMath::SmoothStep(RoomFull * UE_DOUBLE_TWO_PI, RoomEnd * UE_DOUBLE_TWO_PI, Past);
}

void PlanetCurl::Section(const FWave& Wave, TArrayView<FVector2D> Out, TArrayView<float> White)
{
	const double H = Wave.Crest - Wave.Trough, Low = Wave.Trough - 0.04 * H;
	const double Steep = Wave.Whole * FMath::SmoothStep(-2.5, 0.0, Wave.Age);
	const double Flown = FMath::Clamp(Wave.Age, 0.0, 1.0);
	// Where the skin gives way to the ocean, both the lip and the roll sink back into a plain wave.
	const double Spent = FMath::SmoothStep(1.0, 1.9, Wave.Age), Froth = Wave.Whole * Spent;
	const double Open = Wave.Whole * FMath::SmoothStep(0.0, 0.45, Flown) * (1.0 - Spent);
	// The tip flies level from the crest and falls to the trough.
	const FVector2D Tip(Wave.Throw * (1.0 + 0.35 * Wave.Rough) * H * Flown, Wave.Crest - H * Flown * Flown);
	const double Width = FMath::Lerp(Wave.Front, 0.9 * H, Steep);
	const double Foot = FMath::Max(Width, Tip.X + 0.3 * H);
	const FVector2D Root(0.12 * Tip.X, Wave.Crest - 0.17 * H);
	for (int32 i = 0; i < Lip + Face; ++i)
	{
		const double Way = double(i + 1) / (Lip + Face);
		// Before it folds: half a wave from the crest to the foot, steeper and steeper. The first points crowd at the crest: they become the lip.
		const double U = i < Lip ? 0.12 * (i + 1) / Lip : 0.12 + 0.88 * (i + 1 - Lip) / Face;
		const FVector2D Plain(U * Width, Low + (Wave.Crest - Low) * (0.5 + 0.5 * FMath::Cos(UE_DOUBLE_PI * U)));
		FVector2D Curl;
		if (i < Lip)
		{
			const double S = double(i + 1) / Lip;
			Curl = FVector2D(Tip.X * S, Wave.Crest - (Wave.Crest - Tip.Y) * S * S);
		}
		else
		{
			// Back under the lip, thicker towards the crest, then down the hollow face: a tube about 1.7 times as long as high.
			constexpr int32 Under = 4;
			const int32 J = i - Lip;
			if (J < Under)
			{
				const double S = 1.0 - double(J + 1) / (Under + 1);
				Curl = FVector2D(Tip.X * FMath::Max(S, 0.12), Wave.Crest - (Wave.Crest - Tip.Y) * S * S - H * (0.03 + 0.14 * (1.0 - S)));
			}
			else
			{
				const double S = double(J - Under + 1) / (Face - Under), R = 1.0 - S;
				const FVector2D A(-0.42 * H * Open, Wave.Crest - 0.45 * H), B(-0.25 * H * Open, Low), C(Foot, Low);
				Curl = Root * (R * R * R) + A * (3.0 * R * R * S) + B * (3.0 * R * S * S) + C * (S * S * S);
			}
		}
		// Landed: a roll of froth, blunt and uneven, pushed by the wave.
		const double Turn = Way * UE_DOUBLE_HALF_PI;
		const double Lump = 1.0 + 0.10 * FMath::Sin(9.0 * Way + 5.0 * Wave.Rough) * FMath::Sin(UE_DOUBLE_PI * Way);
		const FVector2D Roll(FMath::Max((0.95 + 0.45 * Wave.Rough) * H, 6.0) * FMath::Sin(Turn) * Lump, Low + (Wave.Crest - Low) * FMath::Pow(FMath::Cos(Turn), 0.8) * Lump * (1.0 + 0.12 * Wave.Rough));
		Out[i] = FMath::Lerp(FMath::Lerp(Plain, Curl, Open), Roll, Froth);
		const double Edge = i < Lip ? double(i + 1) / Lip : FMath::Max(0.0, 1.0 - (i - Lip) / 4.0);
		const double Torn = Open * (0.25 + 0.75 * Flown) * Edge * Edge;
		White[i] = float(FMath::Clamp(FMath::Lerp(Torn, 1.0 - 0.45 * Way * Way, Froth), 0.0, 1.0));
	}
}

void PlanetCurl::Travel(TConstArrayView<float> Depth, int32 Rows, int32 Steps, double StepCm, double Period, TArrayView<float> Phase, TArrayView<float> Keep)
{
	const double Omega = UE_DOUBLE_TWO_PI / FMath::Max(Period, 0.5);
	constexpr float Dry = 6.f;
	constexpr int32 Even = 5;
	TArray<double> Edge, Kept;
	Edge.Init(-1.0, Rows), Kept.SetNumZeroed(Rows);
	TArray<double> Raw;
	Raw.SetNumZeroed(Rows * Steps);
	for (int32 r = 0; r < Rows; ++r)
	{
		const float* D = &Depth[r * Steps];
		// The open side: from its deepest place back to the first sand. What lies behind is another water.
		int32 Out = 0;
		for (int32 s = 1; s < Steps; ++s) if (D[s] > D[Out]) Out = s;
		if (D[Out] < 30.f) continue;
		Kept[r] = 1.0;
		int32 Land = Out;
		while (Land > 0 && D[Land] >= Dry) --Land;
		if (D[Land] < Dry) Edge[r] = Land + 1.0 - FMath::Clamp((D[Land + 1] - Dry) / FMath::Max(D[Land + 1] - D[Land], 0.1f), 0.f, 1.f);
		double Sum = 0.0;
		for (int32 s = 0; s < Steps; ++s)
		{
			if (s > 0) Sum += Omega * StepCm / FMath::Sqrt(981.0 * FMath::Max(0.5 * (D[s] + D[s - 1]), 15.0));
			Raw[r * Steps + s] = Sum;
			Keep[r * Steps + s] = Edge[r] < 0.0 ? 1.f : float(FMath::SmoothStep(Edge[r] - 4.0, Edge[r] - 2.0, double(s)));
		}
	}
	// Rows that meet no sand arrive with their neighbours.
	TArray<double> Zero;
	Zero.Init(0.0, Rows);
	for (int32 r = 0; r < Rows; ++r)
	{
		double Sum = 0.0, Weight = 0.0;
		for (int32 q = 0; q < Rows; ++q)
		{
			if (Edge[q] < 0.0) continue;
			const double W = FMath::Exp(-0.5 * FMath::Square((q - r) / double(Even))) + 1.0e-9 / (1.0 + FMath::Abs(q - r));
			Sum += W * Edge[q], Weight += W;
		}
		const double At = Weight > 0.0 ? FMath::Clamp(Sum / Weight, 0.0, Steps - 1.001) : 0.0;
		Zero[r] = FMath::Lerp(Raw[r * Steps + int32(At)], Raw[r * Steps + int32(At) + 1], At - int32(At));
	}
	for (int32 s = 0; s < Steps; ++s)
		for (int32 r = 0; r < Rows; ++r)
		{
			double Sum = 0.0, Weight = 0.0;
			for (int32 q = FMath::Max(0, r - 2 * Even); q <= FMath::Min(Rows - 1, r + 2 * Even); ++q)
			{
				if (Kept[q] <= 0.0) continue;
				const double W = FMath::Exp(-0.5 * FMath::Square((q - r) / double(Even)));
				Sum += W * (Raw[q * Steps + s] - Zero[q]), Weight += W;
			}
			Phase[r * Steps + s] = Weight > 0.0 ? float(Sum / Weight) : 0.f;
		}
}

void UPlanetCurl::Tell(double Size)
{
	static const TCHAR* Path = TEXT("/Game/ProceduralPlanet/Explorer/MPC_PlanetWind.MPC_PlanetWind");
	UMaterialParameterCollection* Set = LoadObject<UMaterialParameterCollection>(nullptr, Path);
	if (!Set) return;
	// Planet space, cm, as the ocean shader.
	const FVector At = Now.Dir * CastChecked<AProceduralPlanet>(Mesh->GetOwner())->GetShape().Radius;
	UKismetMaterialLibrary::SetVectorParameterValue(this, Set, TEXT("Curl"), FLinearColor(float(At.X), float(At.Y), float(At.Z), float(Size)));
	UKismetMaterialLibrary::SetVectorParameterValue(this, Set, TEXT("CurlSea"), FLinearColor(float(Now.Sea.X), float(Now.Sea.Y), float(Now.Sea.Z), Now.Period));
}

FVector4 UPlanetCurl::GetSea() const
{
	if (!Now.bReady) return FVector4(0.0, 0.0, 0.0, 0.0);
	for (int32 s = int32(Landward / StepGap); s < Steps; ++s)
	{
		const FPlanetSurfPoint& P = Now.Samples[(Rows / 2) * Steps + s].At;
		if (P.Depth > 60.0) return FVector4(P.Hs, Now.Samples[(Rows / 2) * Steps + s].Slope, PlanetCurl::BreakDepth(P.Hs), P.Period);
	}
	return FVector4(0.0, 0.0, 0.0, Now.Period);
}

void UPlanetCurl::Fold()
{
	State = FVector4(0.0, 0.0, 0.0, 0.0);
	LipAt = FVector::ZeroVector;
	if (Spray) UPlanetDrift::Set(Spray, PlanetDrift::FLook(), FVector::ZeroVector);
	if (!Mesh || !Now.bReady) return;
	Tell(0.0);
	for (int32 i = 0; i < Slots; ++i)
	{
		if (bUsed[i]) Mesh->SetMeshSectionVisible(i, false);
		bUsed[i] = false;
	}
	Now.bReady = false;
	NextRow = -1;
}

void UPlanetCurl::Finish(double Radius)
{
	using namespace PlanetCurl;
	TArray<float> Depth, Phase, Keep;
	Depth.SetNumZeroed(Rows * Steps), Phase.SetNumZeroed(Rows * Steps), Keep.SetNumZeroed(Rows * Steps);
	auto At = [](int32 r, int32 s) { return FMath::Clamp(r, 0, Rows - 1) * Steps + FMath::Clamp(s, 0, Steps - 1); };
	for (int32 r = 0; r < Rows; ++r)
		for (int32 s = 0; s < Steps; ++s)
		{
			// The vertices hold the depth by steps of 6 cm.
			double Sum = 0.0;
			for (int32 k = -1; k <= 1; ++k) Sum += Next.Samples[At(r, s + k)].At.Depth * (k ? 0.25 : 0.5);
			Depth[r * Steps + s] = Next.Samples[r * Steps + s].bSea ? float(Sum) : 0.f;
		}
	Travel(Depth, Rows, Steps, StepGap, Next.Period, Phase, Keep);
	const double Omega = UE_DOUBLE_TWO_PI / FMath::Max(double(Next.Period), 0.5);
	TArray<FVector4f> Picture;
	Picture.SetNumZeroed(Rows * Steps * 2);
	for (int32 r = 0; r < Rows; ++r)
	{
		const double Side = (r - (Rows - 1) / 2) * RowGap;
		for (int32 s = 0; s < Steps; ++s)
		{
			const int32 i = r * Steps + s;
			FSample& Of = Next.Samples[i];
			const double D = Depth[i], HsM = Of.At.Hs / 100.0, Far = s * StepGap - Landward;
			// The slope the wave feels is that of some ten metres of bed, not of a ripple.
			Of.Slope = float(FMath::Clamp((Depth[At(r, s + 4)] - Depth[At(r, s - 4)]) / (8.0 * StepGap), 0.015, 0.5));
			const double Xi = PlanetSurf::Iribarren(Of.Slope, HsM, PlanetSurf::DeepLength(Next.Period));
			Of.Phase = Phase[i];
			Of.Skew = float(PlanetCurl::Skew(Xi));
			Of.Crest = float(CrestPhase(Of.Skew));
			Of.K = float(Omega / FMath::Sqrt(981.0 * FMath::Max(D, 15.0)));
			Of.Rise = float(50.0 * PlanetSurf::HeightAtDepth(HsM, D / 100.0) * FMath::SmoothStep(PlanetSurf::MinRoller, 1.4 * PlanetSurf::MinRoller, HsM));
			Of.Broken = float(FMath::Clamp((HsM * FMath::Pow(15.0 / FMath::Max(D / 100.0, 0.05), 0.25) / FMath::Max(0.0078 * D, 0.001) - 0.9) * 4.0, 0.0, 1.0) * (1.0 - FMath::SmoothStep(3.3, 4.5, Xi)));
			Of.Keep = Keep[i] * float(1.0 - FMath::SmoothStep(0.72 * Reach, 0.98 * Reach, FMath::Sqrt(Side * Side + Far * Far)));
			// A wave lower than a forearm has no lip nor roll to show: a straight bar of white was all one saw of it.
			Of.Skin = float(Share(D, Of.At.Hs, Xi) * FMath::SmoothStep(0.75, 1.0, double(Of.Keep)) * FMath::SmoothStep(10.0, 22.0, double(Of.Rise)));
			Picture[i] = FVector4f(Of.Phase, Of.Rise, Of.Skew, Of.Keep);
			// The ocean only makes room once the skin has risen through it, still of the same shape (Handed).
			Picture[Rows * Steps + i] = FVector4f(float(Handed(Of.Skin)), Of.Broken, 0.f, 0.f);
		}
	}
	UTextureRenderTarget2D* Target = LoadObject<UTextureRenderTarget2D>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/RT_PlanetSurf.RT_PlanetSurf"));
	FTextureRenderTargetResource* To = Target && Target->SizeX == Steps && Target->SizeY == Rows * 2 ? Target->GameThread_GetRenderTargetResource() : nullptr;
	if (!To) return;
	ENQUEUE_RENDER_COMMAND(PlanetSurfStrip)([To, Picture = MoveTemp(Picture)](FRHICommandListImmediate& List)
	{
		if (FRHITexture* Texture = To->GetRenderTargetTexture())
			List.UpdateTexture2D(Texture, 0, FUpdateTextureRegion2D(0, 0, 0, 0, Steps, Rows * 2), Steps * sizeof(FVector4f), reinterpret_cast<const uint8*>(Picture.GetData()));
	});
}

bool UPlanetCurl::LiftAt(const FVector& Dir, double Radius, double Time, double& Lift, double& Share) const
{
	if (!Now.bReady) return false;
	const FVector Off = (Dir - Now.Dir) * Radius;
	const double X = ((Off | Now.Sea) + Landward) / StepGap, Y = (Off | Now.Along) / RowGap + (Rows - 1) / 2;
	if (X < 0.0 || Y < 0.0 || X >= Steps - 1 || Y >= Rows - 1) return false;
	const int32 i = int32(Y) * Steps + int32(X);
	const double Fx = X - int32(X), Fy = Y - int32(Y);
	auto Read = [&](float FSample::* Of) { return FMath::BiLerp(double(Now.Samples[i].*Of), double(Now.Samples[i + 1].*Of), double(Now.Samples[i + Steps].*Of), double(Now.Samples[i + Steps + 1].*Of), Fx, Fy); };
	Share = Read(&FSample::Keep);
	if (Share <= 0.0) return false;
	const double Omega = UE_DOUBLE_TWO_PI / FMath::Max(double(Now.Period), 0.5), Phase = Read(&FSample::Phase) + Omega * Time;
	Lift = (0.8 + 0.2 * FMath::Sin(Omega * Time / 6.0)) * Read(&FSample::Rise) * FMath::Sin(Phase + Read(&FSample::Skew) * FMath::Sin(Phase));
	return true;
}

void UPlanetCurl::Survey(AProceduralPlanet& Planet, const FVector& Shore, const FVector& Sea, double Time)
{
	const FPlanetShape& Shape = Planet.GetShape();
	if (NextRow < 0)
	{
		const bool bMoved = !Now.bReady || FVector::Dist(Now.Dir, Shore) * Shape.Radius > 700.0;
		if (!bMoved && Time - Now.Made < 3.0) return;
		// The way the bed falls around there, not that of the search, one of sixteen.
		FVector Fall = FVector::ZeroVector;
		const FVector Side = FVector::CrossProduct(Shore, Sea).GetSafeNormal(FPlanetHydrology::Tiny);
		for (const FVector& Way : { Sea, Side })
			Fall += Way * (Shape.Height((Shore - Way * (1500.0 / Shape.Radius)).GetSafeNormal()) - Shape.Height((Shore + Way * (1500.0 / Shape.Radius)).GetSafeNormal()));
		Next.Dir = Shore;
		Next.Sea = (Fall - Shore * (Fall | Shore)).GetSafeNormal(FPlanetHydrology::Tiny);
		if (Next.Sea.IsZero() || (Next.Sea | Sea) < 0.3) Next.Sea = Sea;
		Next.Along = FVector::CrossProduct(Next.Dir, Next.Sea).GetSafeNormal(FPlanetHydrology::Tiny);
		Next.Samples.SetNum(Rows * Steps);
		Next.bReady = false;
		NextRow = 0;
	}
	// A few rows a frame; the first strip of a shore comes a little faster.
	for (int32 Todo = Now.bReady ? 4 : 8; Todo > 0 && NextRow < Rows; --Todo, ++NextRow)
	{
		const FVector Foot = Next.Along * ((NextRow - (Rows - 1) / 2) * RowGap / Shape.Radius);
		for (int32 s = 0; s < Steps; ++s)
		{
			FSample& Of = Next.Samples[NextRow * Steps + s];
			Of = FSample();
			FPlanetSurfPoint& At = Of.At;
			const FVector Dir = (Next.Dir + Foot + Next.Sea * ((s * StepGap - Landward) / Shape.Radius)).GetSafeNormal();
			if (!Planet.SurfAt(Dir, At) || At.Depth >= PlanetSurf::FadeDepth) continue;
			Of.bSea = At.Depth >= 4.0;
			Next.Period = float(At.Period);
		}
	}
	if (NextRow < Rows) return;
	NextRow = -1;
	Finish(Shape.Radius);
	Next.bReady = true;
	Next.Made = Time;
	Swap(Now, Next);
	Mesh->SetRelativeLocation(Now.Dir * Shape.Radius);
	Mesh->SetCustomPrimitiveDataVector3(0, Now.Dir * Shape.Radius);
	Mesh->SetCustomPrimitiveDataFloat(8, Now.Period);
	Tell(PlanetCurl::Reach);
}

namespace
{
	double CurlNoise(const FVector& At, double Cell) { return FMath::Clamp(1.6 * FMath::PerlinNoise3D(At / Cell), -1.0, 1.0); }
}

void UPlanetCurl::Build(AProceduralPlanet& Planet, double Time)
{
	using namespace PlanetCurl;
	const FPlanetShape& Shape = Planet.GetShape();
	const double Omega = UE_DOUBLE_TWO_PI / FMath::Max(double(Now.Period), 0.5);
	const double Group = 0.8 + 0.2 * FMath::Sin(Omega * Time / 6.0);
	struct FCrest { double Where = 0.0; bool bIs = false; };
	static thread_local TArray<FCrest> Crests;
	Crests.Reset();
	Crests.SetNum(Rows * Slots);
	const double Shift = Omega * Time / UE_DOUBLE_TWO_PI;
	for (int32 r = 0; r < Rows; ++r)
	{
		const FSample* Row = &Now.Samples[r * Steps];
		for (int32 s = 0; s + 1 < Steps; ++s)
		{
			if (!Row[s].bSea || !Row[s + 1].bSea) continue;
			const double A = (Row[s].Phase - Row[s].Crest) / UE_DOUBLE_TWO_PI + Shift, B = (Row[s + 1].Phase - Row[s + 1].Crest) / UE_DOUBLE_TWO_PI + Shift;
			const double N = FMath::FloorToDouble(B);
			if (B <= A || B - A > 0.8 || N <= A) continue;
			FCrest& C = Crests[Slot(N, Slots) * Rows + r];
			if (!C.bIs) C = FCrest{ s + (N - A) / (B - A), true };
		}
	}
	State = FVector4(0.0, 0.0, 0.0, 0.0);
	LipAt = FVector::ZeroVector;
	double Highest = -1.0;
	Landing = FLanding();
	TArray<FVector> Places, Normals;
	TArray<FVector2D> UV0, UV1, UV2, UV3;
	TArray<FColor> Colors;
	TArray<FProcMeshTangent> Tangents;
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		FCrest* Line = &Crests[Slot * Rows];
		int32 First = -1;
		FLanding Fell;
		Places.SetNum(Rows * Points);
		Colors.SetNum(Rows * Points);
		UV0.SetNumZeroed(Rows * Points), UV1.SetNumZeroed(Rows * Points), UV2.SetNumZeroed(Rows * Points), UV3.SetNumZeroed(Rows * Points);
		for (int32 r = 0; r < Rows; ++r)
		{
			FVector* Out = &Places[r * Points];
			// No crest here: the skin goes down under the bed and waits there.
			auto Skip = [&]()
			{
				const double Down = r > 0 && Line[r - 1].bIs ? 600.0 : 0.0;
				for (int32 i = 0; i < Points; ++i) Out[i] = r > 0 ? Out[i - Points] - Now.Dir * Down : FVector::ZeroVector;
				Line[r].bIs = false;
			};
			if (!Line[r].bIs) { Skip(); continue; }
			const FSample* Row = &Now.Samples[r * Steps];
			// The surface of the roller at a distance along the row, cm.
			auto Mid = [&](double Where, auto Read)
			{
				const int32 i = FMath::Clamp(int32(Where), 0, Steps - 2);
				const double F = FMath::Clamp(Where - i, 0.0, 1.0);
				if (!Row[i].bSea) return Read(Row[i + 1]);
				if (!Row[i + 1].bSea) return Read(Row[i]);
				return FMath::Lerp(Read(Row[i]), Read(Row[i + 1]), F);
			};
			auto Lift = [&](double Where)
			{
				return Mid(Where, [&](const FSample& P) { const double Ph = P.Phase + Omega * Time; return Group * P.Rise * FMath::Sin(Ph + P.Skew * FMath::Sin(Ph)); });
			};
			const double At = Line[r].Where;
			const double Depth = Mid(At, [](const FSample& P) { return P.At.Depth; }), Slope = Mid(At, [](const FSample& P) { return double(P.Slope); });
			const double Hs = Mid(At, [](const FSample& P) { return P.At.Hs; }), K = Mid(At, [](const FSample& P) { return double(P.K); });
			const double Rise = Group * Mid(At, [](const FSample& P) { return double(P.Rise); }), Peak = Mid(At, [](const FSample& P) { return double(P.Crest); });
			const double Xi = PlanetSurf::Iribarren(Slope, Hs / 100.0, PlanetSurf::DeepLength(Now.Period));
			const double Skin = Mid(At, [](const FSample& P) { return double(P.Skin); }), Whole = Handed(Skin);
			// The ocean draws the others whole.
			if (Skin <= 0.0 || Rise < 1.0) { Skip(); continue; }
			const FVector Side = Now.Along * ((r - (Rows - 1) / 2) * RowGap);
			auto Place = [&](double Out_, double Up)
			{
				const FVector Flat = Side + Now.Sea * Out_;
				return Flat + Now.Dir * (Up - Flat.SizeSquared() / (2.0 * Shape.Radius));
			};
			const double Far = At * StepGap - Landward;
			const FVector Here = Now.Dir * Shape.Radius + Place(Far, 0.0);
			const double Sea = PlanetWaves::Height(Here, Time, Depth, Mid(At, [](const FSample& P) { return P.At.Exposure; })) + Tide;
			FWave Wave;
			// The mesh of the ocean clips the crests; the skin gives them back their height.
			Wave.Crest = Rise * (1.0 + 0.08 * Whole);
			Wave.Trough = -Rise;
			Wave.Front = 2.0 * Peak / K;
			Wave.Rough = 0.4 * CurlNoise(Here, 190.0) + 0.35 * CurlNoise(Here, 420.0) + 0.25 * CurlNoise(Here, 900.0);
			// No wave breaks everywhere at once: the lip runs along the crest.
			Wave.Age = Age(Depth, Slope, Hs * Group, 2.0 * Rise) + 1.3 * CurlNoise(Here, 1500.0) + 0.25 * Wave.Rough;
			Wave.Whole = Whole;
			// Where the skin ends it goes under the sea, which is whole again there.
			const auto Ended = [&](int32 To) { return To < 0 || To >= Rows || !Line[To].bIs || FMath::Abs(Line[To].Where - At) * StepGap > 700.0; };
			const double Sunk = Ended(r - 1) || Ended(r + 1) ? 25.0 : FMath::Max(12.0, 0.4 * Rise) * (1.0 - FMath::SmoothStep(0.0, 0.5, Skin));
			Wave.Throw = Throw(Xi);
			FVector2D Front[Lip + Face];
			float Foam[Lip + Face];
			Section(Wave, Front, Foam);
			const double Froth = Whole * FMath::SmoothStep(0.8, 1.9, Wave.Age);
			const double Length = UE_DOUBLE_TWO_PI / K;
			// Each point is the water of its place, as a vertex of the ocean (M_PlanetCurl reads the same).
			auto Water = [&](int32 i, double Where, float Foamy)
			{
				const int32 V = r * Points + i;
				auto Byte = [](double Share_) { return uint8(FMath::Clamp(255.0 * Share_, 0.0, 255.0)); };
				const int32 j = FMath::Clamp(int32(Where), 0, Steps - 2);
				double F = FMath::Clamp(Where - j, 0.0, 1.0);
				if (!Row[j].bSea) F = 1.0;
				else if (!Row[j + 1].bSea) F = 0.0;
				const FPlanetSurfPoint& A = Row[j].At;
				const FPlanetSurfPoint& B = Row[j + 1].At;
				const double Deep = FMath::Lerp(A.Depth, B.Depth, F);
				const FVector Fall = FMath::Lerp(A.Fall, B.Fall, F);
				Colors[V] = FColor(Byte(Deep / 1500.0), Byte(FMath::Lerp(A.Turbid, B.Turbid, F)), Byte(FMath::Lerp(A.Mud, B.Mud, F)), Byte(FMath::Lerp(A.Exposure, B.Exposure, F)));
				UV0[V] = FVector2D(Fall.X, Fall.Y);
				UV1[V] = FVector2D(Fall.Z, Foamy);
				UV2[V] = FVector2D(FMath::Lerp(A.Hs, B.Hs, F), FMath::Lerp(A.Mean, B.Mean, F));
				UV3[V] = FVector2D(FMath::Lerp(A.Apart, B.Apart, F), -Deep);
			};
			for (int32 i = 0; i < Back; ++i)
			{
				const double S = 1.0 - double(i) / (Back - 1), Behind = 1.12 * RoomEnd * Length * S * S;
				const double Up = Sea + Lift(At + Behind / StepGap) + 0.08 * Rise * FMath::Exp(-FMath::Square(Behind / (0.7 * Rise + 1.0))) + (i == 0 ? -6.0 : 1.5) - Sunk;
				Out[i] = Place(Far + Behind, Up);
				Water(i, At + Behind / StepGap, float(Froth * 0.6 * FMath::Square(1.0 - S)));
			}
			for (int32 i = 0; i < Lip + Face; ++i)
			{
				Out[Back + i] = Place(Far - Front[i].X, Sea + Front[i].Y - Sunk);
				Water(Back + i, At - Front[i].X / StepGap, Foam[i]);
			}
			if (Whole > 0.5 && Wave.Age > 0.1 && Wave.Age < 1.0)
			{
				State.Y += 1.0;
				if (2.0 * Rise * FMath::Sin(UE_DOUBLE_PI * Wave.Age) > Highest)
				{
					Highest = 2.0 * Rise * FMath::Sin(UE_DOUBLE_PI * Wave.Age);
					LipAt = Mesh->GetComponentTransform().TransformPosition(Out[Back + Lip - 1]);
				}
			}
			else if (Wave.Age >= 1.0) State.Z += 1.0;
			if (Whole > 0.5 && Wave.Age > 0.85 && Wave.Age < 1.5 && Rise > 12.0)
			{
				if (Fell.Count++ == 0) Fell.First = r;
				Fell.Last = r;
				Fell.Sum += Out[Back + Lip - 1];
				Fell.High = FMath::Max(Fell.High, 2.0 * Rise);
			}
			if (First < 0)
			{
				First = r;
				for (int32 q = 0; q < r; ++q) for (int32 i = 0; i < Points; ++i) Places[q * Points + i] = Out[i] - Now.Dir * 600.0;
			}
		}
		if (First < 0)
		{
			if (bUsed[Slot]) Mesh->SetMeshSectionVisible(Slot, false);
			bUsed[Slot] = false;
			continue;
		}
		State.X += 1.0;
		if (Fell.Count > Landing.Count) Landing = Fell;
		Normals.SetNum(Rows * Points);
		for (int32 r = 0; r < Rows; ++r)
		{
			for (int32 i = 0; i < Points; ++i)
			{
				const FVector Down = Places[r * Points + FMath::Min(i + 1, Points - 1)] - Places[r * Points + FMath::Max(i - 1, 0)];
				const FVector Over = Places[FMath::Min(r + 1, Rows - 1) * Points + i] - Places[FMath::Max(r - 1, 0) * Points + i];
				Normals[r * Points + i] = Facing(Over, Down, Now.Dir);
			}
		}
		if (!Mesh->GetProcMeshSection(Slot) || Mesh->GetProcMeshSection(Slot)->ProcVertexBuffer.Num() == 0)
		{
			TArray<int32> Triangles;
			Triangles.Reserve((Rows - 1) * (Points - 1) * 6);
			for (int32 r = 0; r + 1 < Rows; ++r)
				for (int32 i = 0; i + 1 < Points; ++i)
				{
					const int32 A = r * Points + i, B = A + Points;
					Triangles.Append({ A, A + 1, B, B, A + 1, B + 1 });
				}
			Mesh->CreateMeshSection(Slot, Places, Triangles, Normals, UV0, UV1, UV2, UV3, Colors, Tangents, false);
			Mesh->SetMaterial(Slot, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCurl.M_PlanetCurl")));
		}
		else Mesh->UpdateMeshSection(Slot, Places, Normals, UV0, UV1, UV2, UV3, Colors, Tangents);
		if (!bUsed[Slot]) Mesh->SetMeshSectionVisible(Slot, true);
		bUsed[Slot] = true;
	}
}

void UPlanetCurl::Splash(AProceduralPlanet& Planet, double Time)
{
	PlanetDrift::FLook Look;
	if (Landing.Count > 1)
	{
		// A wave of a metre and a half throws its drops as high as itself.
		Look = PlanetDrift::Burst(FMath::Clamp(Landing.High / 150.0, 0.15, 1.0), 100.0);
		const double Wide = (Landing.Last - Landing.First + 1) * RowGap;
		Look.Rate *= float(FMath::Min(Landing.Count * RowGap / 200.0, 12.0));
		Look.Box = FVector(70.0, Wide, 10.0);
		if (!Spray) Spray = UPlanetDrift::MakeCloud(*GetOwner());
	}
	if (!Spray) return;
	if (Landing.Count > 1)
	{
		const FVector At = Mesh->GetComponentTransform().TransformPosition(Landing.Sum / Landing.Count) + Planet.UpAt(Mesh->GetComponentLocation()) * 15.0;
		Spray->SetWorldLocationAndRotation(At, FRotator(0.0, Planet.GetActorQuat().RotateVector(Now.Sea).Rotation().Yaw, 0.0));
	}
	UPlanetDrift::Set(Spray, Look, PlanetWaves::Wind(Time));
}

void UPlanetCurl::Show(AProceduralPlanet& Planet, const FVector& Shore, const FVector& Sea, bool bOn)
{
	if (Mesh && Mesh->GetOwner() != &Planet) Mesh = nullptr;
	// The skins follow the sea a storm lifts; a tsunami sweeps them away.
	Tide = Planet.SurgeAt(Planet.GetActorTransform().TransformPositionNoScale(Shore * Planet.GetShape().Radius));
	if (!bOn || FMath::Abs(Tide) > 170.0 || CVarCurls.GetValueOnGameThread() == 0) { Fold(); return; }
	const double Began = FPlatformTime::Seconds(), Time = GetWorld()->GetTimeSeconds();
	if (!Mesh)
	{
		Mesh = NewObject<UProceduralMeshComponent>(&Planet);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetVisibleInRayTracing(false);
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->SetupAttachment(Planet.GetRootComponent());
		Mesh->RegisterComponent();
		Mesh->SetCustomPrimitiveDataFloat(3, float(Planet.GetShape().Radius));
	}
	Survey(Planet, Shore, Sea, Time);
	if (Now.bReady)
	{
		Build(Planet, Time);
		Splash(Planet, Time);
	}
	Planet.NearSurf = this;
	State.W = (FPlatformTime::Seconds() - Began) * 1000.0;
}
