#include "PlanetSystemView.h"

#include "Async/Async.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlanetCharacterComponent.h"
#include "PlanetCraft.h"
#include "PlanetNav.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralPlanet.h"

using ESkyKind = PlanetSystem::EKind;
using FSkyBody = PlanetSystem::FBody;

namespace
{
	TAutoConsoleVariable<int32> CVarSun(TEXT("planet.Sun"), 1, TEXT("1: the sun follows the turn of the planet; 0: it stays where it is put (pictures)."));
	TAutoConsoleVariable<float> CVarTime(TEXT("planet.TimeScale"), 1.f, TEXT("Speed of the orbits and of the day (a day is 48 min at 1)."));
	TAutoConsoleVariable<float> CVarSunStep(TEXT("planet.SunStep"), 0.05f, TEXT("The sun moves by steps of this many degrees: each one redraws the shadows."));

	/** Radius of the mesh of a globe before it is scaled, cm. */
	constexpr double GlobeSize = 1000.0;
	/** Vertices along the side of each of the six faces of a globe, minus one. */
	constexpr int32 GlobeQuads = 64;
	/** The sky of stars stands behind everything, cm. */
	constexpr double SkySize = 5.0e10;
	constexpr int32 MostStars = 3000, GlowStars = 6000, SkyRange = 16, DomeQuads = 72;
	constexpr double LeapSeconds = 7.0;

	FAutoConsoleCommandWithWorldAndArgs PlanetLand(TEXT("planet.Land"), TEXT("Goes to the landing site of a body of the system, by its number."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			for (TActorIterator<AProceduralPlanet> It(World); It && Args.Num(); ++It)
			{
				if (It->Systems) It->Systems->Land(FCString::Atoi(*Args[0]));
			}
		}));
}

AProceduralPlanet* UPlanetSystemComponent::Planet() const { return CastChecked<AProceduralPlanet>(GetOwner()); }

FString UPlanetSystemComponent::GetBodyName(int32 Body) const { return System.Bodies.IsValidIndex(Body) ? System.Bodies[Body].Name : FString(); }
FString UPlanetSystemComponent::GetBodyKind(int32 Body) const { return System.Bodies.IsValidIndex(Body) ? FString(PlanetSystem::KindName(System.Bodies[Body].Kind)) : FString(); }

