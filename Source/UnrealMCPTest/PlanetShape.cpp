#include "PlanetShape.h"
#include "PlanetDetail.h"
#include "PlanetWetness.h"

namespace
{
	double Noise(const FVector& P) { return FMath::PerlinNoise3D(P); }

	double Fbm(FVector P, int32 Octaves)
	{
		double Sum = 0.0, Amp = 0.5;
		for (int32 i = 0; i < Octaves; ++i)
		{
			Sum += Amp * Noise(P);
			P = P * 2.03 + FVector(17.1, 9.2, 31.7);
			Amp *= 0.5;
		}
		return Sum;
	}

	/** Sharp crests: 0..1. */
	double Ridged(FVector P, int32 Octaves)
	{
		double Sum = 0.0, Amp = 0.55, Prev = 1.0;
		for (int32 i = 0; i < Octaves; ++i)
		{
			// The crest is rounded off a little: a perfect edge falls between the points of any mesh.
			const double Raw = Noise(P);
			double N = 1.0 - (FMath::Sqrt(Raw * Raw + 0.0009) - 0.03) / 0.97;
			N = N * N * N;
			Sum += N * Amp * Prev;
			Prev = FMath::Clamp(N * 1.6, 0.0, 1.0);
			P = P * 2.11 + FVector(5.3, 11.9, 2.7);
			Amp *= 0.5;
		}
		return FMath::Clamp(Sum, 0.0, 1.0);
	}

	double Smooth(double A, double B, double X) { return FMath::SmoothStep(A, B, X); }

	/** Room left under the relief limits for hills and small detail, cm. */
	constexpr double DetailReserve = 450.0;
	constexpr double HillReserve = 4200.0;

	constexpr double RiverDepth = 250.0;

	/** Abyssal plain over the ocean depth; the rest is left to the trenches. */
	constexpr double AbyssShare = 0.6;

	FVector Warped(const FPlanetShape& Shape, const FVector& Dir)
	{
		// Domain warp so coastlines are ragged rather than blobby.
		return Dir + FVector(
			Fbm(Dir * 2.6 + Shape.Offset[0], 3),
			Fbm(Dir * 2.6 + Shape.Offset[1], 3),
			Fbm(Dir * 2.6 + Shape.Offset[2], 3)) * 0.35;
	}

	/** An ocean world is the same one, sunk: only its heights stand out of the sea. */
	double Sunk(const FPlanetShape& Shape) { return Shape.Nature == PlanetSystem::EKind::Ocean ? 0.17 : 0.0; }

	/** Normalised temperature (about 0.1 freezing, 1 hot) and moisture, shared by ground and biomes. */
	void Air(const FPlanetShape& Shape, const FVector& Dir, double HeightCm, double& Temperature, double& Moisture, double& Jitter)
	{
		const double Alt = HeightCm / FMath::Max(1.0, Shape.MountainHeight);
		Jitter = Fbm(Dir * (38.0 * Shape.Scale) + Shape.Offset[2], 3);
		// One size of patch alone makes a regular speckle over the tens of km where a climate gives way to another on a big
		// planet: most of the raggedness there comes from patches of every size, up to a few km.
		const double Broad = Shape.Scale > 1.5 ? 0.8 * Fbm(Dir * (38.0 * FMath::Pow(Shape.Scale, 0.35)) + Shape.Offset[2] * 1.7, 6) + 0.3 * Jitter : Jitter;
		Temperature = 1.05 - FMath::Abs(Dir.Z) * 0.95 - FMath::Max(0.0, Alt) * 0.75 + Broad * 0.18
			+ Noise(Dir * 3.3 + Shape.Offset[1]) * 0.18 + (Shape.MeanC - 15.0) / 40.0;
		Moisture = 0.5 + Fbm(Dir * 3.1 + Shape.Offset[4], 4) * 1.5 + Broad * 0.25;
	}
}

void FPlanetShape::Init(int32 InSeed, double InRadius, double InMountainHeight, double InOceanDepth)
{
	Seed = InSeed;
	Radius = InRadius;
	MountainHeight = InMountainHeight;
	OceanDepth = InOceanDepth;
	Scale = InRadius / ShapeUnit;
	Rise = InMountainHeight / ReliefUnit;
	FRandomStream Rng(InSeed);
	for (FVector& O : Offset)
	{
		O = FVector(Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f), Rng.FRandRange(-100.f, 100.f));
	}

	// A constant number per square kilometre, up to what a distance test per height can bear (a grid, later).
	const int32 Wanted = IsDry() && Nature != PlanetSystem::EKind::Volcanic ? 0
		: FMath::Clamp(FMath::RoundToInt(MaxVolcanoes * Scale * Scale), MaxVolcanoes, MostVolcanoes);
	Volcanoes.Reset();
	VolcanoShare.Reset();
	for (int32 Try = 0; Try < 500 * Wanted && Volcanoes.Num() < Wanted; ++Try)
	{
		const FVector Dir = Rng.VRand();
		if (Continent(Dir) < 0.08) continue;
		bool bApart = true;
		for (const FVector& Other : Volcanoes)
		{
			bApart &= FVector::Dist(Dir, Other) * Radius > 4.0 * VolcanoSize();
		}
		if (!bApart) continue;
		const int32 i = Volcanoes.Add(Dir);
		// The first is large and awake, so that every planet has one to show.
		const float Share = i == 0 ? 1.f : FMath::Lerp(0.3f, 1.4f, FMath::Pow(Rng.FRand(), 2.5f));
		const bool bAwake = i == 0 || Nature == PlanetSystem::EKind::Volcanic || Rng.FRand() < 0.3f;
		VolcanoShare.Add(bAwake ? Share : -Share);
	}
	VolcanoCount = Volcanoes.Num();
	BuildHydrology();
}

void FPlanetShape::BuildHydrology()
{
	Hydrology.Reset();
	if (!bHydrology || IsDry()) return;

	// Tracing takes a second or so: once per planet, however often the world is laid out again.
	static FCriticalSection Guard;
	static TMap<FString, TSharedPtr<const FPlanetHydrology>> Built;
	const FString Key = FString::Printf(TEXT("%d %.0f %.0f %.0f %d"), Seed, Radius, MountainHeight, OceanDepth, int32(bRivers));
	FScopeLock Lock(&Guard);
	if (const TSharedPtr<const FPlanetHydrology>* Known = Built.Find(Key))
	{
		Hydrology = *Known;
		return;
	}

	const double Began = FPlatformTime::Seconds();
	auto Relief = [this](const FVector& Dir) { return RawHeight(Dir); };
	constexpr int32 Wanted = 22;
	TArray<FVector> Sources;

	FRandomStream Rng(Seed + 31);
	// Spread over the heights.
	for (int32 i = 0; i < 40000 && Sources.Num() < Wanted; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		if (RawHeight(Dir) < FMath::Max(3000.0, 0.2 * MountainHeight)) continue;
		if (Sources.ContainsByPredicate([&](const FVector& Other) { return FVector::Dist(Dir, Other) * Radius < 20000.0; })) continue;
		Sources.Add(Dir);
	}

	TSharedPtr<FPlanetHydrology> Traced = MakeShared<FPlanetHydrology>();
	Traced->Build(Relief, Radius, Sources);
	Hydrology = Traced;
	const double TracingEnd = FPlatformTime::Seconds();
	// One lands within sight of a fall: the land is searched around the falls, not a fall around a fixed place (T238).
	if (Nature != PlanetSystem::EKind::Ocean)
	{
		for (const bool bMild : { true, false })
		{
			for (int32 i = 0; i < Traced->Falls.Num() * 36 && Traced->Landing.IsZero(); ++i)
			{
				const FPlanetFall& Fall = Traced->Falls[i % Traced->Falls.Num()];
				const int32 Turn = i / Traced->Falls.Num();
				if (Fall.Top - Fall.Bottom < 500.0) continue;
				FVector T, B;
				Fall.Dir.FindBestAxisVectors(T, B);
				const double Angle = Turn * PI / 6.0, Distance = 15000.0 + 12000.0 * (Turn / 12);
				const FVector Dir = (Fall.Dir + (T * FMath::Cos(Angle) + B * FMath::Sin(Angle)) * (Distance / Radius)).GetSafeNormal();
				const double H = Height(Dir);
				if (H > 350.0 && H < 40000.0 && Hydrology->BankDistance(Dir) >= FPlanetHydrology::Influence && WaterLevel(Dir) <= 0.0 && CanLand(Dir, H, 300000.0, true, bMild)) Traced->Landing = Dir;
			}
		}
	}
	Built.Add(Key, Hydrology);
	UE_LOG(LogTemp, Log, TEXT("Hydrology of seed %d: %d courses, %d lakes, %d falls in %.2f s (tracing %.2f, landing %.2f)"),
		Seed, Traced->Courses.Num(), Traced->Lakes.Num(), Traced->Falls.Num(), FPlatformTime::Seconds() - Began, TracingEnd - Began, FPlatformTime::Seconds() - TracingEnd);
}

