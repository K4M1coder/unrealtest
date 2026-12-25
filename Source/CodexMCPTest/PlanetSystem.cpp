#include "PlanetSystem.h"

namespace PlanetSystem
{
	constexpr double SunRadius = 695700.0 * SizeShare * KmToCm, SunGravity = 28.0;
	constexpr double SunMass = SunGravity * SunRadius * SunRadius;
	constexpr double HomeMass = 1.0e14;                  // gravity 1, 100 km
	constexpr double Year = 365.25 * Day;
	constexpr double MoonDistance = 384400.0 * SizeShare * KmToCm, Month = 27.32 * Day;

	/** Mean look of each kind from afar. */
	FLinearColor Colour(EKind Kind)
	{
		switch (Kind)
		{
		case EKind::Rocky: return FLinearColor(0.32f, 0.29f, 0.27f);
		case EKind::Desert: return FLinearColor(0.55f, 0.30f, 0.15f);
		case EKind::Temperate: return FLinearColor(0.12f, 0.22f, 0.30f);
		case EKind::Ocean: return FLinearColor(0.03f, 0.13f, 0.30f);
		case EKind::Ice: return FLinearColor(0.62f, 0.72f, 0.80f);
		case EKind::Volcanic: return FLinearColor(0.16f, 0.09f, 0.07f);
		case EKind::Dense: return FLinearColor(0.75f, 0.60f, 0.34f);
		case EKind::GasGiant: return FLinearColor(0.62f, 0.46f, 0.32f);
		case EKind::IceGiant: return FLinearColor(0.20f, 0.42f, 0.60f);
		case EKind::Dwarf: return FLinearColor(0.42f, 0.38f, 0.35f);
		case EKind::Moon: return FLinearColor(0.36f, 0.35f, 0.34f);
		default: return FLinearColor(1.f, 0.9f, 0.75f);
		}
	}

	FString Word(FRandomStream& Rng)
	{
		static const TCHAR* Starts[] = { TEXT("Al"), TEXT("Be"), TEXT("Cor"), TEXT("Da"), TEXT("El"), TEXT("Fo"), TEXT("Ga"), TEXT("He"), TEXT("Is"), TEXT("Ka"), TEXT("Lu"), TEXT("Me"), TEXT("No"), TEXT("Or"), TEXT("Pra"), TEXT("Ro"), TEXT("Sa"), TEXT("Ta"), TEXT("Ve"), TEXT("Zo") };
		static const TCHAR* Middles[] = { TEXT("ra"), TEXT("li"), TEXT("no"), TEXT("the"), TEXT("mi"), TEXT("du"), TEXT("sa"), TEXT("ve"), TEXT("ro"), TEXT("ka") };
		static const TCHAR* Ends[] = { TEXT("n"), TEXT("s"), TEXT("ra"), TEXT("is"), TEXT("or"), TEXT("us"), TEXT("a"), TEXT("ia"), TEXT("el"), TEXT("ix") };
		FString Out = Starts[Rng.RandRange(0, 19)];
		Out += Middles[Rng.RandRange(0, 9)];
		return Out + Ends[Rng.RandRange(0, 9)];
	}