TSharedPtr<UPlanetSystemComponent::FWorld> UPlanetSystemComponent::Make(const FSkyBody& Body, const FPlanetShape* Known)
{
	TSharedPtr<FWorld> Out = MakeShared<FWorld>();
	Out->Shape = Known ? *Known : FPlanetShape::Of(Body);
	const FPlanetShape& Shape = Out->Shape;
	const bool bGround = PlanetSystem::HasGround(Body.Kind);
	const bool bClouds = Shape.HasAir() && (!Shape.IsDry() || Body.Kind == ESkyKind::Dense);
	const FVector Where = Shape.Offset[4];
	const int32 N = GlobeQuads + 1;
	for (int32 Face = 0; Face < 6; ++Face)
	{
		const int32 First = Out->Vertices.Num();
		const FPlanetKey Key{ uint8(Face), 0, 0, 0 };
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const FVector Dir = PlanetKeyDirection(Key, double(i) / GlobeQuads, double(j) / GlobeQuads);
				double Height = 0.0;
				FVector Normal = Dir;
				FLinearColor Colour = Body.Tint;
				if (bGround)
				{
					Height = Shape.Height(Dir);
					if (Height < 0.0 && !Shape.IsDry())
					{
						Colour = FMath::Lerp(FLinearColor(0.02f, 0.09f, 0.11f), FLinearColor(0.006f, 0.02f, 0.05f), float(FMath::Clamp(-Height / 60000.0, 0.0, 1.0)));
					}
					else
					{
						Normal = Shape.Normal(Dir, Shape.Radius * 0.6 / GlobeQuads);
						const FLinearColor W = Shape.Weights(Dir, Height, 1.0);
						const FLinearColor Base = FMath::Lerp(FMath::Lerp(FMath::Lerp(FMath::Lerp(FLinearColor(0.15f, 0.15f, 0.07f), FLinearColor(0.055f, 0.09f, 0.025f), W.G),
							FLinearColor(0.42f, 0.36f, 0.27f), W.B), FLinearColor(0.24f, 0.22f, 0.20f), W.R), FLinearColor(0.78f, 0.82f, 0.86f), W.A);
						Colour = Base * Shape.Tint(Shape.Biome(Dir, Height, W, 1.0), Dir);
					}
				}
				else if (Body.Kind != ESkyKind::Star)
				{
					// Bands along the latitude, torn by the winds, and a few storms.
					const double Torn = FMath::PerlinNoise3D(FVector(Dir.X * 3.0, Dir.Y * 3.0, Dir.Z * 9.0) + Where) * 0.05
						+ FMath::PerlinNoise3D(FVector(Dir.X * 9.0, Dir.Y * 9.0, Dir.Z * 24.0) + Where) * 0.018;
					const double Band = FMath::PerlinNoise1D(float((Dir.Z + Torn) * 9.0 + Where.X));
					const double Fine = FMath::PerlinNoise1D(float((Dir.Z + Torn) * 31.0 + Where.Y));
					const double Storm = FMath::SmoothStep(0.45, 0.6, (double)FMath::PerlinNoise3D(FVector(Dir.X * 2.2, Dir.Y * 2.2, Dir.Z * 5.0) - Where));
					const float Contrast = Body.Kind == ESkyKind::GasGiant ? 1.f : 0.35f;
					const float Light = 1.f + Contrast * float(0.55 * Band + 0.25 * Fine);
					Colour = Body.Tint * Light;
					Colour = FMath::Lerp(Colour, Body.Tint * FLinearColor(1.25f, 0.75f, 0.55f), Contrast * float(0.8 * Storm));
				}
				if (bClouds)
				{
					const double Cover = FMath::PerlinNoise3D(Dir * 3.0 + Where) + 0.5 * FMath::PerlinNoise3D(Dir * 8.0 - Where) + 0.3 * FMath::PerlinNoise3D(Dir * 21.0 + Where);
					const float Cloud = Body.Kind == ESkyKind::Dense ? 0.75f + 0.25f * float(FMath::Clamp(Cover, -1.0, 1.0)) : 0.85f * float(FMath::SmoothStep(0.08, 0.5, double(Cover)));
					Colour = FMath::Lerp(Colour, Body.Kind == ESkyKind::Dense ? Body.Tint : FLinearColor(0.75f, 0.77f, 0.8f), Cloud);
				}
				Colour.A = 1.f;
				// A little under the real ground, which takes over from it when the body becomes the one of reference.
				Out->Vertices.Add(Dir * (GlobeSize * (0.998 + Height / Shape.Radius)));
				Out->Normals.Add(Normal);
				Out->Colors.Add(Colour);
			}
		}
		for (int32 j = 0; j < GlobeQuads; ++j)
		{
			for (int32 i = 0; i < GlobeQuads; ++i)
			{
				const int32 A = First + j * N + i;
				auto Add = [&Out](int32 P, int32 Q, int32 R)
				{
					const FVector Front = FVector::CrossProduct(Out->Vertices[Q] - Out->Vertices[R], Out->Vertices[P] - Out->Vertices[R]);
					if (FVector::DotProduct(Front, Out->Vertices[P]) < 0.0) Swap(Q, R);
					Out->Triangles.Append({ P, Q, R });
				};
				Add(A, A + 1, A + N);
				Add(A + 1, A + N + 1, A + N);
			}
		}
	}
	return Out;
}

void UPlanetSystemComponent::Forget()
{
	for (TArray<FGlobe>* Each : { &Globes, &NextGlobes })
	{
		for (FGlobe& Globe : *Each)
		{
			if (Globe.Pending.IsValid()) Globe.Pending.Wait();
			if (Globe.Mesh.IsValid()) Globe.Mesh->DestroyComponent();
		}
		Each->Empty();
	}
	if (SkyPending.IsValid()) SkyPending.Wait();
	if (NextSky.IsValid()) NextSky.Wait();
	SkyPending = {};
	NextSky = {};
	if (Field.IsValid()) Field->DestroyComponent();
	Stars.Empty();
	LeapTime = -1.0;
}

int32 UPlanetSystemComponent::Number(int32 Body) const
{
	return IsHomeSystem() ? Body : int32((HashCombineFast(GetTypeHash(Here.Cell), uint32(Body) * 2654435761u) & 0x3fffffffu) | 0x40000000u);
}