double FPlanetShape::WaterLevel(const FVector& Dir) const
{
	FPlanetHydrology::FWaterAt Water;
	return Hydrology && Hydrology->Water(Dir, Water) ? FMath::Max(0.0, Water.Level) : 0.0;
}

double FPlanetShape::Continent(const FVector& Dir) const
{
	if (IsDry()) return 0.3;   // all inland
	return Fbm(Warped(*this, Dir) * 1.9 + Offset[3], ContinentOctaves()) + 0.03 - Sunk(*this);
}

double FPlanetShape::CoastDistance(const FVector& Dir) const
{
	// The continent field is zero on the coast and falls away to sea at about CoastSlope per unit of the unit sphere.
	constexpr double CoastSlope = 2.2;
	return FMath::Max(0.0, -Continent(Dir)) * Radius / CoastSlope;
}

double FPlanetShape::Exposure(const FVector& Dir, double Ground) const
{
	if (Ground >= 0.0) return 0.0;   // lakes, rivers and marshes lie above the sea
	// 400 m from the coast the short waves have all their room, and there the long ones begin (PlanetWaves::LongShare): they are whole
	// six kilometres out, over deep water.
	constexpr double FullFetch = 40000.0, FarFetch = 600000.0;
	const double Coast = CoastDistance(Dir);
	const double Deep = FMath::Clamp(-Ground / FMath::Max(1.0, OceanDepth), 0.0, 1.0);
	return FMath::Clamp(0.5 * Smooth(0.0, 1.0, Coast / FullFetch) + 0.5 * Smooth(FullFetch, FarFetch, Coast) * (0.5 + 0.5 * Deep), 0.0, 1.0);
}

int32 FPlanetShape::ContinentOctaves() const
{
	// A bigger planet keeps the ragged coasts of the small one: one octave more each time the scale doubles.
	return 6 + FMath::FloorToInt32(FMath::Loge(Scale) / FMath::Loge(2.03));
}

double FPlanetShape::MarshMask(const FVector& Dir) const
{
	if (IsDry()) return 0.0;
	// Marshes some 2 km across: narrower, they were crumbs between two pools.
	const double Region = Smooth(0.0, 0.25, Noise(Dir * (1.5 * Scale) + Offset[8]));
	if (Region <= 0.0) return 0.0;
	double Temperature, Moisture, Jitter;
	Air(*this, Dir, 0.0, Temperature, Moisture, Jitter);
	return Region * Smooth(0.52, 0.66, Moisture) * Smooth(0.25, 0.40, Temperature);
}

double FPlanetShape::VolcanoDistance(const FVector& Dir, int32* Which) const
{
	double Best = UE_BIG_NUMBER, Size = VolcanoSize();
	int32 Nearest = INDEX_NONE;
	for (int32 i = 0; i < VolcanoCount; ++i)
	{
		const double Own = VolcanoSize() * FMath::Abs(VolcanoShare[i]);
		const double Away = FVector::Dist(Dir, Volcanoes[i]) * Radius / Own;
		if (Away >= Best) continue;
		Best = Away;
		Size = Own;
		Nearest = i;
	}
	if (Which) *Which = Nearest;
	// Flows went further one way than another: the foot is lobed, the crater stays round.
	if (Best > 0.2 && Best < 1.6)
	{
		const double Lobes = Fbm(Dir * (2.2 * Radius / Size) + Offset[8], 5);
		Best = FMath::Max(0.2, Best * (1.0 + 0.9 * Lobes * Smooth(0.2, 0.7, Best)));
	}
	return Best;
}

double FPlanetShape::LavaDistance(const FVector& Dir) const
{
	int32 Which;
	const double Away = VolcanoDistance(Dir, &Which);
	return Which != INDEX_NONE && VolcanoShare[Which] < 0.f ? Away * 3.0 : Away;
}

namespace
{
	// Continent field between which the tidal channels end: 0.9 km and 2.3 km inland on the starting planet.
	constexpr double TidalFrom = 0.02, TidalTo = 0.05;

	/** The channels follow the zero line of a noise field, bent by a second one so they meander. */
	double Channel(const FPlanetShape& Shape, const FVector& Dir)
	{
		const double Fine = 14.0 * Shape.Scale;
		const FVector Bend(Noise(Dir * Fine + Shape.Offset[2]), Noise(Dir * Fine + Shape.Offset[3]), Noise(Dir * Fine + Shape.Offset[4]));
		return Noise(Dir * (7.0 * Shape.Scale) + Bend * 0.25 + Shape.Offset[6]);
	}

	/** The highest the ground stands this far from the line: the bed, a shore, then a side of some 1 in 12. */
	double ChannelGround(double Away)
	{
		return FMath::Lerp(-RiverDepth, 30.0, Smooth(0.022, 0.06, Away)) + 3400.0 * FMath::Max(0.0, Away - 0.06);
	}
}

double FPlanetShape::Height(const FVector& Dir) const
{
	const double Raw = RawHeight(Dir);
	return Hydrology ? FMath::Clamp(Hydrology->Carve(Dir, Raw), -OceanDepth, MountainHeight) : Raw;
}