	/** Air, gravity, warmth and colour that go with a kind. Sun: the light received, 1 at the Earth. */
	void Dress(FBody& B, FRandomStream& Rng, double Sun)
	{
		const double Bare = 278.0 * FMath::Pow(FMath::Max(Sun, 1.0e-6), 0.25) - 273.0;
		const double Earths = B.Radius / (6371.0 * SizeShare * KmToCm);
		B.Gravity = Earths * Rng.FRandRange(0.85f, 1.1f);
		B.Air = 0.0;
		B.TemperatureC = Bare;
		switch (B.Kind)
		{
		case EKind::Desert: B.Air = Rng.FRandRange(0.15f, 0.6f); B.TemperatureC = FMath::Clamp(Bare + 10.0, -40.0, 60.0); break;
		case EKind::Temperate: B.Air = Rng.FRandRange(0.8f, 1.2f); B.TemperatureC = Rng.FRandRange(8.f, 20.f); break;
		case EKind::Ocean: B.Air = Rng.FRandRange(0.9f, 1.4f); B.TemperatureC = Rng.FRandRange(12.f, 26.f); break;
		case EKind::Ice: B.Air = Rng.FRandRange(0.2f, 0.7f); B.TemperatureC = FMath::Min(Bare, -35.0); break;
		case EKind::Volcanic: B.Air = Rng.FRandRange(0.2f, 0.5f); B.TemperatureC = FMath::Max(Bare, 70.0); break;
		case EKind::Dense: B.Air = Rng.FRandRange(2.5f, 4.f); B.TemperatureC = Rng.FRandRange(180.f, 450.f); break;
		case EKind::GasGiant: B.Air = 5.0; B.Gravity = Rng.FRandRange(1.f, 2.5f); break;
		case EKind::IceGiant: B.Air = 5.0; B.Gravity = Rng.FRandRange(0.9f, 1.15f); break;
		case EKind::Dwarf: B.Gravity = Earths * 0.35; break;
		case EKind::Moon: B.Gravity = Earths * 0.607; break;
		default: break;
		}
		B.Tint = Colour(B.Kind) * Rng.FRandRange(0.85f, 1.15f);
		B.Tint.A = 1.f;
	}

	double Size(EKind Kind, FRandomStream& Rng)
	{
		const FVector2D Real = RealRadiusKm(Kind);
		return FMath::Lerp(Real.X, Real.Y, double(Rng.FRand())) * SizeShare * KmToCm;
	}

	/** Path and spin around the parent. The big bodies have rounder and flatter orbits. */
	void Launch(const FSystem& S, FBody& B, FRandomStream& Rng, double Distance)
	{
		const FBody& P = S.Bodies[B.Parent];
		const bool bMoon = B.Parent != 0;
		B.Distance = Distance;
		B.Eccentricity = Rng.FRandRange(0.f, bMoon ? 0.03f : B.Kind == EKind::Dwarf ? 0.1f : 0.05f);
		B.Inclination = FMath::DegreesToRadians(Rng.FRandRange(0.f, bMoon ? 6.f : 4.f));
		B.Node = Rng.FRand() * 2.0 * PI;
		B.Phase = Rng.FRand() * 2.0 * PI;
		B.Period = bMoon ? Month * FMath::Pow(Distance / MoonDistance, 1.5) / FMath::Sqrt(P.Mass() / HomeMass)
			: Year * FMath::Pow(Distance / Astronomical, 1.5) / FMath::Sqrt(P.Mass() / SunMass);
		B.SpinPeriod = bMoon ? B.Period : Day * Rng.FRandRange(0.4f, 2.5f);
		B.SpinPhase = Rng.FRand() * 2.0 * PI;
		B.Tilt = FMath::DegreesToRadians(Rng.FRandRange(0.f, bMoon ? 5.f : 35.f));
		B.TiltToward = Rng.FRand() * 2.0 * PI;
		B.Influence = Distance * FMath::Pow(B.Mass() / P.Mass(), 0.4);
	}

	void AddMoons(FSystem& S, int32 Planet, int32 Count, FRandomStream& Rng, double Sun)
	{
		const double Zone = S.Bodies[Planet].Influence, Ground = S.Bodies[Planet].Radius;
		double Distance = FMath::Max(Ground * Rng.FRandRange(4.f, 6.f), Zone * 0.06);
		for (int32 m = 0; m < Count; ++m)
		{
			FBody M;
			M.Kind = EKind::Moon;
			M.Parent = Planet;
			M.Seed = Rng.RandRange(1, MAX_int32 - 1);
			M.Name = S.Bodies[Planet].Name + TEXT(" ") + FString::FromInt(m + 1);
			M.Radius = FMath::Min(Size(EKind::Moon, Rng), FMath::Max(Ground * 0.45, RealRadiusKm(EKind::Moon).X * SizeShare * KmToCm));
			Dress(M, Rng, Sun);
			Launch(S, M, Rng, Distance);
			if (Distance * 1.03 + M.Influence > Zone * 0.6) return;
			S.Bodies.Add(M);
			Distance *= Rng.FRandRange(1.7f, 2.3f);
		}
	}

