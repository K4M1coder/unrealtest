#include "PlanetParachute.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralPlanet.h"

bool PlanetParachute::Fills(double Air) { return Air > 0.04; }

PlanetParachute::FState PlanetParachute::Step(const FState& Was, const FInput& In, double Dt)
{
	FState Out = Was;
	const FVector Relative = Was.Velocity - In.Wind;
	const double Thick = FMath::Max(In.Air, 0.0);
	// It fills with the air that comes: at once in a free fall, slowly at the top of a jump. Stowed, it is let go and gathered in.
	if (Was.bOut && Fills(Thick)) Out.Open = FMath::Min(1.0, Was.Open + Dt / 1.9 * FMath::Clamp(Relative.Size() * FMath::Sqrt(Thick) / 2500.0, 0.35, 1.25));
	else Out.Open = FMath::Max(0.0, Was.Open - Dt / 0.6);
	const double Held = Out.Open * Out.Open * (Fills(Thick) ? 1.0 : 0.0);

	// Pulled down over half a second, let up as slowly.
	const double Pull = Was.bOut ? FMath::Clamp(-In.Move.X, 0.0, 1.0) : 0.0, Dive = Was.bOut ? FMath::Clamp(In.Move.X, 0.0, 1.0) : 0.0, Turn = Was.bOut ? FMath::Clamp(In.Move.Y, -1.0, 1.0) : 0.0;
	Out.Brake = FMath::FInterpConstantTo(Was.Brake, Pull, Dt, 2.2);
	Out.Lift = FMath::Clamp(Was.Lift + Dt * (Out.Brake > 0.4 ? -0.45 : 0.3), 0.0, 1.0);
	Out.Bank = FMath::FInterpTo(Was.Bank, Turn * 34.0, Dt, 1.8);
	Out.Yaw = Was.Yaw + Out.Bank / 34.0 * (48.0 + 22.0 * Dive) * Held * Dt;

	// The way it would go in still air, thinner air or a stronger pull making all of it faster.
	const double Quick = FMath::Sqrt(FMath::Clamp(In.Gravity / 981.0, 0.02, 4.0) / FMath::Max(Thick, 0.05));
	const double Along = Glide + 400.0 * Dive - 520.0 * Out.Brake;
	double Fall = (Sink + 280.0 * Dive - 60.0 * Out.Brake) / FMath::Pow(FMath::Cos(FMath::DegreesToRadians(Out.Bank)), 1.5);
	Fall -= 400.0 * Out.Brake * Out.Lift;
	const FVector North = FVector::VectorPlaneProject(FRotator(0.0, Out.Yaw, 0.0).Vector(), In.Up).GetSafeNormal();
	const FVector Wanted = (North * Along - In.Up * Fall) * Quick;

	// What the wing pulls to bring it there, and the air on the body alone (55 m/s at most in a free fall at home).
	const FVector Pulls = (((Wanted - Relative) * 2.6 + In.Up * In.Gravity) * Held).GetClampedToMaxSize(Shock);
	const double Terminal = 5500.0 * Quick;
	const FVector Drag = Thick > 0.0 ? Relative * (-In.Gravity * Relative.Size() / FMath::Square(Terminal)) * (1.0 - Held) : FVector::ZeroVector;
	const FVector Force = (Pulls + Drag).GetClampedToMaxSize(FMath::Max(Shock, Drag.Size()));
	Out.Velocity = Was.Velocity + (Force - In.Up * In.Gravity) * Dt;
	Out.Load = Force.Size() / FMath::Max(1.0, In.Gravity);
	return Out;
}

PlanetGear::FArms PlanetParachute::Hold(const FState& State)
{
	PlanetGear::FArms Out;
	for (int32 i = 0; i < 2; ++i)
	{
		const double Side = i ? 1.0 : -1.0;
		// Turning right, the right hand comes down.
		const double Down = FMath::Clamp(State.Brake + FMath::Max(0.0, Side * State.Bank / 34.0) * 0.7, 0.0, 1.0);
		Out.Hands[i] = FVector(9.0 - 4.0 * Down, Side * (23.0 + 7.0 * Down), 47.0 - 62.0 * Down);
		Out.Elbows[i] = FVector(-6.0, Side * 52.0, -8.0 - 30.0 * Down);
		Out.Shaft[i] = FVector(0.0, Side, 0.15).GetSafeNormal();
		Out.Fingers[i] = FVector(0.25, 0.0, 1.0).GetSafeNormal();
		Out.Hold[i] = Out.Grip[i] = FMath::SmoothStep(0.1, 0.45, State.Open);
	}
	return Out;
}