double FPlanetShape::RawHeight(const FVector& Dir) const
{
	if (IsDry()) return DryHeight(Dir);
	const FVector P = Warped(*this, Dir);
	const double Continent = Fbm(P * 1.9 + Offset[3], ContinentOctaves()) + 0.03 - Sunk(*this);
	const double Land = Smooth(0.0, 0.16, Continent);

	double H;
	if (Continent < 0.0)
	{
		H = -OceanDepth * AbyssShare * Smooth(0.0, 0.22, -Continent);

		// Long narrow furrows in the open sea.
		const double Furrow = (1.0 - Smooth(0.03, 0.10, FMath::Abs(Noise(P * 3.1 + Offset[9])))) * Smooth(0.05, 0.16, -Continent);
		H = FMath::Lerp(H, -(OceanDepth - DetailReserve), Furrow);

		// A channel runs on under the sea and fills up little by little: cut at the coast it was a wall.
		const double Estuary = bRivers ? Smooth(-0.03, 0.0, Continent) : 0.0;
		if (Estuary > 0.0) H = FMath::Lerp(H, FMath::Min(H, ChannelGround(FMath::Abs(Channel(*this, Dir)))), Estuary);
	}
	else
	{
		const double Plains = 1200.0 * Smooth(0.0, 0.05, Continent);
		const double Hills = FMath::Max(0.0, Fbm(P * (13.0 * Scale) + Offset[4], 4) + 0.12) * 4500.0 * Land;
		const double Belt = Smooth(-0.02, 0.28, Noise(P * 2.7 + Offset[5])) * Smooth(0.02, 0.18, Continent);
		const double Mountains = Belt > 0.0 ? Ridged(P * (7.5 * Scale / Rise) + Offset[6], 5) * Belt * (MountainHeight - HillReserve - DetailReserve) : 0.0;
		H = Plains + Hills + Mountains;

		const double Cliffs = Smooth(0.10, 0.30, Noise(P * (9.0 * Scale) + Offset[1])) * Smooth(0.03, 0.10, Continent);
		if (Cliffs > 0.0 && H > 600.0)
		{
			constexpr double Step = 1100.0;
			const double Level = H / Step;
			// Sheer in the hills; on the flanks of the mountains, steep already, the same steps would be walls the mesh cuts into teeth.
			const double Half = FMath::Lerp(0.08, 0.46, Smooth(1500.0, 9000.0, Mountains));
			const double Terrace = (FMath::FloorToDouble(Level) + Smooth(0.5 - Half, 0.5 + Half, FMath::Frac(Level))) * Step;
			H = FMath::Lerp(H, Terrace, Cliffs);
		}

		// High plains: wide tablelands away from the mountain belts.
		const double Plateau = Smooth(0.12, 0.30, Noise(P * 3.6 + Offset[10])) * Smooth(0.07, 0.14, Continent) * (1.0 - Belt);
		if (Plateau > 0.0) H = FMath::Lerp(H, 3400.0 * Rise + (H - Plains) * 0.2, Plateau);

		// Marshes lie flat just above the sea, pitted with pools.
		if (H < 2000.0)
		{
			const double Marsh = MarshMask(Dir) * (1.0 - Smooth(900.0, 2000.0, H)) * Smooth(0.0, 0.006, Continent);
			if (Marsh > 0.0) H = FMath::Lerp(H, 55.0 + Noise(Dir * (900.0 * Scale) + Offset[8]) * 130.0, Marsh);
		}

		// Lakes: basins of the inland lowlands.
		if (H < 3000.0)
		{
			const double Basin = LakeMask(Dir) * (1.0 - Smooth(2000.0, 3000.0, H));
			if (Basin > 0.0) H = FMath::Lerp(H, -350.0, Basin);
		}

		// Tidal channels, along the coasts only: inland they were trenches of sea water without a way to flow (T238).
		const double Tidal = bRivers ? 1.0 - Smooth(TidalFrom, TidalTo, Continent) : 0.0;
		if (Tidal > 0.0) H = FMath::Lerp(H, FMath::Min(H, ChannelGround(FMath::Abs(Channel(*this, Dir)))), Tidal);
	}

	int32 Volcano;
	const double Cone = VolcanoDistance(Dir, &Volcano);
	if (Cone < 1.0)
	{
		constexpr double Crater = 0.2;
		const double Flank = 1.0 - FMath::Max(Cone, Crater);
		const double Share = FMath::Abs(VolcanoShare[Volcano]);
		H += VolcanoRise() * Share * Flank * Flank;
		if (Cone < Crater) H -= 2000.0 * Rise * Share * (1.0 - FMath::Square(Cone / Crater));
	}

	// Small relief, faded out near the shore to keep beaches walkable.
	const double Shore = 0.3 + 0.7 * Smooth(0.0, 600.0, FMath::Abs(H));
	H += (Fbm(Dir * (90.0 * Scale) + Offset[7], 3) * 420.0 + Noise(Dir * (420.0 * Scale) + Offset[0]) * 22.0) * Shore;
	return FMath::Clamp(H, -OceanDepth, MountainHeight);
}

double FPlanetShape::LakeMask(const FVector& Dir) const
{
	if (IsDry()) return 0.0;
	const double Inland = Smooth(0.08, 0.14, Continent(Dir));
	if (Inland <= 0.0) return 0.0;
	// Lake country some 12 km across, with few lakes elsewhere; in it, a ragged field 2.5 km wide down to 80 m, so that
	// the lakes are of every size and their shores are indented.
	const double Country = Smooth(0.05, 0.35, Noise(Dir * (0.25 * Scale) + Offset[2]));
	const double From = FMath::Lerp(0.36, 0.15, Country);
	return Inland * Smooth(From, From + 0.05, Fbm(Dir * (1.2 * Scale) + Offset[9], 6));
}

double FPlanetShape::River(const FVector& Dir) const
{
	if (IsDry() || !bRivers) return 0.0;
	const double Tidal = 1.0 - Smooth(TidalFrom, TidalTo, Continent(Dir));
	return Tidal > 0.0 ? Tidal * (1.0 - Smooth(0.022, 0.06, FMath::Abs(Channel(*this, Dir)))) : 0.0;
}

FVector FPlanetShape::Stream(const FVector& Dir) const
{
	const double Running = River(Dir);
	if (Running <= 0.0) return FVector::ZeroVector;
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	const auto Slope = [&](double StepCm, auto&& Field)
	{
		const double E = StepCm / Radius;
		return T * (Field((Dir + T * E).GetSafeNormal()) - Field((Dir - T * E).GetSafeNormal()))
			+ B * (Field((Dir + B * E).GetSafeNormal()) - Field((Dir - B * E).GetSafeNormal()));
	};
	// Along the line the channel follows, by as much as that leads out to sea: still where it runs level with the coast.
	const FVector Along = FVector::CrossProduct(Dir, Slope(500.0, [&](const FVector& D) { return Channel(*this, D); })).GetSafeNormal(FPlanetHydrology::Tiny);
	const FVector Out = -Slope(20000.0, [&](const FVector& D) { return Continent(D); }).GetSafeNormal(FPlanetHydrology::Tiny);
	return Along * (FVector::DotProduct(Along, Out) * 80.0 * Running);
}

double FPlanetShape::GrassGrowth(const FVector& Dir) const
{
	// Broad patches with ragged edges.
	const double Patch = Noise(Dir * (80.0 * Scale) + Offset[5]) + 0.35 * Noise(Dir * (260.0 * Scale) + Offset[7]);
	return Smooth(-0.12, 0.22, Patch);
}

double FPlanetShape::StoneField(const FVector& Dir) const
{
	// Fields some fifty metres across, broken into heaps of ten.
	const double Patch = Noise(Dir * (55.0 * Scale) + Offset[3]) + 0.6 * Noise(Dir * (240.0 * Scale) + Offset[4]);
	return FMath::Lerp(0.05, 1.0, Smooth(0.0, 0.45, Patch));
}

FVector FPlanetShape::Normal(const FVector& Dir, double StepCm) const
{
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	const double E = StepCm / Radius;
	const FVector A0 = Surface((Dir - T * E).GetSafeNormal());
	const FVector A1 = Surface((Dir + T * E).GetSafeNormal());
	const FVector B0 = Surface((Dir - B * E).GetSafeNormal());
	const FVector B1 = Surface((Dir + B * E).GetSafeNormal());
	const FVector N = FVector::CrossProduct(A1 - A0, B1 - B0).GetSafeNormal();
	return FVector::DotProduct(N, Dir) < 0.0 ? -N : N;
}

double FPlanetShape::Seaside(const FVector& Dir) const
{
	return 1.0 - Smooth(15000.0, 50000.0, Continent(Dir) * Radius / 2.2);
}

double FPlanetShape::Arid(const FPlanetClimate& Air)
{
	return Smooth(16.0, 20.0, Air.TemperatureC) * (1.0 - Smooth(0.30, 0.45, Air.Moisture));
}

FPlanetClimate FPlanetShape::Climate(const FVector& Dir, double HeightCm) const
{
	double Temperature, Moisture, Jitter;
	Air(*this, Dir, HeightCm, Temperature, Moisture, Jitter);
	return { Temperature * 40.0 - 8.0, FMath::Clamp(Moisture, 0.0, 1.0) };
}

