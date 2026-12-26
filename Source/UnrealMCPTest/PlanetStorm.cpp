#include "PlanetStorm.h"
#include "Components/DirectionalLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "PlanetDrift.h"
#include "PlanetFaunaView.h"
#include "PlanetGearView.h"
#include "PlanetRandom.h"
#include "PlanetWaves.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralPlanet.h"

static TAutoConsoleVariable<int32> CVarFlashes(TEXT("planet.Flashes"), 3, TEXT("Lightning flashes in any second, 3 at most (R150); 0: the storm thunders without a flash."));

double PlanetStorm::Gust(double Time)
{
	// Two noises that never fall in step; the gust rises on the steep side.
	const double Slow = FMath::PerlinNoise1D(float(FMath::Fmod(Time, 100000.0) / 9.0)), Quick = FMath::PerlinNoise1D(float(FMath::Fmod(Time, 100000.0) / 2.7 + 311.7));
	return FMath::SmoothStep(-0.05, 0.55, Slow + 0.35 * Quick);
}

FVector PlanetStorm::Wind(double Time, double Storm)
{
	Storm = FMath::Clamp(Storm, 0.0, 1.0);
	const FVector Breeze = PlanetWaves::Wind(Time);
	// The gust shows its front a little before it blows its hardest, and veers.
	const double G = Gust(Time), Veer = 0.35 * (G - 0.4) * (0.4 + Storm) + 0.2 * FMath::PerlinNoise1D(float(FMath::Fmod(Time, 100000.0) / 5.3 + 77.0));
	// 2 to 6 m/s in fair weather, 11 with gusts of 27 in the storm.
	const double Speed = Breeze.Size() * (1.0 + 1.8 * G) + Storm * (900.0 + 1500.0 * G);
	return Breeze.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector).RotateAngleAxisRad(Veer, FVector::UpVector) * Speed;
}

double PlanetStorm::Bend(double Speed)
{
	const double Share = Speed / 130.0;
	return Share < 2.0 ? Share : 2.0 + 2.5 * (1.0 - FMath::Exp((2.0 - Share) / 5.0));
}

int32 PlanetStorm::FLimiter::Grant(double Now, int32 Wanted, double Lasting)
{
	Ends.RemoveAll([Now](double End) { return End <= Now - 1.0; });
	const int32 Given = FMath::Clamp(Most - Ends.Num(), 0, Wanted);
	for (int32 i = 0; i < Given; ++i) Ends.Add(Now + Lasting * i / FMath::Max(1, Wanted));
	return Given;
}

bool PlanetStorm::FClock::Step(double Now, double Storm, FFlash& Out)
{
	if (Storm < 0.15) { Next = -1.0; return false; }
	const double Mean = FMath::Lerp(40.0, 6.0, FMath::SmoothStep(0.15, 0.9, Storm));
	if (Next < 0.0) Next = Now + Mean * Rng.FRand();
	if (Now < Next) return false;
	// Waits of chance, never two at once.
	Next = Now + 1.2 + Mean * -FMath::Loge(FMath::Max(0.02f, Rng.FRand()));
	Out.At = Now;
	Out.bGround = Rng.FRand() < 0.4f;
	// Most of them far off; one ground strike in seven close by, never on the player.
	const double Far = Out.bGround && Rng.FRand() < 0.15f ? Rng.FRandRange(4500.f, 28000.f) : FMath::Lerp(35000.0, 550000.0, FMath::Square(double(Rng.FRand())));
	const double Way = Rng.FRand() * 2.0 * UE_DOUBLE_PI;
	Out.Off = FVector2D(FMath::Cos(Way), FMath::Sin(Way)) * Far;
	Out.Strokes = 1 + Rng.RandRange(0, 2);
	Out.Seed = Rng.RandRange(1, 1 << 30);
	return true;
}