	/** Neighbours share the room between them. */
	void Settle(FSystem& S)
	{
		for (int32 i = 1; i < S.Bodies.Num(); ++i)
		{
			FBody& B = S.Bodies[i];
			double Room = B.Distance * 0.45;
			for (int32 j = 1; j < S.Bodies.Num(); ++j)
			{
				const FBody& C = S.Bodies[j];
				if (j == i || C.Parent != B.Parent) continue;
				const FBody& In = B.Distance < C.Distance ? B : C, & Out = B.Distance < C.Distance ? C : B;
				Room = FMath::Min(Room, 0.49 * (Out.Distance * (1.0 - Out.Eccentricity) - In.Distance * (1.0 + In.Eccentricity)));
			}
			B.Influence = FMath::Min(FMath::Max(B.Influence, B.Radius * 1.8), Room);
		}
	}

	FBody MakeStar(int32 Seed, double Suns, double Mass)
	{
		FRandomStream Rng(Seed ^ 0x51AB);
		FBody Star;
		Star.Kind = EKind::Star;
		Star.Seed = Seed;
		Star.Name = Word(Rng);
		Star.Radius = SunRadius * Suns;
		Star.Gravity = SunGravity * Mass / (Suns * Suns);
		Star.TemperatureC = 5500.0 * FMath::Pow(Mass, 0.5);
		Star.SpinPeriod = Day * 25.0;
		Star.Influence = UE_BIG_NUMBER;
		// Red when small, white when big.
		Star.Tint = StarColour(Mass);
		return Star;
	}
}

double PlanetSystem::StarMass(int32 Seed)
{
	FRandomStream Rng(Seed);
	return MassAt(Rng.FRand());
}

double PlanetSystem::MassAt(double Rank)
{
	// Stars are born after Kroupa's law; above one sun they die before ten billion years, all the sooner as they are big.
	// So each stretch follows a power of the mass, and the shares are cut where the stretches meet.
	struct FStretch { double From, To, Power, Scale; };
	static const FStretch Stretches[] = { { 0.1, 0.5, 1.3, 1.0 }, { 0.5, 1.0, 2.3, 0.5 }, { 1.0, 8.0, 4.8, 0.5 } };
	auto Share = [](const FStretch& S) { return S.Scale * (FMath::Pow(S.From, 1.0 - S.Power) - FMath::Pow(S.To, 1.0 - S.Power)) / (S.Power - 1.0); };
	double All = 0.0;
	for (const FStretch& S : Stretches) All += Share(S);
	double Left = FMath::Clamp(Rank, 0.0, 1.0) * All;
	for (const FStretch& S : Stretches)
	{
		const double Here = Share(S);
		if (Left <= Here) return FMath::Pow(FMath::Pow(S.From, 1.0 - S.Power) - Left * (S.Power - 1.0) / S.Scale, 1.0 / (1.0 - S.Power));
		Left -= Here;
	}
	return Stretches[UE_ARRAY_COUNT(Stretches) - 1].To;
}

double PlanetSystem::StarLight(double Mass)
{
	return Mass < 0.43 ? 0.23 * FMath::Pow(FMath::Max(Mass, 1.0e-3), 2.3) : Mass < 2.0 ? FMath::Pow(Mass, 4.0) : 1.4 * FMath::Pow(Mass, 3.5);
}

FLinearColor PlanetSystem::StarColour(double Mass)
{
	// Red when small, white when big.
	return FLinearColor::MakeFromColorTemperature(float(FMath::Clamp(5778.0 * FMath::Pow(Mass, 0.55), 2600.0, 15000.0)));
}

FString PlanetSystem::StarName(int32 Seed)
{
	FRandomStream Rng(Seed ^ 0x51AB);
	return Word(Rng);
}

const TCHAR* PlanetSystem::KindName(EKind Kind)
{
	static const TCHAR* Names[] = { TEXT("étoile"), TEXT("rocheuse"), TEXT("désertique"), TEXT("tempérée"), TEXT("océanique"), TEXT("glacée"), TEXT("volcanique"),
		TEXT("à atmosphère dense"), TEXT("géante gazeuse"), TEXT("géante de glace"), TEXT("naine"), TEXT("lune") };
	static_assert(UE_ARRAY_COUNT(Names) == int32(EKind::Count), "one name per kind");
	return Names[FMath::Clamp(int32(Kind), 0, int32(EKind::Count) - 1)];
}