FLinearColor FPlanetShape::Weights(const FVector& Dir, double HeightCm, double SlopeCos) const
{
	const double Alt = HeightCm / FMath::Max(1.0, MountainHeight);
	double Temperature, Moisture, Jitter;
	Air(*this, Dir, HeightCm, Temperature, Moisture, Jitter);

	if (IsDry())
	{
		// Bare rock on the slopes and in patches, dust, sand or snow where they can lie.
		const double Bare = FMath::Clamp(FMath::Max(1.0 - Smooth(0.78, 0.90, SlopeCos + Jitter * 0.06), 0.8 * Smooth(0.10, 0.30, Jitter)), 0.0, 1.0);
		const bool bIce = Nature == PlanetSystem::EKind::Ice;
		return FLinearColor(float(Bare), 0.f, bIce ? 0.f : float(1.0 - Bare), bIce ? float(1.0 - Bare) : 0.f);
	}

	double Snow = 1.0 - Smooth(0.10, 0.20, Temperature);
	// Sand settles on far steeper slopes under the sea than in the rain and wind.
	const double Sunk = 1.0 - Smooth(-400.0, -100.0, HeightCm);
	const double Rock = FMath::Max(1.0 - Smooth(0.74 - 0.20 * Sunk, 0.86 - 0.20 * Sunk, SlopeCos + Jitter * 0.06), Smooth(0.55, 0.75, Alt + Jitter * 0.2));
	double Beach = 1.0 - Smooth(90.0, 260.0, HeightCm + Jitter * 160.0);
	if (Beach > 0.0 && HeightCm > 0.0)
	{
		// The swell makes the beaches: a few hundred metres inland the water only bares a thin edge, grass holds the rest.
		const double Coast = Seaside(Dir);
		Beach *= FMath::Lerp(1.0 - Smooth(5.0, 60.0, HeightCm + Jitter * 80.0), 1.0, Coast);
	}
	const double Desert = Smooth(0.60, 0.75, Temperature) * (1.0 - Smooth(0.30, 0.45, Moisture));
	double Lush = Smooth(0.42, 0.66, Moisture);
	double Bare = Rock;

	// A volcano keeps its flanks warm: no snow holds there, whatever the altitude; scoria between the outcrops.
	const double Warm = 1.0 - Smooth(0.80, 0.95, LavaDistance(Dir));
	if (Warm > 0.0)
	{
		Snow *= 1.0 - Warm;
		Lush *= 1.0 - Warm;
		Bare = FMath::Max(Bare, Warm * (0.55 + 0.45 * Smooth(-0.1, 0.25, Jitter)));
	}

	// The bed and the edge of a course or a lake: bare shingle and sand, where neither snow nor grass holds.
	FPlanetHydrology::FWaterAt Water;
	if (Hydrology && Hydrology->Water(Dir, Water) && HeightCm < Water.Level + 15.0)
	{
		const double Out = Smooth(-30.0, 15.0, HeightCm - Water.Level + Jitter * 25.0);
		Snow *= Out;
		Lush *= Out;
		Beach = FMath::Max(Beach, 1.0 - Out);
	}
	double Level, Edge;
	if (Hydrology && Hydrology->Shore(Dir, Level, Edge) && Edge > 0.0 && Edge < 7000.0 && Level > 20.0)
	{
		// Shingle on the shore, broken up, then the green that lives off the water, whatever the climate around.
		const double Over = HeightCm - Level;
		const double Shingle = (1.0 - Smooth(5.0, 45.0, Over + Jitter * 60.0)) * (1.0 - Smooth(150.0, 500.0, Edge + Jitter * 400.0));
		const double Damp = (1.0 - Smooth(1500.0, 7000.0, Edge + Jitter * 2500.0)) * (1.0 - Smooth(250.0, 900.0, Over));
		Lush = FMath::Max(Lush, 0.85 * Damp * (1.0 - Snow)) * (1.0 - Shingle);
		Beach = FMath::Max(Beach, Shingle);
		Snow *= 1.0 - Shingle;
		// Earth and roots hold a bank that would be bare rock on a mountain.
		Bare *= 1.0 - 0.8 * Damp * Smooth(0.60, 0.80, SlopeCos);
	}

	return FLinearColor(
		float(FMath::Clamp(Bare, 0.0, 1.0)),
		float(FMath::Clamp(Lush, 0.0, 1.0)),
		float(FMath::Clamp(FMath::Max(Beach, Desert), 0.0, 1.0)),
		float(FMath::Clamp(Snow, 0.0, 1.0)));
}

double FPlanetShape::MarshShare(const FVector& Dir, double HeightCm, const FLinearColor& W) const
{
	if (HeightCm > 750.0) return 0.0;
	const double Mask = MarshMask(Dir);
	if (Mask <= 0.0) return 0.0;
	return Smooth(0.2, 0.8, Mask) * (1.0 - Smooth(450.0, 750.0, HeightCm)) * Smooth(0.0, 0.006, Continent(Dir))
		* (1.0 - Smooth(0.3, 0.7, W.R)) * (1.0 - Smooth(0.3, 0.7, W.A));
}

float FPlanetShape::GroundWater(const FPlanetClimate& Air, EPlanetBiome Here, double HeightCm) const
{
	return IsDry() ? PlanetWetness::GroundBaseline(Air, Here) : PlanetWetness::ShoreBaseline(Air, Here, HeightCm);
}

FLinearColor FPlanetShape::GroundLook(const FVector& Dir, double HeightCm, const FLinearColor& W, double SlopeCos) const
{
	const double Bog = MarshShare(Dir, HeightCm, W);
	const FPlanetClimate Air = Climate(Dir, HeightCm);
	// Under the marsh and around its pools lies the meadow or the wood of the place, not the bed of a sea.
	const double H = Bog > 0.0 ? FMath::Max(HeightCm, 40.0) : HeightCm;
	// The same order as Biome(), but each limit is a band and not a line: a colour chosen biome by biome, vertex by vertex,
	// drew the triangles of the ground around every patch (T252).
	FLinearColor Look(0.f, 0.f, 0.f, 0.f);
	double Left = 1.0;
	auto Take = [&](EPlanetBiome Of, double Share)
	{
		Share *= Left;
		if (Share <= 0.0) return;
		FLinearColor Own = Tint(Of, Dir);
		Own.A = GroundWater(Air, Of, HeightCm);
		Look += Own * float(Share);
		Left -= Share;
	};
	const double Icy = Smooth(0.35, 0.65, W.A), Stony = Smooth(0.35, 0.65, W.R);
	if (IsDry())
	{
		Take(EPlanetBiome::Snow, Icy);
		Take(EPlanetBiome::Rock, Stony);
		Take(Nature == PlanetSystem::EKind::Volcanic ? EPlanetBiome::Volcanic : EPlanetBiome::Desert, 1.0);
	}
	else
	{
		Take(EPlanetBiome::Trench, 1.0 - Smooth(-0.80 * OceanDepth, -0.70 * OceanDepth, H));
		Take(EPlanetBiome::Underwater, 1.0 - Smooth(10.0, 50.0, H));
		if (Left > 0.0)
		{
			const double Level = WaterLevel(Dir);
			if (Level > 0.0) Take(EPlanetBiome::Underwater, 1.0 - Smooth(Level - 30.0, Level + 10.0, H));
			Take(EPlanetBiome::Volcanic, 1.0 - Smooth(0.80, 0.90, LavaDistance(Dir)));
			const double Polar = Smooth(0.80, 0.98, SlopeCos) * FMath::Max(Smooth(0.25, 0.35, H / FMath::Max(1.0, MountainHeight)), Smooth(0.90, 0.94, FMath::Abs(Dir.Z)));
			Take(EPlanetBiome::Glacier, Icy * Polar);
			Take(EPlanetBiome::Snow, Icy >= 1.0 ? 1.0 : Icy * (1.0 - Polar) / (1.0 - Icy * Polar));
			Take(EPlanetBiome::Rock, Stony);
			const double Sandy = Smooth(0.35, 0.65, W.B);
			if (Sandy > 0.0)
			{
				const double Shore = (1.0 - Smooth(200.0, 500.0, H)) * (1.0 - Arid(Air) * (1.0 - Seaside(Dir)));
				Take(EPlanetBiome::Beach, Sandy * Shore);
				Take(EPlanetBiome::Desert, Sandy >= 1.0 ? 1.0 : Sandy * (1.0 - Shore) / (1.0 - Sandy * Shore));
			}
			const double Damp = Smooth(0.4, 0.6, W.G);
			Take(EPlanetBiome::MountainForest, Damp * Smooth(3000.0 * Rise, 4000.0 * Rise, H));
			Take(EPlanetBiome::HighPlains, (1.0 - Damp) * Smooth(2300.0 * Rise, 2900.0 * Rise, H) * (1.0 - Smooth(5500.0 * Rise, 6500.0 * Rise, H)) * Smooth(0.80, 0.98, SlopeCos));
			const double Hot = Smooth(20.0, 22.0, Air.TemperatureC), Rainy = Smooth(0.54, 0.62, Air.Moisture), Parched = 1.0 - Smooth(0.26, 0.34, Air.Moisture);
			FLinearColor Warm = Tint(EPlanetBiome::TropicalForest, Dir) * float(Rainy) + Tint(EPlanetBiome::Desert, Dir) * float(Parched) + Tint(EPlanetBiome::Savanna, Dir) * float(1.0 - Rainy - Parched);
			// The water of all of these goes by the climate alone.
			FLinearColor Rest = FMath::Lerp(Tint(EPlanetBiome::Grassland, Dir), Warm, float(Hot));
			Rest.A = GroundWater(Air, EPlanetBiome::Grassland, HeightCm);
			Look += Rest * float(Left);
		}
	}
	if (Bog <= 0.0) return Look;
	FLinearColor Wet = Tint(EPlanetBiome::Marsh, Dir);
	Wet.A = GroundWater(Air, EPlanetBiome::Marsh, HeightCm);
	return FMath::Lerp(Look, Wet, float(Bog));
}