void UPlanetSystemComponent::Prepare(const PlanetGalaxy::FStar& Star)
{
	using namespace PlanetSystem;
	const bool bHome = Star.Cell == PlanetGalaxy::HomeCell(Galaxy);
	Next = Star;
	if (bHome)
	{
		NextSystem = FSystem::MakeHome(HomeShape->Seed, HomeShape->Radius);
		// One wakes up in the middle of the morning.
		NextSystem.SetMorning(NextSystem.Home, HomeSite, -3.0);
	}
	else NextSystem = FSystem::Make(Star.Seed);
	NextGlobes.Empty();
	NextGlobes.SetNum(NextSystem.Bodies.Num());
	for (int32 i = 0; i < NextGlobes.Num(); ++i)
	{
		TSharedPtr<FPlanetShape> Known = bHome && i == NextSystem.Home ? HomeShape : nullptr;
		NextGlobes[i].Pending = Async(EAsyncExecution::ThreadPool, [Body = NextSystem.Bodies[i], Known]() { return Make(Body, Known.Get()); });
	}
	NextSky = Async(EAsyncExecution::ThreadPool, [Seed = Galaxy, Cell = Star.Cell]()
	{
		TSharedPtr<FSky> Out = MakeShared<FSky>();
		Out->Stars = PlanetGalaxy::Sky(Seed, Cell, SkyRange, MostStars);
		Out->Glow = PlanetGalaxy::Haze(Seed, Cell, GlowStars);
		for (int32 Face = 0; Face < 6; ++Face)
		{
			for (int32 j = 0; j <= DomeQuads; ++j)
			{
				for (int32 i = 0; i <= DomeQuads; ++i)
				{
					const FVector Dir = PlanetKeyDirection(FPlanetKey{ uint8(Face), 0, 0, 0 }, double(i) / DomeQuads, double(j) / DomeQuads);
					Out->Dome.Add(Dir);
					Out->DomeLight.Add(float(PlanetGalaxy::Glow(Seed, Cell, Dir)));
				}
			}
		}
		return Out;
	});
}

void UPlanetSystemComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	Forget();
	Super::EndPlay(Reason);
}

void UPlanetSystemComponent::Restart()
{
	Forget();
	const AProceduralPlanet* Home = Planet();
	Galaxy = Home->Seed;
	HomeShape = MakeShared<FPlanetShape>(Home->GetShape());
	HomeSite = HomeShape->FindSpawnDirection();
	PlanetGalaxy::StarAt(Galaxy, PlanetGalaxy::HomeCell(Galaxy), Here);
	Prepare(Here);
	System = NextSystem;
	Globes = MoveTemp(NextGlobes);
	SkyPending = MoveTemp(NextSky);
	NextGlobes.Empty();
	Reference = System.Home;
	Clock = 0.0;
	bLit = false;
}

FString UPlanetSystemComponent::GetStarName(int32 Star) const
{
	if (!Stars.IsValidIndex(Star)) return FString();
	return PlanetSystem::StarName(Stars[Star].Cell == PlanetGalaxy::HomeCell(Galaxy) ? Galaxy ^ 0x77A1 : Stars[Star].Seed);
}

double UPlanetSystemComponent::GetStarDistance(int32 Star) const
{
	return Stars.IsValidIndex(Star) ? PlanetGalaxy::Distance(Stars[Star], Here) / 1.0e11 : 0.0;
}

FVector UPlanetSystemComponent::GetStarDirection(int32 Star) const
{
	return Stars.IsValidIndex(Star) ? Sky().RotateVector((FVector(Stars[Star].Cell - Here.Cell) + (Stars[Star].Offset - Here.Offset)).GetSafeNormal()) : FVector::ZeroVector;
}

int32 UPlanetSystemComponent::AimedStar(FVector Look, double Degrees) const
{
	const FVector Wanted = Sky().UnrotateVector(Look.GetSafeNormal());
	int32 Best = INDEX_NONE;
	double Nearest = FMath::Cos(FMath::DegreesToRadians(Degrees));
	// The bright ones: the others are dust to the eye.
	for (int32 i = 0; i < FMath::Min(600, Stars.Num()); ++i)
	{
		const double Cos = FVector::DotProduct((FVector(Stars[i].Cell - Here.Cell) + (Stars[i].Offset - Here.Offset)).GetSafeNormal(), Wanted);
		if (Cos > Nearest)
		{
			Nearest = Cos;
			Best = i;
		}
	}
	return Best;
}