bool PlanetSystem::HasGround(EKind Kind)
{
	return Kind != EKind::Star && Kind != EKind::GasGiant && Kind != EKind::IceGiant;
}

FVector2D PlanetSystem::RealRadiusKm(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Star: return FVector2D(80000.0, 4600000.0);
	case EKind::Rocky: return FVector2D(2000.0, 4500.0);
	case EKind::Desert: return FVector2D(3000.0, 6500.0);
	case EKind::Temperate: return FVector2D(5500.0, 10000.0);
	case EKind::Ocean: return FVector2D(5000.0, 12000.0);
	case EKind::Ice: return FVector2D(3000.0, 9000.0);
	case EKind::Volcanic: return FVector2D(1700.0, 6500.0);
	case EKind::Dense: return FVector2D(5500.0, 7500.0);
	case EKind::GasGiant: return FVector2D(45000.0, 90000.0);
	case EKind::IceGiant: return FVector2D(20000.0, 32000.0);
	case EKind::Dwarf: return FVector2D(400.0, 1300.0);
	default: return FVector2D(1000.0, 2650.0);
	}
}

PlanetSystem::FSystem PlanetSystem::FSystem::Make(int32 Seed)
{
	FRandomStream Rng(Seed);
	// Most stars are small and red.
	const double Mass = StarMass(Seed);
	for (int32 i = 0; i < 2; ++i) Rng.FRand();   // the two draws of the mass
	const double Light = StarLight(Mass), Reach = FMath::Sqrt(Light);
	FSystem S;
	S.Bodies.Add(MakeStar(Seed, FMath::Pow(Mass, 0.9), Mass));
	const int32 Planets = Rng.RandRange(4, 9);
	double Far = Rng.FRandRange(0.25f, 0.5f);          // distance in light: 1 gets the light of the Earth
	for (int32 p = 0; p < Planets; ++p)
	{
		auto Pick = [&Rng](std::initializer_list<EKind> From) { return *(From.begin() + Rng.RandRange(0, int32(From.size()) - 1)); };
		const EKind Kind = Far < 0.5 ? Pick({ EKind::Rocky, EKind::Volcanic, EKind::Desert, EKind::Dense })
			: Far < 0.85 ? Pick({ EKind::Dense, EKind::Desert, EKind::Volcanic, EKind::Rocky })
			: Far < 1.45 ? Pick({ EKind::Temperate, EKind::Ocean, EKind::Temperate, EKind::Desert })
			: Far < 2.6 ? Pick({ EKind::Desert, EKind::Ice, EKind::Rocky, EKind::Dwarf })
			: Pick({ EKind::GasGiant, EKind::GasGiant, EKind::IceGiant, EKind::Ice, EKind::Dwarf });
		FBody B;
		B.Kind = Kind;
		B.Parent = 0;
		B.Seed = Rng.RandRange(1, MAX_int32 - 1);
		B.Name = S.Bodies[0].Name + TEXT(" ") + FString::Chr(TCHAR('b' + p));
		B.Radius = Size(Kind, Rng);
		Dress(B, Rng, 1.0 / (Far * Far));
		Launch(S, B, Rng, Far * Reach * Astronomical);
		const int32 Index = S.Bodies.Add(B);
		if (!HasGround(Kind)) AddMoons(S, Index, Rng.RandRange(1, 4), Rng, 1.0 / (Far * Far));
		else if (Kind != EKind::Dwarf && Rng.FRand() < 0.35f) AddMoons(S, Index, 1, Rng, 1.0 / (Far * Far));
		Far *= Rng.FRandRange(1.5f, 2.1f);
	}
	// One arrives near a planet to land on, the mildest.
	double Best = UE_BIG_NUMBER;
	for (int32 i = 1; i < S.Bodies.Num(); ++i)
	{
		const double Harsh = FMath::Abs(S.Bodies[i].TemperatureC - 15.0) + (S.Bodies[i].Parent == 0 ? 0.0 : 500.0);
		if (HasGround(S.Bodies[i].Kind) && Harsh < Best) { Best = Harsh; S.Home = i; }
	}
	Settle(S);
	return S;
}