EPlanetBiome FPlanetShape::Biome(const FVector& Dir, double HeightCm, const FLinearColor& W, double SlopeCos, bool bMarshes) const
{
	if (IsDry())
	{
		if (W.A > 0.5f) return SlopeCos > 0.9 && HeightCm > 0.2 * MountainHeight ? EPlanetBiome::Glacier : EPlanetBiome::Snow;
		if (W.R > 0.5f) return EPlanetBiome::Rock;
		return Nature == PlanetSystem::EKind::Volcanic ? EPlanetBiome::Volcanic : EPlanetBiome::Desert;
	}
	if (HeightCm < 30.0) return HeightCm < -0.75 * OceanDepth ? EPlanetBiome::Trench : EPlanetBiome::Underwater;
	if (HeightCm < WaterLevel(Dir)) return EPlanetBiome::Underwater;
	if (LavaDistance(Dir) < 0.85) return EPlanetBiome::Volcanic;
	if (W.A > 0.5f)
	{
		// Ice builds up where it can rest: high flat ground and the polar caps.
		const bool bIce = SlopeCos > 0.9 && (HeightCm > 0.3 * MountainHeight || FMath::Abs(Dir.Z) > 0.92);
		return bIce ? EPlanetBiome::Glacier : EPlanetBiome::Snow;
	}
	if (W.R > 0.5f) return EPlanetBiome::Rock;
	if (bMarshes && HeightCm < 600.0 && MarshMask(Dir) > 0.5) return EPlanetBiome::Marsh;
	// The low sand of a desert far from the sea is desert, not a beach.
	if (W.B > 0.5f) return HeightCm < 300.0 && Arid(Climate(Dir, HeightCm)) * (1.0 - Seaside(Dir)) < 0.8 ? EPlanetBiome::Beach : EPlanetBiome::Desert;

	const FPlanetClimate Here = Climate(Dir, HeightCm);
	const bool bWet = W.G > 0.5f;
	if (HeightCm > 3500.0 * Rise && bWet) return EPlanetBiome::MountainForest;
	if (HeightCm > 2600.0 * Rise && HeightCm < 6000.0 * Rise && SlopeCos > 0.93 && !bWet) return EPlanetBiome::HighPlains;
	if (Here.TemperatureC > 21.0)
	{
		if (Here.Moisture > 0.58) return EPlanetBiome::TropicalForest;
		return Here.Moisture > 0.30 ? EPlanetBiome::Savanna : EPlanetBiome::Desert;
	}
	return bWet ? EPlanetBiome::Forest : EPlanetBiome::Grassland;
}

bool FPlanetShape::TreesHoldOnRock(const FPlanetClimate& Climate)
{
	return Climate.TemperatureC < 21.0 && Climate.Moisture > 0.35;
}

const TCHAR* FPlanetShape::BiomeName(EPlanetBiome Biome)
{
	static const TCHAR* Names[] = {
		TEXT("Underwater"), TEXT("Beach"), TEXT("Desert"), TEXT("Grassland"), TEXT("Forest"), TEXT("Rock"), TEXT("Snow"),
		TEXT("Trench"), TEXT("Marsh"), TEXT("Savanna"), TEXT("HighPlains"), TEXT("TropicalForest"), TEXT("MountainForest"),
		TEXT("Glacier"), TEXT("Volcanic") };
	static_assert(UE_ARRAY_COUNT(Names) == int32(EPlanetBiome::Count), "one name per biome");
	return Names[FMath::Clamp(int32(Biome), 0, int32(EPlanetBiome::Count) - 1)];
}

FLinearColor FPlanetShape::GroundTint(EPlanetBiome Biome)
{
	switch (Biome)
	{
	case EPlanetBiome::Underwater: return FLinearColor(0.75f, 0.85f, 0.80f);
	case EPlanetBiome::Trench: return FLinearColor(0.45f, 0.50f, 0.55f);
	case EPlanetBiome::Desert: return FLinearColor(1.15f, 0.92f, 0.68f);
	case EPlanetBiome::Savanna: return FLinearColor(1.35f, 1.08f, 0.62f);
	case EPlanetBiome::Marsh: return FLinearColor(0.55f, 0.60f, 0.42f);
	case EPlanetBiome::HighPlains: return FLinearColor(1.04f, 1.00f, 0.94f);
	case EPlanetBiome::TropicalForest: return FLinearColor(0.70f, 1.00f, 0.60f);
	case EPlanetBiome::MountainForest: return FLinearColor(0.82f, 0.90f, 0.85f);
	case EPlanetBiome::Glacier: return FLinearColor(0.80f, 0.95f, 1.12f);
	case EPlanetBiome::Volcanic: return FLinearColor(0.19f, 0.17f, 0.16f);
	default: return FLinearColor::White;
	}
}

FPlanetShape FPlanetShape::Of(const PlanetSystem::FBody& Body)
{
	using PlanetSystem::EKind;
	FPlanetShape W;
	W.Nature = Body.Kind;
	W.MeanC = Body.TemperatureC;
	W.AirShare = Body.Air;
	double Mountains = ReliefUnit, Depth = 6000.0;
	PlanetDetail::ReliefFromRadius(Body.Radius, Mountains, Depth);
	// Rivers are traced on the planets that are like home; a sea of islands has none worth the wait.
	W.bHydrology = Body.Kind == EKind::Temperate;
	W.Init(Body.Seed, Body.Radius, Mountains, Depth);
	return W;
}

double FPlanetShape::Craters(const FVector& Dir) const
{
	using PlanetSystem::EKind;
	if (Nature != EKind::Rocky && Nature != EKind::Dwarf && Nature != EKind::Moon) return 0.0;
	// Bowls of every size, the small ones the most numerous: one grid of cells per size, one impact per cell at most.
	// Those kept lie close to the sphere, so that the cells around a place hold all that can reach it.
	double Sum = 0.0;
	double Cell = Radius * 0.45;
	for (int32 Layer = 0; Layer < 7 && Cell > 3000.0; ++Layer, Cell *= 0.27)
	{
		const double F = Radius / Cell;
		const FVector Q = Dir * F;
		const FIntVector Base(FMath::FloorToInt32(Q.X), FMath::FloorToInt32(Q.Y), FMath::FloorToInt32(Q.Z));
		for (int32 i = 0; i < 27; ++i)
		{
			const FIntVector C = Base + FIntVector(i % 3 - 1, (i / 3) % 3 - 1, i / 9 - 1);
			uint32 Hash = uint32(C.X) * 73856093u ^ uint32(C.Y) * 19349663u ^ uint32(C.Z) * 83492791u ^ uint32(Seed + Layer * 7919) * 2654435761u;
			auto Next = [&Hash]()
			{
				Hash ^= Hash >> 16; Hash *= 0x7feb352du; Hash ^= Hash >> 15; Hash *= 0x846ca68bu; Hash ^= Hash >> 16;
				return double(Hash) / 4294967296.0;
			};
			const double X = Next(), Y = Next(), Z = Next();
			const FVector Centre(C.X + X, C.Y + Y, C.Z + Z);
			const double Shell = Centre.Size();
			if (FMath::Abs(Shell - F) > 0.5) continue;
			const double Wide = 0.12 + 0.33 * FMath::Square(Next());
			const double Away = FVector::Dist(Q, Centre * (F / Shell)) / Wide;
			if (Away >= 1.6) continue;
			// A fifth of their width when small, shallower and flat-floored when big; the old ones are worn.
			const double Fresh = 0.35 + 0.65 * Next();
			const double Deep = FMath::Min(0.36 * Wide * Cell, 0.16 * MountainHeight + 0.02 * Wide * Cell) * Fresh;
			const double Rim = 0.22 * Deep;
			Sum += Away < 1.0 ? FMath::Lerp(-Deep, Rim, Away * Away * Away) : Rim * FMath::Square((1.6 - Away) / 0.6);
		}
	}
	return Sum;
}