FVector PlanetParachute::Skin(double S, double C, bool bTop, const FState& State, double Time, double Fallen)
{
	// Out of the bag along the lines, then across, last of all it takes its thickness.
	const double Long = FMath::SmoothStep(0.0, 0.22, State.Open), Wide = FMath::Max(0.07, FMath::SmoothStep(0.18, 0.9, State.Open)), Full = FMath::SmoothStep(0.45, 1.0, State.Open) * (1.0 - Fallen);
	const double Angle = S * Span * 0.5 / (Lines + 90.0) * Wide;
	// A wing section: thickest at a quarter of the way, each cell round between its ribs.
	const double Thick = 46.0 * Full * 5.0 * (0.2969 * FMath::Sqrt(C) - 0.1260 * C - 0.3516 * C * C + 0.2843 * C * C * C - 0.1036 * C * C * C * C);
	const double Cell = FMath::Abs(FMath::Sin((S + 1.0) * 0.5 * 9.0 * UE_DOUBLE_PI));
	double High = bTop ? Thick * 1.55 * (0.80 + 0.20 * Cell) : -Thick * 0.35 * (0.75 + 0.25 * Cell);
	// The brakes pull the tail down, the one of a turn on its own side.
	const double Tail = FMath::SmoothStep(0.62, 1.0, C);
	High -= Tail * 62.0 * FMath::Clamp(State.Brake + FMath::Max(0.0, FMath::Sign(S) * State.Bank / 34.0) * 0.7, 0.0, 1.0) * FMath::Min(1.0, 2.0 * FMath::Abs(S) + State.Brake);
	// Loose cloth beats; a full wing hardly shivers, at the tail.
	const double Loose = 30.0 * (1.0 - Full) * Long + 1.6 * Tail;
	High += Loose * FMath::Sin(Time * 17.0 + S * 9.0 + C * 5.0) * (0.6 + 0.4 * FMath::Sin(Time * 7.3 - S * 4.0));
	const double Radius = (Lines + High) * FMath::Max(0.04, Long);
	FVector Out((0.33 - C) * Chord * FMath::Lerp(0.35, 1.0, Wide) + (1.0 - Long) * -40.0, FMath::Sin(Angle) * Radius, FMath::Cos(Angle) * Radius);
	if (Fallen > 0.0)
	{
		// Over backwards onto the ground, in folds.
		const double Fold = 9.0 + 7.0 * FMath::Sin(S * 14.0 + C * 6.0) * FMath::Cos(C * 9.0 - S * 5.0);
		const FVector Lies(-Lines * 0.8 - C * Chord * 0.6, S * Span * 0.33 + 20.0 * FMath::Sin(C * 7.0), -138.0 + Fold + (bTop ? 2.0 : 0.0));
		Out = FMath::Lerp(Out, Lies, FMath::SmoothStep(0.0, 1.0, Fallen));
	}
	return Out;
}

void UPlanetParachute::Hide()
{
	Down = -1.0;
	if (Wing) Wing->SetVisibility(false);
}

void UPlanetParachute::Drop(const PlanetParachute::FState& State)
{
	if (!Wing || State.Open < 0.3) { Hide(); return; }
	Last = State;
	Down = 0.0;
}