bool UPlanetSystemComponent::Leap(int32 Star)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APlanetCraft* Ship = PC ? Cast<APlanetCraft>(PC->GetPawn()) : nullptr;
	if (!Stars.IsValidIndex(Star) || IsLeaping() || !Ship || !Ship->IsCosmic()) return false;
	Prepare(Stars[Star]);
	LeapTime = 0.0;
	bArrived = false;
	return true;
}

void UPlanetSystemComponent::Arrive()
{
	const double Start = FPlatformTime::Seconds();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn) return;
	for (FGlobe& Globe : Globes)
	{
		if (Globe.Pending.IsValid()) Globe.Pending.Wait();
		if (Globe.Mesh.IsValid()) Globe.Mesh->DestroyComponent();
	}
	System = NextSystem;
	Globes = MoveTemp(NextGlobes);
	NextGlobes.Empty();
	SkyPending = MoveTemp(NextSky);
	Here = Next;
	Reference = 0;
	// Out of the zone of the mildest planet, on its lit side, the nose towards it.
	const PlanetSystem::FBody& Goal = System.Bodies[System.Home];
	const FVector To = System.At(System.Home, Clock), Sunward = -To.GetSafeNormal();
	const FVector Aside = FVector::CrossProduct(Sunward, FVector::UpVector).GetSafeNormal();
	const FVector From = To + (Sunward + Aside * 0.7).GetSafeNormal() * FMath::Max(Goal.Influence * 1.1, Goal.Radius * 12.0);
	const FQuat Axes = FQuat::FindBetweenNormals((To - From).GetSafeNormal(), Pawn->GetActorForwardVector());
	const FQuat Turn = Axes * System.SpinAt(0, Clock);
	const FVector At = Pawn->GetActorLocation();
	Planet()->Become(Globes[0].World->Shape, FTransform(Turn, At - Axes.RotateVector(From)), Number(0), false, 1.0);
	bLit = false;
	bArrived = true;
	UE_LOG(LogTemp, Display, TEXT("PlanetSystem: leapt to %s (%s), %d bodies, %.1f ms"), *GetBodyName(0), PlanetGalaxy::Sort(Here.Mass), System.Bodies.Num(), (FPlatformTime::Seconds() - Start) * 1000.0);
}