double FPlanetShape::DryHeight(const FVector& Dir) const
{
	using PlanetSystem::EKind;
	const FVector P = Warped(*this, Dir);
	if (!PlanetSystem::HasGround(Nature)) return 0.0;   // the top of the clouds, or the face of the star
	const double M = MountainHeight;
	const double Swell = Fbm(P * 2.3 + Offset[3], 5);      // about -0.4 to 0.4
	const double Belt = Smooth(0.0, 0.30, Noise(P * 2.7 + Offset[5]));
	const double Peaks = Belt > 0.0 ? Ridged(P * (7.5 * Scale / Rise) + Offset[6], 5) * Belt : 0.0;
	double H;
	switch (Nature)
	{
	case EKind::Desert:
	{
		H = M * (0.10 + 0.16 * Swell + 0.60 * Peaks);
		// Tablelands cut in steps.
		const double Mesa = Smooth(0.10, 0.20, Noise(P * (9.0 * Scale / Rise) + Offset[1])) * (1.0 - Belt);
		H += Mesa * 0.12 * M;
		// Dunes 200 m apart, with smaller ones on their backs, away from the rock.
		const double Field = Smooth(-0.15, 0.15, Noise(P * 6.0 + Offset[10])) * (1.0 - Mesa) * (1.0 - Smooth(0.0, 0.3, Peaks));
		if (Field > 0.0)
		{
			const double Crest = 1.0 - FMath::Abs(Noise(Dir * (15.0 * Scale) + Offset[8]));
			const double Back = 1.0 - FMath::Abs(Noise(Dir * (75.0 * Scale) + Offset[9]));
			H += Field * (Crest * Crest * 2600.0 + Back * Back * 220.0);
		}
		break;
	}
	case EKind::Ice:
	{
		H = M * (0.14 + 0.16 * Swell + 0.65 * Peaks);
		// Long cracks where the ice was pulled apart, with a lip on each side.
		const double Line = FMath::Abs(Noise(P * (3.0 * Scale / Rise) + Offset[9]));
		H += 900.0 * (1.0 - Smooth(0.03, 0.09, Line)) - 3600.0 * (1.0 - Smooth(0.008, 0.032, Line));
		break;
	}
	case EKind::Volcanic:
	{
		// Sheets of lava one over the other.
		const double Sheets = Smooth(-0.05, 0.05, Noise(P * (4.0 * Scale / Rise) + Offset[10]));
		H = M * (0.10 + 0.16 * Swell + 0.35 * Peaks) + Sheets * 700.0;
		int32 Volcano;
		const double Cone = VolcanoDistance(Dir, &Volcano);
		if (Cone < 1.0)
		{
			const double Flank = 1.0 - FMath::Max(Cone, 0.2);
			const double Share = FMath::Abs(VolcanoShare[Volcano]);
			H += VolcanoRise() * Share * Flank * Flank;
			if (Cone < 0.2) H -= 2000.0 * Rise * Share * (1.0 - FMath::Square(Cone / 0.2));
		}
		break;
	}
	case EKind::Dense:
	{
		// Wide plains, and high ground broken into blocks.
		const double High = Smooth(0.05, 0.16, Noise(P * 2.2 + Offset[10]));
		H = M * (0.10 + 0.14 * Swell + 0.28 * High + 0.35 * Peaks);
		if (High > 0.0) H += High * 0.05 * M * Smooth(-0.1, 0.1, Noise(P * (12.0 * Scale / Rise) + Offset[1]));
		break;
	}
	default:
		H = M * (0.34 + 0.22 * Swell + 0.22 * Peaks) + Craters(Dir);
		break;
	}
	H += Fbm(Dir * (90.0 * Scale) + Offset[7], 3) * 260.0 + Noise(Dir * (420.0 * Scale) + Offset[0]) * 22.0;
	// The lowest ground flattens out instead of being cut.
	constexpr double Ease = 300.0;
	if (H < DryFloor + Ease) H = DryFloor + Ease * FMath::Exp((H - DryFloor - Ease) / Ease);
	return FMath::Min(H, M);
}

FLinearColor FPlanetShape::Tint(EPlanetBiome Biome, const FVector& Dir) const
{
	using PlanetSystem::EKind;
	if (!IsDry()) return GroundTint(Biome);
	FLinearColor Ground;
	switch (Nature)
	{
	case EKind::Desert: Ground = FLinearColor(1.15f, 0.66f, 0.46f); break;
	case EKind::Ice: Ground = FLinearColor(0.82f, 0.95f, 1.10f); break;
	case EKind::Volcanic: Ground = FLinearColor(0.17f, 0.135f, 0.125f); break;
	case EKind::Dense: Ground = FLinearColor(1.02f, 0.76f, 0.40f); break;
	case EKind::Dwarf: Ground = FLinearColor(0.40f, 0.50f, 0.66f); break;
	case EKind::Moon: Ground = FLinearColor(0.58f, 0.70f, 0.92f); break;   // grey, once over a sand that is not
	default: Ground = FLinearColor(0.72f, 0.68f, 0.68f); break;
	}
	// Wide darker plains, and no two worlds of a kind quite alike.
	const float Dark = float(Smooth(0.02, 0.16, Noise(Dir * 2.1 + Offset[10])));
	const float Share = Nature == EKind::Moon ? 0.5f : 0.22f;
	const float Own = float(((uint32(Seed) * 2654435761u) >> 16) & 0xff) / 255.f - 0.5f;
	Ground *= (1.f - Share * Dark) * (Biome == EPlanetBiome::Rock ? 0.88f : 1.f);
	Ground.R *= 1.f + 0.10f * Own;
	Ground.B *= 1.f - 0.10f * Own;
	Ground.A = 1.f;
	return Ground;
}

FVector FPlanetShape::FindBiomeDirection(EPlanetBiome Wanted) const
{
	auto At = [this](const FVector& Dir)
	{
		const double H = Height(Dir);
		const double Slope = FVector::DotProduct(Normal(Dir, 300.0), Dir);
		return Biome(Dir, H, Weights(Dir, H, Slope), Slope);
	};
	const double Golden = PI * (3.0 - FMath::Sqrt(5.0));
	constexpr int32 Count = 20000;
	FVector Best = FVector::ZeroVector;
	int32 BestScore = -1;
	for (int32 i = 0; i < Count && BestScore < 8; ++i)
	{
		const double Z = 1.0 - 2.0 * (i + 0.5) / Count;
		const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
		const FVector Dir(FMath::Cos(Golden * i) * R, FMath::Sin(Golden * i) * R, Z);
		if (At(Dir) != Wanted) continue;
		// How much of the ground 30 m around is the same.
		FVector T, B;
		Dir.FindBestAxisVectors(T, B);
		int32 Score = 0;
		for (int32 k = 0; k < 8; ++k)
		{
			const double Angle = k * PI / 4.0;
			Score += At((Dir + (T * FMath::Cos(Angle) + B * FMath::Sin(Angle)) * (3000.0 / Radius)).GetSafeNormal()) == Wanted ? 1 : 0;
		}
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Dir;
		}
	}
	return Best;
}

bool FPlanetShape::CanLand(const FVector& Dir, double H, double InlandCm, bool bOpen, bool bMild) const
{
	if (Continent(Dir) * Radius / 2.2 < InlandCm) return false;
	if (bMild)
	{
		const double Celsius = Climate(Dir, H).TemperatureC;
		if (Celsius < 10.0 || Celsius > 25.0) return false;
	}
	if (Hydrology && Hydrology->BankDistance(Dir) < 500.0) return false;
	const double Slope = FVector::DotProduct(Normal(Dir, 300.0), Dir);
	if (Slope < 0.97) return false;
	const FLinearColor W = Weights(Dir, H, Slope);
	if (W.A > 0.01f) return false;
	const EPlanetBiome Here = Biome(Dir, H, W, Slope);
	if (Here != EPlanetBiome::Grassland && (Here != EPlanetBiome::Forest || bOpen)) return false;
	if (!bOpen) return true;
	// Room to set off, for the plane too: no cliff nor gully within 60 m (and no forest, above).
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	for (int32 k = 0; k < 48; ++k)
	{
		const double Turn = 2.0 * PI * k / 12.0, Far = 1500.0 * (1 + k / 12);
		const FVector Near = (Dir + (T * FMath::Cos(Turn) + B * FMath::Sin(Turn)) * (Far / Radius)).GetSafeNormal();
		if (FMath::Abs(Height(Near) - H) > 0.14 * Far + 60.0) return false;
	}
	return true;
}