double PlanetStorm::Light(double Since, int32 Strokes)
{
	double Sum = 0.0;
	for (int32 i = 0; i < Strokes; ++i)
	{
		const double T = Since - i * StrokeGap;
		if (T >= 0.0) Sum = FMath::Max(Sum, (i ? 0.65 : 1.0) * FMath::Exp(-T / (i + 1 == Strokes ? 0.075 : 0.04)));
	}
	return Sum < 0.004 ? 0.0 : Sum;
}

double PlanetStorm::Nearness(double DistanceCm)
{
	return FMath::Square(FMath::Clamp(1.0 - DistanceCm / 1.2e6, 0.0, 1.0)) * 35000.0 / (35000.0 + DistanceCm) + 0.15 * FMath::Clamp(1.0 - DistanceCm / 1.2e6, 0.0, 1.0);
}

void PlanetStorm::Bolt(int32 Seed, const FVector& From, const FVector& To, TArray<FSegment>& Out)
{
	FRandomStream Rng(PlanetRandom::Numbered(Seed, 5));
	Out.Reset();
	struct FPath { FVector A, B; float Width; int32 Depth; };
	TArray<FPath> Todo = { { From, To, 1.f, 0 } };
	while (Todo.Num())
	{
		const FPath P = Todo.Pop();
		// Broken in halves again and again, each middle thrown aside by a share of the length.
		TArray<FVector> Line = { P.A, P.B };
		const int32 Cuts = P.Depth == 0 ? 8 : 5;
		double Throw = 0.16 * FVector::Dist(P.A, P.B);
		for (int32 c = 0; c < Cuts; ++c, Throw *= 0.52)
		{
			TArray<FVector> Next;
			for (int32 i = 0; i + 1 < Line.Num(); ++i)
			{
				const FVector Aside = FVector::VectorPlaneProject(FVector(Rng.VRand()), (P.B - P.A).GetSafeNormal());
				Next.Add(Line[i]);
				Next.Add((Line[i] + Line[i + 1]) * 0.5 + Aside * Throw);
			}
			Next.Add(Line.Last());
			Line = MoveTemp(Next);
		}
		for (int32 i = 0; i + 1 < Line.Num(); ++i)
		{
			// A branch thins out to nothing, the trunk does not.
			const float T = float(i) / (Line.Num() - 1);
			Out.Add({ Line[i], Line[i + 1], P.Width * (P.Depth ? 1.f - 0.8f * T : 1.f) });
			if (P.Depth < 2 && i > Line.Num() / 8 && Rng.FRand() < (P.Depth ? 0.035f : 0.033f))
			{
				// Downwards and outwards, as the trunk goes.
				const FVector Down = (P.B - P.A).GetSafeNormal(), Side = FVector::VectorPlaneProject(FVector(Rng.VRand()), Down).GetSafeNormal();
				const double Long = FVector::Dist(Line[i], P.B) * Rng.FRandRange(0.2f, 0.55f);
				Todo.Add({ Line[i], Line[i] + (Down * 0.8 + Side * 0.75).GetSafeNormal() * Long, P.Width * 0.4f, P.Depth + 1 });
			}
		}
	}
}

void UPlanetStorm::Strike(float Metres) { Ask = Metres; }