void UPlanetSystemComponent::ShowStars(const FVector& Eye, const FVector& At, float Dt)
{
	if (LeapTime >= 0.0)
	{
		LeapTime += Dt;
		for (FGlobe& Globe : NextGlobes)
		{
			if (Globe.Pending.IsValid() && Globe.Pending.IsReady()) Globe.World = Globe.Pending.Consume();
		}
		// Half way, as soon as the star and the planet one comes out at are known.
		if (!bArrived)
		{
			const bool bKnown = NextGlobes[0].World && NextGlobes[NextSystem.Home].World && NextSky.IsReady();
			if (LeapTime > LeapSeconds * 0.6 && bKnown) Arrive();
			else LeapTime = FMath::Min(LeapTime, LeapSeconds * 0.62);
		}
		else if (LeapTime > LeapSeconds) LeapTime = -1.0;
	}
	if (SkyPending.IsValid() && SkyPending.IsReady())
	{
		const TSharedPtr<FSky> Made = SkyPending.Consume();
		Stars = Made->Stars;
		if (Field.IsValid()) Field->DestroyComponent();
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetStars.M_PlanetStars"));
		if (!Material) return;
		TArray<FVector> Vertices, Normals;
		TArray<int32> Triangles;
		TArray<FVector2D> Corner, Tail;
		TArray<FLinearColor> Colours;
		auto Add = [&](const FVector& Dir, double Size, const FLinearColor& Colour, double Light)
		{
			FVector T, B;
			Dir.FindBestAxisVectors(T, B);
			const int32 First = Vertices.Num();
			for (int32 k = 0; k < 4; ++k)
			{
				const double X = k == 0 || k == 3 ? -1.0 : 1.0, Y = k < 2 ? -1.0 : 1.0;
				Vertices.Add((Dir + (T * X + B * Y) * Size) * GlobeSize);
				Normals.Add(Dir);
				Corner.Emplace(X, Y);
				// Half the corners trail behind when the ship leaps. The light goes here: a colour has but 256 steps.
				Tail.Emplace(k < 2 ? 1.0 : 0.0, Light);
				Colours.Add(Colour);
			}
			Triangles.Append({ First, First + 1, First + 2, First, First + 2, First + 3 });
		};
		const double Brightest = Stars.Num() ? Stars[0].Light() / FMath::Square(PlanetGalaxy::Distance(Stars[0], Here) / PlanetGalaxy::CellSize) : 1.0;
		for (const PlanetGalaxy::FStar& Star : Stars)
		{
			const FVector Dir = (FVector(Star.Cell - Here.Cell) + (Star.Offset - Here.Offset)).GetSafeNormal();
			// The eye counts in ratios: each step down is a tenth of a scale of five magnitudes and a half.
			const double Bright = Star.Light() / FMath::Square(PlanetGalaxy::Distance(Star, Here) / PlanetGalaxy::CellSize);
			const double Level = FMath::Clamp(1.0 + FMath::LogX(10.0, Bright / Brightest) / 3.6, 0.03, 1.0);
			Add(Dir, FMath::Lerp(0.0011, 0.0034, Level * Level), FMath::Lerp(FLinearColor::White, Star.Colour, 0.75f), 0.06 + 1.5 * Level * Level * Level);
		}
		FRandomStream Rng(7);
		for (const FVector& Dir : Made->Glow) Add(Dir, 0.0009, FLinearColor(0.75f, 0.8f, 1.f), 0.02 + 0.06 * Rng.FRand());
		for (int32 i = 0; i < Made->Dome.Num(); ++i)
		{
			const float Light = Made->DomeLight[i];
			Vertices.Add(Made->Dome[i] * GlobeSize);
			Normals.Add(Made->Dome[i]);
			Corner.Add(FVector2D::ZeroVector);
			Tail.Emplace(0.0, Light * 0.05);
			// Bluish in the arms, warmer towards the heart, where it is the brightest.
			Colours.Add(FMath::Lerp(FLinearColor(0.55f, 0.65f, 1.f), FLinearColor(1.f, 0.85f, 0.65f), FMath::Min(1.f, Light * 1.5f)));
		}
		const int32 Side = DomeQuads + 1, Base = Vertices.Num() - Made->Dome.Num();
		for (int32 Face = 0; Face < 6; ++Face)
		{
			for (int32 k = 0; k < DomeQuads * DomeQuads; ++k)
			{
				const int32 A = Base + Face * Side * Side + (k / DomeQuads) * Side + k % DomeQuads;
				Triangles.Append({ A, A + 1, A + Side, A + 1, A + Side + 1, A + Side });
			}
		}

		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetUsingAbsoluteLocation(true);
		Mesh->SetUsingAbsoluteRotation(true);
		Mesh->SetUsingAbsoluteScale(true);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetVisibleInRayTracing(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->RegisterComponent();
		Mesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, Corner, Tail, TArray<FVector2D>(), TArray<FVector2D>(), Colours, TArray<FProcMeshTangent>(), false, false);
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Material, Mesh);
		Look->SetScalarParameterValue(TEXT("Size"), float(SkySize));
		Mesh->SetMaterial(0, Look);
		Field = Mesh;
		FieldLook = Look;
	}
	if (!Field.IsValid() || !FieldLook.IsValid()) return;
	// They fade in the light of the day, and shine all day long where there is no air.
	const AProceduralPlanet* Ground = Planet();
	const double SunUp = FVector::DotProduct(SunWay, Ground->UpAt(At));
	const double Over = (Ground->AltitudeAt(At) - Ground->SpaceBase()) / 100000.0;   // km over the summits
	const double Thin = FMath::Max(Ground->GetShape().HasAir() ? 0.0 : 1.0, FMath::SmoothStep(1.0, 12.0, Over));
	const double Dark = 1.0 - FMath::SmoothStep(-0.18, 0.02, SunUp);
	const float Shine = float(FMath::Max(Thin, Dark));
	Field->SetVisibility(Shine > 0.01f);
	Field->SetWorldLocationAndRotation(Eye, Sky());
	Field->SetWorldScale3D(FVector(SkySize / GlobeSize));
	FieldLook->SetScalarParameterValue(TEXT("Shine"), Shine);
	// The stars run past during a leap.
	const double T = LeapTime / LeapSeconds;
	const double Run = LeapTime < 0.0 ? 0.0 : FMath::SmoothStep(0.0, 0.5, T) * (1.0 - FMath::SmoothStep(0.8, 1.0, T));
	FieldLook->SetScalarParameterValue(TEXT("Run"), float(Run * 1.6));
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->GetPawn()) FieldLook->SetVectorParameterValue(TEXT("Ahead"), FLinearColor(PC->GetPawn()->GetActorForwardVector()));
}