FVector FPlanetShape::FindSiteNear(const FVector& Dir, double MinDistance, bool bWater, const TArray<FVector>& Taken, double Depth) const
{
	if (bWater && IsDry()) return FVector::ZeroVector;
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	auto Deep = [this](const FVector& D) { return FMath::Max(0.0, WaterLevel(D)) - Height(D); };
	const double Farthest = MinDistance + (bWater ? 5000000.0 : 600000.0);
	for (double Distance = MinDistance; Distance < Farthest; Distance += Distance < 6000.0 ? 300.0 : FMath::Max(2000.0, Distance * 0.02))
	{
		const int32 Steps = FMath::Clamp(int32(Distance / 200.0), 8, 72);
		for (int32 i = 0; i < Steps; ++i)
		{
			const double A = 2.0 * PI * i / Steps;
			const FVector D = (Dir + (T * FMath::Cos(A) + B * FMath::Sin(A)) * (Distance / Radius)).GetSafeNormal();
			// 12 m apart, so that no vehicle drives off into its neighbour.
			if (Taken.ContainsByPredicate([&](const FVector& Other) { return FVector::Dist(D, Other) * Radius < 1200.0; })) continue;
			if (bWater)
			{
				bool bFloats = Deep(D) > Depth;
				for (int32 k = 0; k < 4 && bFloats; ++k)
				{
					bFloats = Deep((D + (k & 1 ? T : B) * ((k & 2 ? 1500.0 : -1500.0) / Radius)).GetSafeNormal()) > Depth;
				}
				if (bFloats) return D;
				continue;
			}
			const double H = Height(D);
			if (H > 100.0 && H > WaterLevel(D) && FVector::DotProduct(Normal(D, 400.0), D) > 0.975) return D;
		}
	}
	return FVector::ZeroVector;
}

FVector FPlanetShape::FindSpawnDirection() const
{
	if (Hydrology && !Hydrology->Landing.IsZero()) return Hydrology->Landing;
	const double Golden = PI * (3.0 - FMath::Sqrt(5.0));
	const int32 Count = 6000;
	// First well inland (3 km from any coast, so that a walk does not end in the sea), open and mild, then giving up
	// the open ground, the mild climate and the distance in turn. The search leaves from the pole: without the
	// climate it stops at the first ground free of snow, at 0 C.
	struct FWish { double InlandCm; bool bOpen, bMild; };
	for (const FWish& Wish : { FWish{ 300000.0, true, true }, FWish{ 300000.0, false, true }, FWish{ 300000.0, false, false }, FWish{ 0.0, false, false } })
	for (int32 i = 0; i < Count; ++i)
	{
		const double Z = 1.0 - 1.6 * i / Count;
		const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
		const FVector Dir(FMath::Cos(Golden * i) * R, FMath::Sin(Golden * i) * R, Z);
		const double H = Height(Dir);
		if (IsDry())
		{
			// Any flat ground that is not the bottom of a hole, with flat ground around.
			FVector T, B;
			Dir.FindBestAxisVectors(T, B);
			bool bFlat = Craters(Dir) > -400.0;
			for (int32 k = 0; k < 4 && bFlat; ++k)
			{
				const FVector Near = (Dir + (k & 1 ? T : B) * ((k & 2 ? 1500.0 : -1500.0) / Radius)).GetSafeNormal();
				bFlat = FMath::Abs(Height(Near) - H) < 250.0;
			}
			if (bFlat && FVector::DotProduct(Normal(Dir, 300.0), Dir) > 0.975) return Dir;
			continue;
		}
		if (Nature == PlanetSystem::EKind::Ocean)
		{
			// Islands: one lands on a shore, the sea in sight.
			// The points tried are 2 km apart: from dry land one walks to the sea.
			if (H < 150.0 || Continent(Dir) * Radius / 2.2 > 300000.0) continue;
			const double Step = 4000.0 / Radius;
			FVector At = Dir, Good = FVector::ZeroVector;
			int32 Seen = 0;
			for (int32 k = 0; k < 120; ++k)
			{
				FVector T, B;
				At.FindBestAxisVectors(T, B);
				const double Here = Continent(At);
				const FVector Down = -(T * (Continent((At + T * Step).GetSafeNormal()) - Here) + B * (Continent((At + B * Step).GetSafeNormal()) - Here)).GetSafeNormal(FPlanetHydrology::Tiny);
				// The open sea, not a river on the way.
				if (Here < 0.0)
				{
					if (k - Seen < 7 && !Good.IsZero()) return Good;
					break;
				}
				const double Level = Height(At), Flat = FVector::DotProduct(Normal(At, 300.0), At);
				if (Level > 120.0 && Level < 900.0 && Flat > 0.96 && Weights(At, Level, Flat).A < 0.01f)
				{
					Good = At;
					Seen = k;
				}
				At = (At + Down * Step).GetSafeNormal();
			}
			continue;
		}
		if (H < 350.0 || H > 1800.0) continue;
		if (CanLand(Dir, H, Wish.InlandCm, Wish.bOpen, Wish.bMild)) return Dir;
	}
	return FVector::UpVector;
}

FVector FPlanetShape::FindEdgeDirection(const FString& Layer) const
{
	const int32 Channel = Layer == TEXT("rock") ? 0 : Layer == TEXT("forest") ? 1 : Layer == TEXT("sand") ? 2 : Layer == TEXT("snow") ? 3 : INDEX_NONE;
	if (Channel == INDEX_NONE) return FVector::ZeroVector;
	FRandomStream Rng(Seed + 23);
	for (int32 i = 0; i < 100000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const double H = Height(Dir);
		if (H < 150.0 || H < WaterLevel(Dir) + 150.0) continue;
		const double Slope = FVector::DotProduct(Normal(Dir, 200.0), Dir);
		const FLinearColor W = Weights(Dir, H, Slope);
		// Half of the wanted layer (the forest floor starts where the grass is lush), next to nothing of the others.
		const float Low = Channel == 1 ? 0.65f : 0.33f;
		bool bAlone = W.Component(Channel) > Low && W.Component(Channel) < Low + 0.1f;
		for (int32 c = 0; c < 4 && bAlone; ++c) bAlone = c == Channel || c == 1 || W.Component(c) < 0.05f;
		if (bAlone) return Dir;
	}
	return FVector::ZeroVector;
}

int32 FPlanetShape::ChooseSeed(int32 MapSeed, const TCHAR* CommandLine, const TCHAR* LevelOption)
{
	if (LevelOption && FCString::IsNumeric(LevelOption)) return FCString::Atoi(LevelOption);
	int32 Asked = MapSeed;
	FParse::Value(CommandLine, TEXT("PlanetSeed="), Asked);
	return Asked;
}

double FPlanetShape::ChooseRadius(double MapRadius, const TCHAR* CommandLine, const TCHAR* LevelOption)
{
	double Km = MapRadius / 100000.0;
	if (LevelOption && FCString::IsNumeric(LevelOption)) Km = FCString::Atod(LevelOption);
	else FParse::Value(CommandLine, TEXT("PlanetRadius="), Km);
	return FMath::Clamp(Km, MinRadiusKm, MaxRadiusKm) * 100000.0;
}