PlanetSystem::FSystem PlanetSystem::FSystem::MakeHome(int32 PlanetSeed, double PlanetRadius)
{
	FRandomStream Rng(PlanetSeed ^ 0x2F6E2B1);
	FSystem S;
	S.Bodies.Add(MakeStar(PlanetSeed ^ 0x77A1, 1.0, 1.0));
	// Our own neighbourhood, a little shuffled: every sort of world is within reach.
	struct FPlace { double Au; EKind Kind; int32 Moons; };
	const bool bFire = Rng.FRand() < 0.6f;
	const FPlace Places[] = {
		{ 0.39, bFire ? EKind::Volcanic : EKind::Rocky, 0 }, { 0.72, EKind::Dense, 0 }, { 1.0, EKind::Temperate, 1 }, { 1.24, EKind::Ocean, 0 }, { 1.52, EKind::Desert, 1 },
		{ 2.77, bFire ? EKind::Rocky : EKind::Volcanic, 0 }, { 5.2, EKind::GasGiant, 4 }, { 9.5, EKind::Ice, 1 }, { 19.2, EKind::IceGiant, 2 }, { 39.5, EKind::Dwarf, 0 } };
	for (int32 p = 0; p < UE_ARRAY_COUNT(Places); ++p)
	{
		const bool bHome = p == 2;
		const double Au = bHome ? 1.0 : Places[p].Au * Rng.FRandRange(0.95f, 1.05f);
		FBody B;
		B.Kind = Places[p].Kind;
		B.Parent = 0;
		B.Seed = bHome ? PlanetSeed : Rng.RandRange(1, MAX_int32 - 1);
		B.Name = S.Bodies[0].Name + TEXT(" ") + FString::Chr(TCHAR('b' + p));
		B.Radius = bHome ? PlanetRadius : Size(B.Kind, Rng);
		Dress(B, Rng, 1.0 / (Au * Au));
		if (bHome)
		{
			B.Gravity = 1.0;
			B.Air = 1.0;
			B.TemperatureC = 15.0;
		}
		Launch(S, B, Rng, Au * Astronomical);
		if (bHome)
		{
			B.SpinPeriod = Day;
			B.Tilt = FMath::DegreesToRadians(23.4);
			S.Home = S.Bodies.Num();
		}
		const int32 Index = S.Bodies.Add(B);
		if (!bHome)
		{
			AddMoons(S, Index, Places[p].Moons, Rng, 1.0 / (Au * Au));
			continue;
		}
		FBody M;
		M.Kind = EKind::Moon;
		M.Parent = Index;
		M.Seed = Rng.RandRange(1, MAX_int32 - 1);
		M.Name = B.Name + TEXT(" 1");
		M.Radius = 1737.0 * SizeShare * KmToCm;
		Dress(M, Rng, 1.0);
		Launch(S, M, Rng, MoonDistance);
		S.Bodies.Add(M);
	}
	Settle(S);
	return S;
}

namespace PlanetSystem
{
	/** Place and speed on the ellipse around the parent. */
	void OnOrbit(const FBody& B, double Time, FVector& Place, FVector& Speed)
	{
		const double Mean = FMath::Fmod(Time, B.Period) / B.Period * 2.0 * PI + B.Phase, E = B.Eccentricity;
		double A = Mean + E * FMath::Sin(Mean);
		for (int32 i = 0; i < 6; ++i) A -= (A - E * FMath::Sin(A) - Mean) / (1.0 - E * FMath::Cos(A));
		const double Flat = FMath::Sqrt(1.0 - E * E), Rate = 2.0 * PI / B.Period / (1.0 - E * FMath::Cos(A));
		const FVector P(B.Distance * (FMath::Cos(A) - E), B.Distance * Flat * FMath::Sin(A), 0.0);
		const FVector V(-B.Distance * FMath::Sin(A) * Rate, B.Distance * Flat * FMath::Cos(A) * Rate, 0.0);
		const FQuat Lie = FQuat(FVector(FMath::Cos(B.Node), FMath::Sin(B.Node), 0.0), B.Inclination) * FQuat(FVector::UpVector, B.Node * 2.7);
		Place = Lie.RotateVector(P);
		Speed = Lie.RotateVector(V);
	}