FQuat UPlanetSystemComponent::Sky() const
{
	return Planet()->GetActorQuat() * System.SpinAt(Reference, Clock).Inverse();
}

FVector UPlanetSystemComponent::GetBodyCentre(int32 Body) const
{
	if (!System.Bodies.IsValidIndex(Body)) return FVector::ZeroVector;
	// From the body of reference, so that nothing is lost to the distance of the star.
	return Planet()->GetActorLocation() + Sky().RotateVector(System.At(Body, Clock) - System.At(Reference, Clock));
}

void UPlanetSystemComponent::Update(float Dt)
{
	if (System.Bodies.IsEmpty()) return;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn) return;
	Clock += Dt * CVarTime.GetValueOnGameThread();

	const FVector At = Pawn->GetActorLocation();
	const FVector Local = Planet()->GetActorTransform().InverseTransformPositionNoScale(At);
	// The zone one is in, with a little give so as not to swing between two.
	const int32 Strong = System.Strongest(System.Outward(Reference, Local, Clock), Clock);
	if (Strong != Reference && IsReady(Strong) && (LeapTime < 0.0 || LeapTime > LeapSeconds * 0.9))
	{
		const bool bInto = Reference == 0 || System.Bodies[Strong].Parent == Reference;
		const double Away = FVector::Dist(At, GetBodyCentre(bInto ? Strong : Reference));
		const double Edge = System.Bodies[bInto ? Strong : Reference].Influence;
		if (bInto ? Away < Edge * 0.98 : Away > Edge * 1.02) Enter(Strong, At);
	}

	FVector Eye;
	FRotator Unused;
	PC->GetPlayerViewPoint(Eye, Unused);
	for (int32 i = 0; i < Globes.Num(); ++i) Show(i, Eye);
	SetSun(At);
	ShowStars(Eye, At, Dt);
}