void UPlanetStorm::Flash(AProceduralPlanet& Planet, const FVector& Eye, const PlanetStorm::FFlash& F)
{
	using namespace PlanetStorm;
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Up = Planet.UpAt(Eye);
	FVector East, North;
	Up.FindBestAxisVectors(East, North);
	FVector Foot = Planet.SurfacePoint(Planet.DirectionAt(Eye + East * F.Off.X + North * F.Off.Y));
	const double Away = FVector::Dist(Foot, Eye);
	Thunder.Add({ ThunderAfter(Away), float(Nearness(Away)) });
	++Flashes;
	Strokes = Limiter.Grant(Now, FMath::Min(F.Strokes, FMath::Clamp(CVarFlashes.GetValueOnGameThread(), 0, FLimiter::Most)), F.Strokes * StrokeGap);
	const FVector Zenith = Planet.UpAt(Foot);
	if (F.bGround)
	{
		++Strikes;
		// The tallest thing around takes it.
		APawn* Player = nullptr;
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) Player = PC->GetPawn();
		FVector Tip;
		if (Away < 60000.0 && Planet.Fauna) Planet.Fauna->Startle(Foot, 25000.0);
		if (Player && Away < 60000.0 && Planet.StruckTree(Foot, 3000.0, *Player, Foot, Tip))
		{
			++Trees;
			if (UPlanetGearComponent* Gear = GetOwner()->FindComponentByClass<UPlanetGearComponent>()) Gear->Ignite(Foot, 90.0);
			Foot = Tip;
		}
		if (Away < 60000.0)
		{
			if (!Smoke) Smoke = UPlanetDrift::MakeCloud(Planet);
			if (Smoke) Smoke->SetWorldLocation(Foot);
			Puff = Now;
		}
	}
	if (Strokes < 1) return;
	Began = Now;
	Near = float(FMath::Clamp(1.0 - Away / 6.0e5, 0.08, 1.0));

	if (!Channel)
	{
		UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Bolt.M_Bolt"));
		if (!Look) return;
		Channel = NewObject<UProceduralMeshComponent>(&Planet, NAME_None, RF_Transient);
		Channel->SetupAttachment(Planet.GetRootComponent());
		Channel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Channel->SetCanEverAffectNavigation(false);
		Channel->SetCastShadow(false);
		Channel->SetVisibleInRayTracing(false);
		Channel->bAffectDynamicIndirectLighting = false;
		Channel->bAffectDistanceFieldLighting = false;
		Channel->RegisterComponent();
		ChannelSkin = UMaterialInstanceDynamic::Create(Look, Channel);
		GlowSkin = UMaterialInstanceDynamic::Create(Look, Channel);
		GlowSkin->SetScalarParameterValue(TEXT("Round"), 1.f);
	}
	// Counted from the foot of the bolt, in the planet's own space: it stays where it struck while the world turns.
	const FTransform Home = Planet.GetActorTransform();
	const double Base = Planet.CloudFloor() + 6000.0;
	const FVector Cloud = Planet.SurfacePoint(Planet.DirectionAt(Foot + (East * FMath::Sin(double(F.Seed)) + North * FMath::Cos(double(F.Seed))) * 12000.0)) + Zenith * Base;
	Channel->SetRelativeLocation(Home.InverseTransformPositionNoScale(Foot));
	const FVector EyeHere = Home.InverseTransformVectorNoScale(Eye - Foot);
	TArray<FVector> Points, Normals;
	TArray<FVector2D> Across;
	TArray<int32> Faces;
	auto Quad = [&](const FVector& A, const FVector& B, const FVector& Half, const FVector& HalfB)
	{
		const int32 V = Points.Num();
		Points.Append({ A - Half, A + Half, B + HalfB, B - HalfB });
		Across.Append({ FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1) });
		for (int32 i = 0; i < 4; ++i) Normals.Add(FVector::UpVector);
		Faces.Append({ V, V + 1, V + 2, V, V + 2, V + 3 });
	};
	Channel->ClearAllMeshSections();
	if (F.bGround)
	{
		TArray<FSegment> Parts;
		Bolt(F.Seed, Home.InverseTransformVectorNoScale(Cloud - Foot), FVector::ZeroVector, Parts);
		for (const FSegment& S : Parts)
		{
			const FVector Look = (S.A + S.B) * 0.5 - EyeHere;
			// Never thinner than the picture can draw; the halo is part of the ribbon.
			const double Half = S.Width * FMath::Max(90.0, Look.Size() * 0.012);
			const FVector Side = FVector::CrossProduct((S.B - S.A).GetSafeNormal(), Look.GetSafeNormal()).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector) * Half;
			const FVector Join = (S.B - S.A).GetSafeNormal() * (Half * 0.05);
			Quad(S.A - Join, S.B + Join, Side, Side);
		}
		Channel->CreateMeshSection(0, Points, Faces, Normals, Across, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
		Channel->SetMaterial(0, ChannelSkin);
	}
	// The cloud lights up from within.
	Points.Reset(); Normals.Reset(); Across.Reset(); Faces.Reset();
	const FVector Heart = Home.InverseTransformVectorNoScale(Cloud - Foot), Look = (Heart - EyeHere).GetSafeNormal();
	const FVector Wide = FVector::CrossProduct(Look, Home.InverseTransformVectorNoScale(Up)).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector) * 140000.0, Tall = FVector::CrossProduct(Wide.GetSafeNormal(), Look) * 60000.0;
	Quad(Heart - Tall, Heart + Tall, Wide, Wide);
	Channel->CreateMeshSection(1, Points, Faces, Normals, Across, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
	Channel->SetMaterial(1, GlowSkin);

	if (!Lamp)
	{
		Lamp = NewObject<UDirectionalLightComponent>(&Planet, NAME_None, RF_Transient);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetupAttachment(Planet.GetRootComponent());
		Lamp->SetUsingAbsoluteRotation(true);
		// A tenth of a second: shadows of its own for the whole land would cost far more than they show.
		Lamp->SetCastShadows(false);
		Lamp->SetAtmosphereSunLight(false);
		Lamp->ForwardShadingPriority = -1;
		Lamp->SetLightColor(FLinearColor(0.72f, 0.8f, 1.f));
		Lamp->RegisterComponent();
	}
	Lamp->SetWorldRotation((Eye - Cloud).Rotation());
}