	FQuat Axis(const FBody& B)
	{
		return FQuat(FVector(-FMath::Sin(B.TiltToward), FMath::Cos(B.TiltToward), 0.0), B.Tilt);
	}
}

FVector PlanetSystem::FSystem::At(int32 Body, double Time) const
{
	FVector Out = FVector::ZeroVector;
	for (int32 i = Body; Bodies.IsValidIndex(i) && Bodies[i].Parent != INDEX_NONE; i = Bodies[i].Parent)
	{
		FVector P, V;
		OnOrbit(Bodies[i], Time, P, V);
		Out += P;
	}
	return Out;
}

FVector PlanetSystem::FSystem::VelocityAt(int32 Body, double Time) const
{
	FVector Out = FVector::ZeroVector;
	for (int32 i = Body; Bodies.IsValidIndex(i) && Bodies[i].Parent != INDEX_NONE; i = Bodies[i].Parent)
	{
		FVector P, V;
		OnOrbit(Bodies[i], Time, P, V);
		Out += V;
	}
	return Out;
}

FQuat PlanetSystem::FSystem::SpinAt(int32 Body, double Time) const
{
	const FBody& B = Bodies[Body];
	return Axis(B) * FQuat(FVector::UpVector, B.SpinPhase + 2.0 * PI * FMath::Fmod(Time, B.SpinPeriod) / B.SpinPeriod);
}

FVector PlanetSystem::FSystem::SpinRate(int32 Body) const
{
	return Axis(Bodies[Body]).RotateVector(FVector::UpVector) * (2.0 * PI / Bodies[Body].SpinPeriod);
}

int32 PlanetSystem::FSystem::Strongest(const FVector& Place, double Time) const
{
	int32 Best = 0;
	for (int32 i = 1; i < Bodies.Num(); ++i)
	{
		// A moon only counts for who is already in the zone of its planet.
		if (Bodies[i].Parent != Best && Bodies[i].Parent != 0) continue;
		if (FVector::DistSquared(Place, At(i, Time)) < FMath::Square(Bodies[i].Influence)) Best = i;
	}
	return Best;
}

FVector PlanetSystem::FSystem::Outward(int32 Body, const FVector& Local, double Time) const
{
	return At(Body, Time) + SpinAt(Body, Time).RotateVector(Local);
}

FVector PlanetSystem::FSystem::Inward(int32 Body, const FVector& Place, double Time) const
{
	return SpinAt(Body, Time).UnrotateVector(Place - At(Body, Time));
}

void PlanetSystem::FSystem::Change(int32 From, int32 To, double Time, FVector& Local, FVector& Velocity) const
{
	const FQuat A = SpinAt(From, Time), B = SpinAt(To, Time);
	const FVector Around = A.RotateVector(Local);
	const FVector Place = Around + (At(From, Time) - At(To, Time));
	const FVector Speed = A.RotateVector(Velocity) + FVector::CrossProduct(SpinRate(From), Around) + (VelocityAt(From, Time) - VelocityAt(To, Time));
	Local = B.UnrotateVector(Place);
	Velocity = B.UnrotateVector(Speed - FVector::CrossProduct(SpinRate(To), Place));
}

void PlanetSystem::FSystem::SetMorning(int32 Body, const FVector& Dir, double HoursFromNoon)
{
	FBody& B = Bodies[Body];
	const FVector Sun = -At(Body, 0.0).GetSafeNormal();
	// Early summer where one starts.
	B.TiltToward = FMath::Atan2(Sun.Y, Sun.X) + (Dir.Z < 0.0 ? PI : 0.0);
	const FVector Seen = Axis(B).UnrotateVector(Sun);
	B.SpinPhase = FMath::Atan2(Seen.Y, Seen.X) - FMath::Atan2(Dir.Y, Dir.X) + HoursFromNoon / 24.0 * 2.0 * PI;
}