void UPlanetSystemComponent::Show(int32 Body, const FVector& Eye)
{
	FGlobe& Globe = Globes[Body];
	if (Globe.Pending.IsValid() && Globe.Pending.IsReady()) Globe.World = Globe.Pending.Consume();
	if (!Globe.World) return;
	const FSkyBody& Is = System.Bodies[Body];
	if (!Globe.Mesh.IsValid())
	{
		static const TCHAR* Path = TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetGlobe.M_PlanetGlobe");
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Path);
		if (!Material) return;
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetUsingAbsoluteLocation(true);
		Mesh->SetUsingAbsoluteRotation(true);
		Mesh->SetUsingAbsoluteScale(true);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetVisibleInRayTracing(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->RegisterComponent();
		Mesh->CreateMeshSection_LinearColor(0, Globe.World->Vertices, Globe.World->Triangles, Globe.World->Normals, TArray<FVector2D>(), Globe.World->Colors,
			TArray<FProcMeshTangent>(), false, false);
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Material, Mesh);
		const double Air = FMath::Clamp(Is.Air, 0.0, 1.5);
		const FLinearColor Haze = Is.Kind == ESkyKind::Temperate || Is.Kind == ESkyKind::Ocean || Is.Kind == ESkyKind::Ice ? FLinearColor(0.25f, 0.45f, 1.f) : Is.Tint * 1.3f;
		Look->SetVectorParameterValue(TEXT("Haze"), Haze);
		Look->SetScalarParameterValue(TEXT("HazeAmount"), Is.Kind == ESkyKind::Star ? 0.f : float(0.7 * Air));
		Look->SetScalarParameterValue(TEXT("Glow"), Is.Kind == ESkyKind::Star ? 60.f : 0.f);
		Mesh->SetMaterial(0, Look);
		Globe.Mesh = Mesh;
		Globe.Look = Look;
		// The mesh holds them from now on.
		Globe.World->Vertices.Empty();
		Globe.World->Normals.Empty();
		Globe.World->Triangles.Empty();
		Globe.World->Colors.Empty();
	}
	const FVector Centre = GetBodyCentre(Body);
	const double Far = FMath::Max(1.0, FVector::Dist(Eye, Centre)), Wide = Is.Radius / Far;
	// The sky already draws the disc of a star, until one is close enough for it to look like a ball.
	const bool bShow = Body == Reference ? !PlanetSystem::HasGround(Is.Kind) || !Planet()->IsCovered() : Is.Kind != ESkyKind::Star || Wide > 0.035;
	if (Globe.Mesh->IsVisible() != bShow) Globe.Mesh->SetVisibility(bShow);
	if (!bShow) return;
	const double Share = PlanetNav::Shown(Far) / Far;
	Globe.Mesh->SetWorldLocationAndRotation(Eye + (Centre - Eye) * Share, Body == Reference ? Planet()->GetActorQuat() : Sky() * System.SpinAt(Body, Clock));
	Globe.Mesh->SetWorldScale3D(FVector(Is.Radius / GlobeSize * Share));
	if (UMaterialInstanceDynamic* Look = Globe.Look.Get())
	{
		// Lit from where its own sun is: the moon has its phases.
		const FVector Way = Body == 0 ? FVector::UpVector : (GetBodyCentre(0) - Centre).GetSafeNormal();
		Look->SetVectorParameterValue(TEXT("Sun"), FLinearColor(Way));
		const double Light = PlanetNav::Sunlight(System.Bodies[0].Mass() / (28.0 * FMath::Square(695700.0 * PlanetSystem::SizeShare * PlanetSystem::KmToCm)), FVector::Dist(GetBodyCentre(0), Centre));
		Look->SetScalarParameterValue(TEXT("Light"), float(8.0 / PI * Light));
	}
}

void UPlanetSystemComponent::SetSun(const FVector& At)
{
	const FVector Star = GetBodyCentre(0);
	const double Far = FMath::Max(1.0, FVector::Dist(At, Star));
	const FSkyBody& Is = System.Bodies[0];
	const double Suns = Is.Mass() / (28.0 * FMath::Square(695700.0 * PlanetSystem::SizeShare * PlanetSystem::KmToCm));
	if (CVarSun.GetValueOnGameThread() == 0)
	{
		SunShare = 1.f;
		return;
	}
	SunWay = (Star - At).GetSafeNormal();
	SunShare = float(PlanetNav::Sunlight(Suns, Far));
	if (!Sun.IsValid())
	{
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(It->GetLightComponent());
			(Light && Light->IsUsedAsAtmosphereSunLight() && Light->GetAtmosphereSunLightIndex() == 0 ? Sun : NightFill) = *It;
		}
		if (!Sun.IsValid()) return;
		SunColour = Sun->GetLightComponent()->GetLightColor();
		if (NightFill.IsValid()) FillIntensity = NightFill->GetLightComponent()->Intensity;
	}
	const double Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(-FVector::DotProduct(Sun->GetActorForwardVector(), SunWay), -1.0, 1.0)));
	if (bLit && Off < CVarSunStep.GetValueOnGameThread()) return;
	bLit = true;
	Sun->SetActorRotation(FRotationMatrix::MakeFromX(-SunWay).ToQuat());
	UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
	Light->SetLightSourceAngle(float(FMath::Clamp(FMath::RadiansToDegrees(2.0 * FMath::Asin(FMath::Min(1.0, Is.Radius / Far))), 0.1, 15.0)));
	Light->SetLightColor(System.Home >= 0 && FMath::IsNearlyEqual(Suns, 1.0, 0.01) ? SunColour : Is.Tint, true);
	if (NightFill.IsValid())
	{
		// What the sky and the moon give back, from the other side; next to nothing where there is no air.
		NightFill->SetActorRotation(FRotationMatrix::MakeFromX(SunWay).ToQuat());
		NightFill->GetLightComponent()->SetIntensity(FillIntensity * (Planet()->GetShape().HasAir() ? 1.f : 0.2f));
	}
}