void UPlanetStorm::Show(AProceduralPlanet& Planet, const FVector& Eye, float Storm, float Open, float Day)
{
	using namespace PlanetStorm;
	const double Now = GetWorld()->GetTimeSeconds();
	FFlash F;
	if (Ask > 0.f)
	{
		FVector East, North;
		Planet.UpAt(Eye).FindBestAxisVectors(East, North);
		FVector Way = GetOwner()->GetActorForwardVector();
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager) Way = PC->PlayerCameraManager->GetCameraRotation().Vector();
		F.At = Now;
		F.bGround = true;
		F.Strokes = 3;
		F.Seed = 100 + Strikes * 37;
		F.Off = FVector2D(FVector::DotProduct(Way, East), FVector::DotProduct(Way, North)).GetSafeNormal() * (Ask * 100.0);
		Ask = 0.f;
		Flash(Planet, Eye, F);
	}
	else if (Clock.Step(Now, Storm, F)) Flash(Planet, Eye, F);

	const float Bright = float(Light(Now - Began, Strokes)) * Open;
	if (Channel) Channel->SetVisibility(Bright > 0.f);
	if (Bright > 0.f && ChannelSkin)
	{
		const float Power = FMath::Lerp(14.f, 160.f, Day);
		ChannelSkin->SetScalarParameterValue(TEXT("Power"), Power * Bright);
		GlowSkin->SetScalarParameterValue(TEXT("Power"), Power * 0.05f * Bright);
	}
	if (Lamp)
	{
		Lamp->SetVisibility(Bright > 0.f);
		Lamp->SetIntensity(Bright * Near * FMath::Lerp(1.2f, 2.6f, Day));
	}
	if (Smoke)
	{
		// Bark, earth and steam thrown up, then a wisp.
		const double Since = Now - Puff;
		PlanetDrift::FLook Look;
		Look.Rate = Since < 0.25 ? 260.f : Since < 6.0 ? float(14.0 * (1.0 - Since / 6.0)) : 0.f;
		Look.Color = FLinearColor(0.30f, 0.28f, 0.26f, 0.35f);
		Look.Rise = FVector(0.0, 0.0, Since < 0.25 ? 520.0 : 90.0);
		Look.Fall = FVector(0.0, 0.0, Since < 0.25 ? -380.0 : 6.0);
		Look.Box = FVector(60.0, 60.0, 30.0);
		Look.Small = 25.f;
		Look.Large = 190.f;
		Look.Life = 2.6f;
		UPlanetDrift::Set(Smoke, Look, Wind(Now, Storm) * 0.4);
	}
}