void UPlanetParachute::Build(const PlanetParachute::FState& State, double Fallen)
{
	using namespace PlanetParachute;
	constexpr int32 Across = 37, Along = 11;
	constexpr int32 Rows = 10;   // lines across, three deep
	const double Time = GetWorld()->GetTimeSeconds();
	Points.Reset(); Normals.Reset();
	for (const bool bTop : { true, false })
		for (int32 i = 0; i < Across; ++i)
			for (int32 j = 0; j < Along; ++j)
				Points.Add(Skin(-1.0 + 2.0 * i / (Across - 1), FMath::Square(double(j) / (Along - 1)), bTop, State, Time, Fallen));
	Normals.SetNumUninitialized(Points.Num());
	for (int32 Side = 0; Side < 2; ++Side)
		for (int32 i = 0; i < Across; ++i)
			for (int32 j = 0; j < Along; ++j)
			{
				auto At = [&](int32 I, int32 J) { return Points[Side * Across * Along + FMath::Clamp(I, 0, Across - 1) * Along + FMath::Clamp(J, 0, Along - 1)]; };
				const FVector N = FVector::CrossProduct(At(i, j + 1) - At(i, j - 1), At(i + 1, j) - At(i - 1, j)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
				Normals[Side * Across * Along + i * Along + j] = Side ? -N : N;
			}
	// The lines: from the risers at each shoulder to the lower skin, thin ribbons seen from anywhere as two crossed ones.
	const int32 Cloth = Points.Num();
	const double Slack = 1.0 - Fallen;
	for (int32 r = 0; r < Rows; ++r)
		for (int32 d = 0; d < 3; ++d)
		{
			const double S = -1.0 + 2.0 * r / (Rows - 1);
			const FVector Foot((1 - d) * 5.0, (S < 0.0 ? -19.0 : 19.0), 6.0), Tip = Skin(S * 0.985, 0.06 + 0.36 * d, false, State, Time, Fallen);
			const FVector Way = (Tip - Foot).GetSafeNormal(), A = FVector::CrossProduct(Way, FVector::ForwardVector).GetSafeNormal() * 0.45, B = FVector::CrossProduct(Way, A).GetSafeNormal() * 0.45;
			for (const FVector& W : { A, B })
			{
				Points.Append({ Foot * Slack + Tip * (1.0 - Slack) - W, Foot * Slack + Tip * (1.0 - Slack) + W, Tip + W, Tip - W });
				for (int32 k = 0; k < 4; ++k) Normals.Add(FVector::UpVector);
			}
		}
	if (bMade)
	{
		Wing->UpdateMeshSection_LinearColor(0, Points, Normals, Places, Colours, Tangents);
		return;
	}
	TArray<int32> Faces;
	const FLinearColor Warm(0.80f, 0.22f, 0.03f), Pale(0.78f, 0.74f, 0.66f), Dark(0.05f, 0.05f, 0.055f);
	for (int32 Side = 0; Side < 2; ++Side)
		for (int32 i = 0; i < Across; ++i)
			for (int32 j = 0; j < Along; ++j)
			{
				const int32 Cell = FMath::Min(8, i * 9 / (Across - 1));
				// Two colours, the middle cells and the tips pale; the mouths of the cells are dark between the skins.
				Colours.Add(j == 0 && Side ? Dark : Cell == 4 || Cell == 0 || Cell == 8 ? Pale : Warm);
				Places.Add(FVector2D(double(i) / (Across - 1) * 9.0, FMath::Square(double(j) / (Along - 1))));
				if (i + 1 == Across || j + 1 == Along) continue;
				const int32 V = Side * Across * Along + i * Along + j;
				if (Side) Faces.Append({ V, V + 1, V + Along + 1, V, V + Along + 1, V + Along });
				else Faces.Append({ V, V + Along + 1, V + 1, V, V + Along, V + Along + 1 });
			}
	// The end ribs close the wing.
	for (const int32 i : { 0, Across - 1 })
		for (int32 j = 0; j + 1 < Along; ++j)
		{
			const int32 T = i * Along + j, U = Across * Along + T;
			Faces.Append({ T, T + 1, U + 1, T, U + 1, U });
		}
	for (int32 V = Cloth; V < Points.Num(); V += 4)
	{
		for (int32 k = 0; k < 4; ++k) { Colours.Add(FLinearColor(0.62f, 0.62f, 0.6f)); Places.Add(FVector2D::ZeroVector); }
		Faces.Append({ V, V + 1, V + 2, V, V + 2, V + 3 });
	}
	Wing->CreateMeshSection_LinearColor(0, Points, Faces, Normals, Places, Colours, Tangents, false);
	bMade = true;
}

void UPlanetParachute::Show(AProceduralPlanet& Planet, const PlanetParachute::FState& State, const FVector& Shoulders, const FVector& Up, float Dt)
{
	const bool bFlying = State.Open > 0.005;
	if (!Wing)
	{
		if (!bFlying) return;
		Wing = NewObject<UProceduralMeshComponent>(&Planet, NAME_None, RF_Transient);
		Wing->SetupAttachment(Planet.GetRootComponent());   // turns with the planet once it lies on the ground
		Wing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wing->SetCanEverAffectNavigation(false);
		Wing->bAffectDistanceFieldLighting = false;
		if (UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Canopy.M_Canopy"))) Wing->SetMaterial(0, Look);
		Wing->RegisterComponent();
	}
	if (bFlying)
	{
		Down = -1.0;
		Wing->SetVisibility(true);
		Wing->SetWorldLocationAndRotation(Shoulders, FRotationMatrix::MakeFromZX(Up, FRotator(0.0, State.Yaw, 0.0).Vector()).ToQuat());
		Build(State, 0.0);
		return;
	}
	if (Down < 0.0) { if (Wing->IsVisible()) Wing->SetVisibility(false); return; }
	Down += Dt;
	Build(Last, FMath::Min(1.0, Down / 1.8));
	if (Down > 14.0) Hide();
}