int32 UPlanetSystemComponent::Aimed(const FVector& Eye, const FVector& Look, double Degrees) const
{
	int32 Best = INDEX_NONE;
	double Nearest = FMath::DegreesToRadians(Degrees);
	for (int32 i = 0; i < System.Bodies.Num(); ++i)
	{
		if (i == Reference) continue;
		const FVector To = GetBodyCentre(i) - Eye;
		const double Away = FMath::Acos(FMath::Clamp(FVector::DotProduct(To.GetSafeNormal(), Look), -1.0, 1.0)) - FMath::Asin(FMath::Min(1.0, System.Bodies[i].Radius / FMath::Max(1.0, To.Size())));
		if (Away < Nearest)
		{
			Nearest = Away;
			Best = i;
		}
	}
	return Best;
}

double UPlanetSystemComponent::RoomAround(const FVector& World) const
{
	double Room = UE_BIG_NUMBER;
	for (int32 i = 0; i < System.Bodies.Num(); ++i)
	{
		if (i != Reference) Room = FMath::Min(Room, FVector::Dist(World, GetBodyCentre(i)) - System.Bodies[i].Radius * 1.02);
	}
	return FMath::Max(0.0, Room);
}

void UPlanetSystemComponent::Enter(int32 To, const FVector& At)
{
	const double Start = FPlatformTime::Seconds();
	AProceduralPlanet* Ground = Planet();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	APlanetCraft* Ship = Cast<APlanetCraft>(Pawn);
	const FTransform Was = Ground->GetActorTransform();
	FVector Local = Was.InverseTransformPositionNoScale(At);
	FVector Speed = Was.InverseTransformVectorNoScale(Pawn ? Pawn->GetVelocity() : FVector::ZeroVector);
	const FQuat Axes = Sky();
	System.Change(Reference, To, Clock, Local, Speed);
	const FQuat Turn = Axes * System.SpinAt(To, Clock);
	const FString Before = GetBodyName(Reference);
	Reference = To;
	Ground->Become(Globes[To].World->Shape, FTransform(Turn, At - Turn.RotateVector(Local)), Number(To), IsHomeSystem() && To == System.Home, System.Bodies[To].Gravity);
	if (Ship && Ship->IsCosmic()) Ship->SetCosmicVelocity(Turn.RotateVector(Speed));
	else if (Pawn) Ground->Recenter(At);
	bLit = false;
	++Passages;
	const float Ms = float((FPlatformTime::Seconds() - Start) * 1000.0);
	LongestPassageMs = FMath::Max(LongestPassageMs, Ms);
	UE_LOG(LogTemp, Display, TEXT("PlanetSystem: from %s to %s (%s), %.0f km from its centre, %.1f ms"), *Before, *GetBodyName(To), *GetBodyKind(To), Local.Size() / 1.0e5, Ms);
}

bool UPlanetSystemComponent::Land(int32 Body)
{
	if (!System.Bodies.IsValidIndex(Body) || !PlanetSystem::HasGround(System.Bodies[Body].Kind)) return false;
	FGlobe& Globe = Globes[Body];
	if (Globe.Pending.IsValid()) Globe.World = Globe.Pending.Consume();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UPlanetCharacterComponent* Player = Pawn ? Pawn->FindComponentByClass<UPlanetCharacterComponent>() : nullptr;
	if (!Player) return false;
	if (Body != Reference)
	{
		const FPlanetShape& Shape = Globe.World->Shape;
		const FVector Site = Shape.FindSpawnDirection();
		// One arrives in daylight, as at home.
		System.SetMorning(Body, Site, -3.0);
		System.Bodies[Body].SpinPhase -= 2.0 * PI * FMath::Fmod(Clock, System.Bodies[Body].SpinPeriod) / System.Bodies[Body].SpinPeriod;
		const FVector At = Pawn->GetActorLocation();
		Reference = Body;
		Planet()->Become(Shape, FTransform(FQuat::Identity, At - Shape.Surface(Site)), Number(Body), IsHomeSystem() && Body == System.Home, System.Bodies[Body].Gravity);
		bLit = false;
	}
	Player->Respawn();
	return true;
}