FVector2f FPlanetShape::WaterLook(const FVector& Dir) const
{
	// The water of the heights is clear: torrents more than the lakes where it rests.
	FPlanetHydrology::FWaterAt Course;
	if (Hydrology && Hydrology->Water(Dir, Course) && Course.Level > 100.0)
	{
		// Fresh water takes the blue away: without its share of peat it is as turquoise as a lagoon.
		return Course.bLake ? FVector2f(0.14f, 0.8f) : FVector2f(0.10f, 0.95f);
	}
	// Water inside a land mass is a lake or a river; off the coasts it is the sea, left clear.
	const double Inland = Smooth(0.02, 0.1, Continent(Dir));
	const double Running = River(Dir);
	// The mask of the marshes knows nothing of the coast: out at sea it drew green stains that showed from the air (T241).
	const double Bog = MarshMask(Dir) * Smooth(-0.004, 0.004, Continent(Dir));
	const double Rotting = Smooth(0.0, 0.3, Bog);
	const double Turbidity = FMath::Max(Rotting, Inland * FMath::Lerp(0.2, 0.3, Running));
	// Peat, as in the lakes of the heights; it gives way to the green of the marsh little by little.
	const double Brown = FMath::Lerp(0.8 * Inland, 0.3, Rotting);
	return FVector2f(float(Turbidity), float(Brown));
}

PlanetWater::FWater FPlanetShape::WaterCoefficients(FVector2f Look)
{
	const FVector3f ClearAbsorption(0.0045f, 0.0009f, 0.0006f), ClearScattering(0.00006f, 0.00016f, 0.0002f);
	const FVector3f Green(0.009f, 0.0045f, 0.012f), Brown(0.006f, 0.009f, 0.016f);
	const FVector3f GreenDust(0.002f, 0.006f, 0.002f), BrownDust(0.006f, 0.0045f, 0.002f);
	return { FMath::Lerp(ClearAbsorption, FMath::Lerp(Green, Brown, Look.Y), Look.X),
		FMath::Lerp(ClearScattering, FMath::Lerp(GreenDust, BrownDust, Look.Y), Look.X) };
}

double FPlanetShape::WaterVisibility(FVector2f Look)
{
	// The eye is most sensitive to green: what takes it decides how far one sees.
	const PlanetWater::FWater Water = WaterCoefficients(Look);
	return 0.01 / double(Water.Absorption.Y + Water.Scattering.Y);
}

const FPlanetFall* FPlanetShape::LandingFall() const
{
	const FPlanetFall* Best = nullptr;
	if (!Hydrology) return Best;
	const FVector Spawn = FindSpawnDirection();
	for (const FPlanetFall& Fall : Hydrology->Falls)
	{
		if (!Best || FVector::DistSquared(Fall.Dir, Spawn) < FVector::DistSquared(Best->Dir, Spawn)) Best = &Fall;
	}
	return Best;
}

FVector FPlanetShape::FindWaterDirection(const FString& Kind) const
{
	if (Hydrology && Hydrology->Courses.Num() > 0)
	{
		// The course of the fall one lands by.
		const FPlanetFall* Landing = LandingFall();
		const TArray<FPlanetRiverNode>& First = Hydrology->Courses[Landing ? Landing->Course : 0].Nodes;
		if (Kind == TEXT("source")) return First[0].Dir;
		if (Kind == TEXT("torrent"))
		{
			for (int32 i = Landing ? Landing->Node + 30 : First.Num() / 2; i < First.Num(); ++i)
			{
				if (First[i].Level > 100.0 && First[i].Lake == INDEX_NONE && !First[i].bFall && !First[i - 1].bFall) return First[i].Dir;
			}
			return FVector::ZeroVector;
		}
		if (Kind == TEXT("river"))
		{
			// The widest calm reach: no fall, no lake and hardly any slope for ninety metres either way.
			const FPlanetRiverNode* Best = nullptr;
			for (const FPlanetCourse& Course : Hydrology->Courses)
			{
				for (int32 i = 15; i + 15 < Course.Nodes.Num(); ++i)
				{
					const FPlanetRiverNode& Node = Course.Nodes[i];
					if (Node.Level < 150.0 || Course.Nodes[i - 15].Level - Course.Nodes[i + 15].Level > 300.0) continue;
					if ((Best && Node.HalfWidth <= Best->HalfWidth) || Course.Nodes[i - 15].Lake != INDEX_NONE || Node.Lake != INDEX_NONE || Course.Nodes[i + 15].Lake != INDEX_NONE) continue;
					Best = &Node;
				}
			}
			if (Best) return Best->Dir;
		}
		if (Kind == TEXT("widest"))
		{
			const FPlanetRiverNode* Best = nullptr;
			for (const FPlanetCourse& Course : Hydrology->Courses)
			{
				for (const FPlanetRiverNode& Node : Course.Nodes)
				{
					if (Node.Level > 100.0 && Node.Lake == INDEX_NONE && !Node.bFall && (!Best || Node.HalfWidth > Best->HalfWidth)) Best = &Node;
				}
			}
			return Best ? Best->Dir : FVector::ZeroVector;
		}
		if (Kind == TEXT("tarn"))
		{
			// The lake of some size nearest the landing site.
			const FVector Spawn = FindSpawnDirection();
			const FPlanetLake* Best = nullptr;
			for (const FPlanetLake& Lake : Hydrology->Lakes)
			{
				if (Lake.Cells.Num() < 40) continue;
				if (!Best || FVector::DistSquared(Lake.Dir, Spawn) < FVector::DistSquared(Best->Dir, Spawn)) Best = &Lake;
			}
			return Best ? Best->Dir : FVector::ZeroVector;
		}
		if (Kind == TEXT("fall") || Kind == TEXT("fall-view"))
		{
			const FPlanetFall* Fall = LandingFall();
			if (!Fall) return FVector::ZeroVector;
			const TArray<FPlanetRiverNode>& Nodes = Hydrology->Courses[Fall->Course].Nodes;
			if (Kind == TEXT("fall")) return Nodes[Fall->Node + 1].Dir;
			int32 i = Fall->Node + 1;
			while (i + 1 < Nodes.Num() && FVector::Dist(Nodes[i].Dir, Fall->Dir) * Radius < 1500.0) ++i;
			// On the bank, whichever side stands lower above the water.
			const FVector Side = FVector::CrossProduct(Nodes[i].Dir, Nodes[i].Dir - Nodes[i - 1].Dir).GetSafeNormal(FPlanetHydrology::Tiny);
			const double Aside = (Nodes[i].HalfWidth + 150.0) / Radius;
			const FVector Left = (Nodes[i].Dir + Side * Aside).GetSafeNormal(), Right = (Nodes[i].Dir - Side * Aside).GetSafeNormal();
			return Height(Left) < Height(Right) ? Left : Right;
		}
	}
	else if (Kind == TEXT("source") || Kind == TEXT("torrent") || Kind == TEXT("widest") || Kind == TEXT("tarn") || Kind.StartsWith(TEXT("fall")))
	{
		return FVector::ZeroVector;
	}
	if (IsDry()) return FVector::ZeroVector;
	FRandomStream Rng(Seed + 17);
	// "warmsea": the warmest shallow sea of the samples; "coldsea": a shallow one between 5 and 12 degrees.
	FVector Warmest = FVector::ZeroVector;
	double WarmestC = -1000.0;
	for (int32 i = 0; i < 200000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const double H = Height(Dir);
		// "shore": dry sand a few tens of centimetres above the sea, where the waves wet it.
		if (Kind == TEXT("shore"))
		{
			if (H > 15.0 && H < 60.0 && Continent(Dir) < 0.0 && River(Dir) < 0.1 && MarshMask(Dir) <= 0.0 && WaterLevel(Dir) <= 1.0) return Dir;
			continue;
		}
		if (H > -60.0) continue;
		const double Inland = Continent(Dir), Running = River(Dir), Bog = MarshMask(Dir);
		const bool bMatch = Kind == TEXT("marsh") ? Bog > 0.3
			: Bog > 0.0 ? false
			: Kind == TEXT("river") ? Inland > 0.002 && Running > 0.9
			: Kind == TEXT("lake") ? Inland > 0.1 && Running < 0.1
			: Kind == TEXT("sea") || Kind == TEXT("warmsea") || Kind == TEXT("coldsea") ? Inland < -0.015 && H > -900.0 : false;
		if (bMatch && Kind == TEXT("warmsea"))
		{
			const double C = Climate(Dir, 0.0).TemperatureC;
			if (C > WarmestC) { WarmestC = C; Warmest = Dir; }
			continue;
		}
		if (bMatch && Kind == TEXT("coldsea"))
		{
			const double C = Climate(Dir, 0.0).TemperatureC;
			if (C < 5.0 || C > 12.0) continue;
		}
		if (bMatch) return Dir;
	}
	return Warmest;
}
