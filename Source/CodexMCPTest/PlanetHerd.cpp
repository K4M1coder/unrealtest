#include "PlanetHerd.h"
#include "PlanetRandom.h"

using namespace PlanetFauna;

namespace PlanetHerd
{
	namespace
	{
		using F = EFear;
		using G = EShape;
		constexpr bool Grazes = true, Hunts = true;

		// Alone, least, usual, most; spacing feeding, on the move; feed, rest, travel; sight, flight m; fear, shape; turn deg/s, quick m/s2, young; grazes, hunts.
		const FConduct Ways[] = {
			// Those who stand their ground: heavy, slow to turn, close together.
			{ TEXT("Elephant"),        0.20f, 4, 12, 120,  1.1f, 0.72f, 0.55f, 0.10f, 0.35f, 120.f, 50.f, F::Stand,   G::File,   40.f, 1.5f, 0.28f, Grazes },
			{ TEXT("Woolly Mammoth"),  0.15f, 4, 10,  70,  1.1f, 0.72f, 0.55f, 0.10f, 0.35f, 110.f, 50.f, F::Stand,   G::File,   40.f, 1.4f, 0.25f, Grazes },
			{ TEXT("Bison"),           0.10f, 8, 60, 400,  1.4f, 0.90f, 0.50f, 0.35f, 0.15f, 110.f, 77.f, F::Stand,   G::Front,  70.f, 3.5f, 0.18f, Grazes },
			{ TEXT("Water Buffalo"),   0.08f, 6, 30, 300,  1.0f, 0.80f, 0.40f, 0.45f, 0.15f,  90.f, 45.f, F::Stand,   G::Loose,  70.f, 2.8f, 0.18f, Grazes },
			{ TEXT("Wild Yak"),        0.12f, 5, 20, 200,  1.6f, 0.95f, 0.60f, 0.25f, 0.15f, 120.f, 55.f, F::Bolt,    G::Loose,  70.f, 2.8f, 0.18f, Grazes },
			// Those who run: together, or each its own way.
			{ TEXT("Wild Horse"),      0.05f, 4, 14, 120,  1.8f, 0.95f, 0.50f, 0.15f, 0.35f, 160.f, 65.f, F::Bolt,    G::Loose, 110.f, 5.5f, 0.18f, Grazes },
			{ TEXT("Zebra"),           0.03f, 5, 30, 250,  1.3f, 0.85f, 0.55f, 0.15f, 0.30f, 150.f, 55.f, F::Bolt,    G::File,  120.f, 5.5f, 0.16f, Grazes },
			{ TEXT("Red Deer"),        0.18f, 3, 12,  80,  2.0f, 1.20f, 0.50f, 0.30f, 0.20f, 200.f, 85.f, F::Bolt,    G::Loose, 130.f, 5.5f, 0.20f, Grazes },
			{ TEXT("Reindeer"),        0.03f, 10, 80, 500, 1.3f, 0.90f, 0.45f, 0.20f, 0.35f, 160.f, 50.f, F::Bolt,    G::Front, 120.f, 4.5f, 0.20f, Grazes },
			{ TEXT("Gazelle"),         0.06f, 8, 50, 400,  2.4f, 1.60f, 0.60f, 0.20f, 0.20f, 170.f, 70.f, F::Scatter, G::Loose, 220.f, 9.0f, 0.16f, Grazes },
			{ TEXT("Mountain Ibex"),   0.18f, 3, 12,  60,  1.8f, 1.10f, 0.50f, 0.30f, 0.20f, 130.f, 45.f, F::Scatter, G::File,  220.f, 6.5f, 0.22f, Grazes },
			{ TEXT("Wild Boar"),       0.22f, 3,  8,  30,  1.0f, 0.90f, 0.55f, 0.30f, 0.15f,  60.f, 28.f, F::Scatter, G::File,  200.f, 6.0f, 0.42f, Grazes },
			{ TEXT("Marsh Capybara"),  0.05f, 4, 12,  50,  1.1f, 0.90f, 0.40f, 0.50f, 0.10f,  45.f, 14.f, F::Bolt,    G::File,  150.f, 4.5f, 0.28f, Grazes },
			// Those who keep their distance.
			{ TEXT("Camel"),           0.10f, 3, 10,  60,  2.4f, 1.10f, 0.40f, 0.20f, 0.40f, 110.f, 25.f, F::Wary,    G::File,   60.f, 2.5f, 0.15f, Grazes },
			{ TEXT("Giraffe"),         0.22f, 2,  8,  30,  2.6f, 1.60f, 0.55f, 0.15f, 0.30f, 200.f, 60.f, F::Wary,    G::Loose,  50.f, 2.2f, 0.18f, false },
			{ TEXT("Red Fox"),         0.90f, 2,  2,   4,  3.0f, 3.00f, 0.30f, 0.30f, 0.40f,  90.f, 45.f, F::Wary,    G::Loose, 260.f, 7.0f, 0.00f, false, Hunts },
			{ TEXT("Grey Wolf"),       0.10f, 3,  7,  22,  1.6f, 1.15f, 0.05f, 0.45f, 0.50f, 180.f, 60.f, F::Wary,    G::File,  160.f, 6.0f, 0.15f, false, Hunts },
			{ TEXT("Harbour Seal"),    0.12f, 4, 20, 150,  1.0f, 1.00f, 0.05f, 0.88f, 0.07f,  70.f, 22.f, F::Bolt,    G::Loose,  60.f, 1.2f, 0.18f },
			{ TEXT("Emperor Penguin"), 0.02f, 12, 90, 600, 0.75f, 0.90f, 0.15f, 0.55f, 0.30f, 60.f,  6.f, F::Wary,    G::File,  110.f, 1.0f, 0.12f },
			// Those who trust not to be seen.
			{ TEXT("Snow Hare"),       0.60f, 2,  2,   9,  7.0f, 6.00f, 0.50f, 0.42f, 0.08f,  60.f, 24.f, F::Freeze,  G::Loose, 420.f, 11.f, 0.00f, Grazes },
			{ TEXT("Tapir"),           0.80f, 2,  2,   3,  1.6f, 1.20f, 0.50f, 0.35f, 0.15f,  50.f, 30.f, F::Freeze,  G::File,  110.f, 4.0f, 0.10f, Grazes },
			{ TEXT("Fire Lizard"),     0.45f, 2,  3,  10,  5.0f, 5.00f, 0.15f, 0.65f, 0.20f,  25.f, 12.f, F::Freeze,  G::Loose, 500.f, 6.0f, 0.00f },
			{ TEXT("Desert Scorpion"), 0.95f, 2,  2,   3,  9.0f, 9.00f, 0.15f, 0.55f, 0.30f,  10.f,  2.f, F::Freeze,  G::Loose, 300.f, 1.5f, 0.00f },
			// Those who fear nobody.
			{ TEXT("Lioness"),         0.12f, 2,  6,  16,  1.0f, 1.30f, 0.03f, 0.72f, 0.25f, 140.f, 12.f, F::Bold,    G::Loose, 150.f, 6.5f, 0.25f, false, Hunts },
			{ TEXT("Tiger"),           0.94f, 2,  2,   3,  2.0f, 1.50f, 0.03f, 0.55f, 0.42f, 110.f, 12.f, F::Bold,    G::Loose, 150.f, 6.5f, 0.00f, false, Hunts },

			// In the air: from the loner to the great clouds.
			{ TEXT("Starling"),        0.00f, 60, 220, 650, 3.0f, 3.0f, 0.f, 0.f, 1.f, 80.f, 28.f, F::Bolt,    G::Loose, 260.f, 16.f, 0.f },
			{ TEXT("Weaver Finch"),    0.00f, 40, 160, 500, 3.0f, 2.8f, 0.f, 0.f, 1.f, 70.f, 24.f, F::Bolt,    G::Loose, 280.f, 16.f, 0.f },
			{ TEXT("Skylark"),         0.20f,  3,  18,  90, 7.0f, 6.0f, 0.f, 0.f, 1.f, 60.f, 22.f, F::Scatter, G::Loose, 240.f, 12.f, 0.f },
			{ TEXT("Seagull"),         0.15f,  3,  16, 120, 6.0f, 5.0f, 0.f, 0.f, 1.f, 40.f, 12.f, F::Scatter, G::Loose, 110.f,  7.f, 0.f },
			{ TEXT("Macaw"),           0.05f,  2,   7,  35, 3.2f, 3.0f, 0.f, 0.f, 1.f, 70.f, 25.f, F::Bolt,    G::Loose, 130.f,  9.f, 0.f },
			{ TEXT("Alpine Chough"),   0.05f,  4,  25, 120, 4.0f, 3.5f, 0.f, 0.f, 1.f, 40.f, 12.f, F::Scatter, G::Loose, 190.f, 10.f, 0.f },
			{ TEXT("Snow Petrel"),     0.08f,  5,  25, 200, 6.0f, 5.0f, 0.f, 0.f, 1.f, 40.f, 12.f, F::Scatter, G::Loose, 170.f,  9.f, 0.f },
			{ TEXT("Ash Swift"),       0.00f,  5,  22, 120, 9.0f, 8.0f, 0.f, 0.f, 1.f, 50.f, 15.f, F::Scatter, G::Loose, 260.f, 14.f, 0.f },
			{ TEXT("Wild Goose"),      0.04f,  3,  17,  70, 1.7f, 1.7f, 0.f, 0.f, 1.f, 90.f, 30.f, F::Bolt,    G::Vee,    55.f,  5.f, 0.f },
			{ TEXT("Flamingo"),        0.02f,  6,  26, 160, 1.7f, 1.7f, 0.f, 0.f, 1.f, 90.f, 35.f, F::Bolt,    G::Vee,    55.f,  5.f, 0.f },
			{ TEXT("Marsh Heron"),     0.60f,  2,   3,   8, 2.6f, 2.4f, 0.f, 0.f, 1.f, 70.f, 35.f, F::Bolt,    G::Vee,    60.f,  5.f, 0.f },
			{ TEXT("Forest Owl"),      0.95f,  2,   2,   2, 9.0f, 9.0f, 0.f, 0.f, 1.f, 50.f, 20.f, F::Wary,    G::Loose, 120.f,  7.f, 0.f },
			{ TEXT("Snowy Owl"),       0.95f,  2,   2,   2, 9.0f, 9.0f, 0.f, 0.f, 1.f, 60.f, 25.f, F::Wary,    G::Loose, 110.f,  7.f, 0.f },

			// In the water.
			{ TEXT("Sardine School"),  0.00f, 120, 420, 700, 1.7f, 1.5f, 0.30f, 0.f, 0.70f, 14.f, 5.f, F::Bolt,    G::Loose, 420.f, 14.f, 0.f },
			{ TEXT("Lanternfish"),     0.00f,  60, 240, 600, 2.6f, 2.4f, 0.60f, 0.f, 0.40f, 10.f, 4.f, F::Bolt,    G::Loose, 420.f,  8.f, 0.f },
			{ TEXT("Reef Fish"),       0.05f,   8,  70, 250, 3.2f, 2.6f, 0.80f, 0.f, 0.20f, 10.f, 4.f, F::Scatter, G::Loose, 520.f, 12.f, 0.f },
			{ TEXT("Atlantic Cod"),    0.05f,   8,  50, 220, 2.2f, 1.8f, 0.60f, 0.f, 0.40f, 12.f, 5.f, F::Bolt,    G::Loose, 220.f,  6.f, 0.f },
			{ TEXT("Bluefin Tuna"),    0.03f,   5,  35, 220, 1.7f, 1.5f, 0.10f, 0.f, 0.90f, 25.f, 9.f, F::Bolt,    G::Front, 130.f, 12.f, 0.f },
			{ TEXT("Dolphin"),         0.08f,   3,  12, 120, 1.6f, 1.4f, 0.25f, 0.f, 0.75f, 40.f, 2.f, F::Bold,    G::Loose, 120.f,  7.f, 0.12f },
			{ TEXT("Blue Whale"),      0.55f,   2,   2,   6, 2.0f, 1.8f, 0.30f, 0.f, 0.70f, 60.f, 8.f, F::Wary,    G::Loose,  12.f, 0.8f, 0.25f },
			{ TEXT("Manta Ray"),       0.40f,   2,   3,  14, 1.7f, 1.6f, 0.60f, 0.f, 0.40f, 20.f, 5.f, F::Wary,    G::File,   50.f, 2.5f, 0.f },
			{ TEXT("Deep Squid"),      0.20f,   2,   6,  40, 2.0f, 1.8f, 0.50f, 0.f, 0.50f, 15.f, 6.f, F::Scatter, G::Loose, 200.f,  9.f, 0.f },
			{ TEXT("Sea Turtle"),      0.90f,   2,   2,   5, 4.0f, 4.0f, 0.50f, 0.f, 0.50f, 15.f, 3.f, F::Wary,    G::Loose,  45.f, 1.5f, 0.f },
			{ TEXT("Great White Shark"),0.95f,  2,   2,   3, 4.0f, 4.0f, 0.10f, 0.f, 0.90f, 50.f, 1.f, F::Bold,    G::Loose,  80.f, 6.0f, 0.f, false, Hunts },
			{ TEXT("Anglerfish"),      0.97f,   2,   2,   2, 9.0f, 9.0f, 0.75f, 0.f, 0.25f, 6.f, 1.f, F::Wary,    G::Loose,  60.f, 1.0f, 0.f },
			{ TEXT("Giant Isopod"),    0.35f,   2,   4,  25, 3.0f, 3.0f, 0.60f, 0.25f, 0.15f, 3.f, 1.f, F::Freeze, G::Loose, 70.f, 0.5f, 0.f, Grazes },
			{ TEXT("Flatfish"),        0.50f,   2,   3,  10, 6.0f, 6.0f, 0.10f, 0.85f, 0.05f, 6.f, 2.f, F::Freeze,  G::Loose, 300.f, 4.f, 0.f },
		};

		bool OnGround(const FSpecies& S) { return S.Medium == EHabitat::Land || FCString::Strstr(S.Name, TEXT("Flatfish")) || FCString::Strstr(S.Name, TEXT("Isopod")); }
		float Hash(int32 A, int32 B) { return FRandomStream(PlanetRandom::Numbered(A, B)).FRand(); }
		FVector3f Flat(const FVector3f& V) { return FVector3f(V.X, V.Y, 0.f); }
		FVector3f Turned(const FVector3f& V, float Radians)
		{
			float Sin, Cos;
			FMath::SinCos(&Sin, &Cos, Radians);
			return FVector3f(V.X * Cos - V.Y * Sin, V.X * Sin + V.Y * Cos, V.Z);
		}
		/** Radius that a group of N takes at its usual spacing. */
		float Room(const FSpecies& S, const FConduct& C, int32 N)
		{
			const float Space = float(S.SizeCm) * C.Spacing;
			return OnGround(S) ? 0.56f * Space * FMath::Sqrt(float(N)) : 0.62f * Space * FMath::Pow(float(N), 1.f / 3.f);
		}
		bool Sentinel(const FAnimal& A) { return A.Own > 0.88f; }
	}

	bool Lives(const FSpecies& Species)
	{
		return Species.Band != EBand::Swarm && Species.Band != EBand::Orbit;
	}

	const FConduct& ConductOf(int32 Species)
	{
		static const TArray<FConduct> ByNumber = []
		{
			TArray<FConduct> Out;
			for (int32 i = 0; i < NumSpecies(); ++i)
			{
				const FSpecies& S = GetSpecies(i);
				const FConduct* Found = nullptr;
				for (const FConduct& W : Ways) if (!FCString::Strcmp(W.Name, S.Name)) Found = &W;
				if (Found) { Out.Add(*Found); continue; }
				FConduct Plain;
				Plain.Alone = S.GroupSize < 2 ? 1.f : 0.f;
				Plain.Least = Plain.Usual = Plain.Most = FMath::Max(1, S.GroupSize);
				Out.Add(Plain);
			}
			return Out;
		}();
		return ByNumber[FMath::Clamp(Species, 0, ByNumber.Num() - 1)];
	}

	bool LiesDown(const FSpecies& Species)
	{
		return Species.Medium == EHabitat::Land && Species.SizeCm >= 45.0 && !FCString::Strstr(Species.Name, TEXT("Penguin")) && !FCString::Strstr(Species.Name, TEXT("Seal"));
	}

	int32 SizeOf(int32 Species, int32 Seed)
	{
		const FConduct& C = ConductOf(Species);
		FRandomStream Rng(PlanetRandom::Numbered(Seed, 71));
		if (Rng.FRand() < C.Alone) return 1;
		// Most groups are near the usual size, a few very small or very large: even steps in proportion, not in number.
		const float T = Rng.FRand() + Rng.FRand();
		const float L = T < 1.f ? FMath::Lerp(FMath::Loge(float(C.Least)), FMath::Loge(float(C.Usual)), T) : FMath::Lerp(FMath::Loge(float(C.Usual)), FMath::Loge(float(C.Most)), T - 1.f);
		return FMath::Clamp(FMath::RoundToInt32(FMath::Exp(L)), C.Least, C.Most);
	}

	float HalfHeight(int32 Species, int32 Count)
	{
		const FSpecies& S = GetSpecies(Species);
		return OnGround(S) ? 0.f : 0.6f * Room(S, ConductOf(Species), Count);
	}

	double Territory(int32 Species, int32 Count)
	{
		const FSpecies& S = GetSpecies(Species);
		const double Way = S.Medium == EHabitat::Land ? FMath::Clamp(S.CruiseSpeedCms * 60.0, 2500.0, 16000.0) : FMath::Clamp(S.CruiseSpeedCms * 25.0, 2500.0, 15000.0);
		return Way + 1.5 * Room(S, ConductOf(Species), Count);
	}

	float Reach(int32 Species)
	{
		const FConduct& C = ConductOf(Species);
		return float(GetSpecies(Species).SizeCm) * FMath::Max(C.Spacing, C.March) * 1.9f;
	}

	void FGrid::Build(TConstArrayView<FAnimal> All, float Reach)
	{
		FVector3f High(-UE_BIG_NUMBER);
		Low = FVector3f(UE_BIG_NUMBER);
		for (const FAnimal& A : All) { Low = Low.ComponentMin(A.At); High = High.ComponentMax(A.At); }
		if (All.IsEmpty()) Low = High = FVector3f::ZeroVector;
		const FVector3f Wide = High - Low;
		// No more than about 32 cells a side: stragglers far off must not cost memory.
		Size = FMath::Max3(Reach, Wide.GetMax() / 32.f, 1.f);
		Side = FIntVector(1 + int32(Wide.X / Size), 1 + int32(Wide.Y / Size), 1 + int32(Wide.Z / Size));
		First.Init(0, Side.X * Side.Y * Side.Z + 1);
		Who.SetNumUninitialized(All.Num());
		auto Slot = [this](const FVector3f& At) { const FIntVector C = Cell(At); return C.X + Side.X * (C.Y + Side.Y * C.Z); };
		for (const FAnimal& A : All) ++First[Slot(A.At) + 1];
		for (int32 i = 1; i < First.Num(); ++i) First[i] += First[i - 1];
		TArray<int32, TInlineAllocator<1024>> Next(First);
		for (int32 i = 0; i < All.Num(); ++i) Who[Next[Slot(All[i].At)]++] = i;
	}

	void Change(FMind& Mind, EDoing To, const FVector3f& Source, double Now)
	{
		Mind.Doing = To;
		Mind.Source = Source;
		Mind.Changed = Now;
	}

	float Delay(int32 Species, EDoing To, float Distance, float Own)
	{
		const FSpecies& S = GetSpecies(Species);
		const bool bAlarm = To == EDoing::Flee || To == EDoing::Chase;
		// Measured: 13.4 m/s through starlings under attack, a turn 20 to 40 m/s; 7.45 m/s through anchovy (docs/specs/faune.md).
		if (S.Medium == EHabitat::Air) return Distance / (bAlarm ? 1340.f : 2500.f) + 0.076f * Own;
		if (!OnGround(S)) return Distance / 745.f + 0.05f * Own;
		// Not measured, chosen: heads come up one after the other, and a herd leaves over several seconds.
		if (bAlarm) return Distance / 2500.f + 0.45f * Own;
		if (To == EDoing::Watch) return Distance / 1500.f + 1.2f * Own;
		return Distance / 500.f + 5.f * Own;
	}

	namespace
	{
		/** What comes next in the day of the group. */
		void Choose(const FSpecies& S, const FConduct& C, bool bAwake, double Now, float Land, FMind& Mind)
		{
			const float Rest = bAwake ? C.Rest : 0.3f + 0.7f * C.Rest, Rest0 = C.Rest <= 0.f ? 0.f : Rest;
			// Shares of time, not of turns: a rest lasts longer than a walk.
			const float Turns[3] = { C.Feed / 70.f, Rest0 / 110.f, C.Travel / 35.f };
			float Pick = Mind.Rng.FRand() * (Turns[0] + Turns[1] + Turns[2]);
			Mind.Doing = (Pick -= Turns[0]) < 0.f ? EDoing::Feed : (Pick -= Turns[1]) < 0.f ? EDoing::Rest : EDoing::Travel;
			const float Mean = Mind.Doing == EDoing::Feed ? 70.f : Mind.Doing == EDoing::Rest ? 110.f : 35.f;
			Mind.Until = Now + Mean * Mind.Rng.FRandRange(0.6f, 1.4f);
			const float A = Mind.Rng.FRand() * 2.f * UE_PI, Q = Land * FMath::Sqrt(Mind.Rng.FRandRange(0.06f, 0.8f));
			Mind.Goal = FVector3f(Q * FMath::Cos(A), Q * FMath::Sin(A), OnGround(S) ? 0.f : Mind.Rng.FRandRange(-1.f, 1.f) * (S.Medium == EHabitat::Air ? 0.12f * Land : 0.03f * Land));
		}
	}

	void Begin(int32 Species, int32 Seed, int32 Count, double Now, FMind& Mind, TArray<FAnimal>& Out)
	{
		const FSpecies& S = GetSpecies(Species);
		const FConduct& C = ConductOf(Species);
		const float Land = float(Territory(Species, Count)), Space = float(S.SizeCm) * C.Spacing;
		Mind = FMind();
		Mind.Rng.Initialize(PlanetRandom::Numbered(Seed, 72));
		Choose(S, C, true, Now, Land, Mind);
		Mind.Until = Now + (Mind.Until - Now) * Mind.Rng.FRand();   // already at it when one arrives
		Mind.Hungry = Now + 20.0 + 100.0 * Mind.Rng.FRand();
		Mind.Temper = Mind.Rng.FRandRange(0.8f, 1.15f);
		const float A0 = Mind.Rng.FRand() * 2.f * UE_PI, Q0 = 0.3f * Land * Mind.Rng.FRand();
		const FVector3f Start(Q0 * FMath::Cos(A0), Q0 * FMath::Sin(A0), 0.f);
		const FVector3f Way = Flat(Mind.Goal - Start).GetSafeNormal(UE_SMALL_NUMBER, FVector3f::ForwardVector);
		const bool bGround = OnGround(S);
		Out.SetNum(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			FAnimal& A = Out[i];
			A = FAnimal();
			A.Rank = i;
			A.Own = Mind.Rng.FRand();
			A.Stride = A.Own;
			A.Does = Mind.Doing;
			const bool bYoung = i > 1 && Mind.Rng.FRand() < C.Young;
			A.Scale = bYoung ? Mind.Rng.FRandRange(0.5f, 0.75f) : Mind.Rng.FRandRange(0.92f, 1.08f);
			if (bGround)
			{
				const float Q = 0.56f * Space * FMath::Sqrt(float(i)), T = i * 2.399963f;
				A.At = Start + FVector3f(Q * FMath::Cos(T), Q * FMath::Sin(T), 0.f);
			}
			else
			{
				const float Z = 1.f - 2.f * FMath::Frac((i + 0.5f) * 0.7548777f), T = i * 2.399963f, H = FMath::Sqrt(FMath::Max(0.f, 1.f - Z * Z));
				A.At = Start + FVector3f(H * FMath::Cos(T), H * FMath::Sin(T), 0.6f * Z) * (0.62f * Space * FMath::Pow(float(i), 1.f / 3.f));
			}
			A.At += FVector3f(Mind.Rng.FRandRange(-1.f, 1.f), Mind.Rng.FRandRange(-1.f, 1.f), 0.f) * (i ? 0.2f * Space : 0.f);
			const bool bSettled = Mind.Doing == EDoing::Feed || Mind.Doing == EDoing::Rest;
			A.Nose = Turned(Way, bSettled && bGround ? Mind.Rng.FRandRange(-1.6f, 1.6f) : Mind.Rng.FRandRange(-0.15f, 0.15f));
			A.Speed = bGround && bSettled ? 0.f : float(S.CruiseSpeedCms);
			A.Lie = Mind.Doing == EDoing::Rest && LiesDown(S) && !Sentinel(A) ? 1.f : 0.f;
		}
	}

	static void Decide(int32 Species, const FAround& Scene, TConstArrayView<FAnimal> All, FMind& Mind)
	{
		const FSpecies& S = GetSpecies(Species);
		const FConduct& C = ConductOf(Species);
		const bool bGround = OnGround(S);
		const float Land = float(Territory(Species, All.Num()));
		FVector3f Sum = FVector3f::ZeroVector;
		for (const FAnimal& A : All) Sum += A.At;
		Mind.Middle = Sum / float(All.Num());
		float Wide = 0.f;
		for (const FAnimal& A : All) Wide += FVector3f::DistSquared(A.At, Mind.Middle);
		Mind.Extent = 1.4f * FMath::Sqrt(Wide / All.Num());
		const double Now = Scene.Now;
		const bool bRunning = Mind.Doing == EDoing::Flee;

		// What is nearest to any of them, measured in the distance it is allowed.
		const FThreat* Worst = nullptr;
		// Reindeer and fish let one nearer when they are many; for the others the studies do not agree.
		const float Crowd = S.Medium == EHabitat::Sea || FCString::Strstr(S.Name, TEXT("Reindeer")) ? FMath::Clamp(FMath::Pow(float(C.Usual) / All.Num(), 0.15f), 0.75f, 1.3f) : 1.f;
		float Near = UE_BIG_NUMBER, Allowed = 1.f;
		const int32 Skip = 1 + All.Num() / 96;
		for (const FThreat& T : Scene.Threats)
		{
			float D = UE_BIG_NUMBER;
			for (int32 i = 0; i < All.Num(); i += Skip) D = FMath::Min(D, FVector3f::DistSquared(All[i].At, T.At));
			D = FMath::Sqrt(D);
			const float Run = 100.f * C.Flight * T.Noise * (T.bHunter ? 1.4f : 1.f) * Mind.Temper * Crowd;
			if (!Worst || D / Run < Near / Allowed) { Worst = &T; Near = D; Allowed = Run; }
		}
		if (Worst)
		{
			FVector3f From = Mind.Middle - Worst->At;
			if (bGround) From = Flat(From);
			const FVector3f Off = From.GetSafeNormal(UE_SMALL_NUMBER, Mind.Away);
			const float Trigger = C.Fear == EFear::Stand ? 0.28f : C.Fear == EFear::Freeze ? 0.4f : 1.f;
			const bool bRuns = C.Fear != EFear::Bold && C.Fear != EFear::Wary;
			if (bRunning && Near < 1.7f * Allowed) Mind.Until = FMath::Max(Mind.Until, Now + 2.5);
			if (bRuns && Near < Allowed * Trigger)
			{
				// Away from it, bent towards home at the edge of their land, and never into the sea.
				FVector3f Way = Off;
				const float Out = Mind.Middle.Size() / Land;
				if (Out > 0.7f) Way = (Way - Mind.Middle.GetSafeNormal() * FMath::Max(0.f, FVector3f::DotProduct(Way, Mind.Middle.GetSafeNormal())) * FMath::Min(1.f, (Out - 0.7f) * 3.f)).GetSafeNormal(UE_SMALL_NUMBER, Off);
				for (int32 Try = 1; Try < 8 && !Scene.CanGo(Mind.Middle + Way * (Mind.Extent + 2500.f)); ++Try) Way = Turned(Off, (Try % 2 ? 0.45f : -0.45f) * ((Try + 1) / 2));
				Mind.Away = Way;
				if (!bRunning) Mind.Until = Now + Mind.Rng.FRandRange(5.f, 10.f);
				Mind.Doing = EDoing::Flee;
				Mind.bBurst = Worst->Noise > 1.3f;
				Mind.Fear = 1.f;
			}
			// Bison face it first, then walk off: at 77 m on average, and they charge at 21.
			else if (Near < Allowed && (C.Fear == EFear::Wary || (C.Fear == EFear::Stand && Mind.Doing == EDoing::Watch && Now >= Mind.Until)))
			{
				Mind.Doing = EDoing::Travel;
				Mind.Fear = 1.f;
				Mind.Until = Now + 8.0;
				Mind.Goal = Mind.Middle + Off * (Mind.Extent + 6000.f);
				if (Mind.Goal.Size() > Land) Mind.Goal = Mind.Middle + Turned(Off, FVector3f::CrossProduct(Off, Mind.Middle).Z > 0.f ? 1.4f : -1.4f) * (Mind.Extent + 6000.f);
				for (int32 Try = 1; Try < 8 && !Scene.CanGo(Mind.Goal); ++Try) Mind.Goal = Mind.Middle + Turned(Off, (Try % 2 ? 0.45f : -0.45f) * ((Try + 1) / 2)) * (Mind.Extent + 6000.f);
			}
			else if (bGround && !bRunning && !(C.Fear == EFear::Stand && Mind.Doing == EDoing::Travel && Mind.Fear > 0.5f) && Mind.Doing != EDoing::Stalk && Mind.Doing != EDoing::Chase
				&& (Near < Allowed && C.Fear != EFear::Bold || (Near < 100.f * C.Sight * FMath::Sqrt(Worst->Noise) && Now > Mind.Used)))
			{
				if (Mind.Doing != EDoing::Watch) Mind.Until = Now + (C.Fear == EFear::Stand ? Mind.Rng.FRandRange(9.f, 15.f) : Mind.Rng.FRandRange(3.f, 7.f));
				if (Near < Allowed && C.Fear != EFear::Stand) Mind.Until = FMath::Max(Mind.Until, Now + 1.5);   // too near to look away
				Mind.Doing = EDoing::Watch;
				Mind.Away = -Off;
			}
		}

		if (C.bHunts && Scene.Prey && Now > Mind.Hungry && Mind.Fear < 0.5f)
		{
			const FVector3f To = *Scene.Prey - Mind.Middle;
			if (Mind.Doing != EDoing::Chase && To.Size() < 25000.f && Scene.Prey->Size() < 2.2f * Land + 8000.f)
			{
				const bool bLeap = To.Size() < 4500.f + Mind.Extent;
				Mind.Doing = bLeap ? EDoing::Chase : EDoing::Stalk;
				Mind.Until = Now + (bLeap ? Mind.Rng.FRandRange(7.f, 12.f) : 20.f);
			}
			if (Mind.Doing == EDoing::Chase || Mind.Doing == EDoing::Stalk) Mind.Goal = *Scene.Prey;
		}

		const bool bThere = Mind.Doing == EDoing::Travel && FVector3f::Dist(Flat(Mind.Goal), Flat(Mind.Middle)) < 0.4f * Mind.Extent + 300.f + 0.5f * float(S.SizeCm);
		if (Now < Mind.Until && !bThere) return;
		if (Mind.Doing == EDoing::Flee && bGround)
		{
			// Out of breath, they look back.
			Mind.Doing = EDoing::Watch;
			Mind.Until = Now + Mind.Rng.FRandRange(3.f, 6.f);
			Mind.Away = -Mind.Away;
			Mind.Fear = 0.f;
			return;
		}
		if (Mind.Doing == EDoing::Chase)
		{
			Mind.Hungry = Now + Mind.Rng.FRandRange(90.f, 240.f);
			Mind.Doing = EDoing::Rest;
			Mind.Until = Now + 60.0;
			return;
		}
		if (Mind.Doing == EDoing::Watch) Mind.Used = Now + Mind.Rng.FRandRange(15.f, 35.f);
		Mind.Fear = 0.f;
		Choose(S, C, Scene.bAwake, Now, Land, Mind);
		for (int32 Try = 0; Try < 6 && !Scene.CanGo(Mind.Goal); ++Try) Choose(S, C, Scene.bAwake, Now, Land, Mind);
	}

	void Think(int32 Species, const FAround& Scene, TConstArrayView<FAnimal> All, FMind& Mind)
	{
		if (All.IsEmpty()) return;
		const EDoing Was = Mind.Doing;
		const FVector3f Goal = Mind.Goal, Away = Mind.Away;
		Decide(Species, Scene, All, Mind);
		if (Mind.Doing == Was) return;
		Mind.OldGoal = Goal;
		Mind.OldAway = Away;
		// An alarm starts from the one nearest to the danger, anything else from the one that leads.
		FVector3f From = All[0].At;
		if (Mind.Doing == EDoing::Flee || (Mind.Doing == EDoing::Watch && Was != EDoing::Flee))
		{
			float Best = UE_BIG_NUMBER;
			for (const FThreat& T : Scene.Threats) for (const FAnimal& A : All)
			{
				const float D = FVector3f::DistSquared(A.At, T.At) / FMath::Square(FMath::Max(0.01f, T.Noise));
				if (D < Best) { Best = D; From = A.At; }
			}
		}
		Change(Mind, Mind.Doing, From, Scene.Now);
	}

	FAnimal Move(int32 Species, const FAround& Scene, const FMind& Mind, TConstArrayView<FAnimal> All, const FGrid& Grid, int32 Index)
	{
		const FSpecies& S = GetSpecies(Species);
		const FConduct& C = ConductOf(Species);
		const FAnimal& Me = All[Index];
		FAnimal Out = Me;
		const float Dt = Scene.Dt, Size = float(S.SizeCm), Cruise = float(S.CruiseSpeedCms), Fast = float(S.FleeSpeedCms);
		const bool bGround = OnGround(S);
		// The news of what the group does reaches it in its turn.
		const bool bTold = Me.Does == Mind.Doing || Scene.Now - Mind.Changed >= Delay(Species, Mind.Doing, FVector3f::Dist(Me.At, Mind.Source), Me.Own);
		const EDoing Doing = bTold ? Mind.Doing : Me.Does;
		const FVector3f Goal = bTold ? Mind.Goal : Mind.OldGoal, Face = bTold ? Mind.Away : Mind.OldAway;
		Out.Since = Doing == Me.Does ? Me.Since + Scene.Dt : 0.f;
		Out.Does = Doing;
		const bool bMarch = Doing != EDoing::Feed && Doing != EDoing::Rest && Doing != EDoing::Watch;
		const float Space = Size * (bMarch ? C.March : C.Spacing) * (Doing == EDoing::Flee && C.Fear == EFear::Scatter ? 1.8f : 1.f);

		// Its neighbours: room to itself, the same way as they, not too far from them. Seen from the side a body is longer than wide.
		FVector3f Apart = FVector3f::ZeroVector, Same = FVector3f::ZeroVector, Near = FVector3f::ZeroVector;
		int32 Seen = 0;
		// Starlings heed the seven nearest whatever the distance, fish hardly more than the nearest, caribou all, the less the farther.
		constexpr int32 MostNear = 7;
		const int32 Heeds = bGround ? 0 : S.Medium == EHabitat::Air ? MostNear : 3;
		int32 Close[MostNear], Closes = 0;
		float CloseD[MostNear], Weight = 0.f;
		const float Ease = bGround ? 0.8f + 0.4f * FMath::Frac(Me.Own * 3.7f) : 1.f;   // some like more room than others
		float Free = UE_BIG_NUMBER;                    // the pace the one in front leaves
		FVector3f Shove = FVector3f::ZeroVector;       // out of the shoulder of another
		const FVector3f Right(-Me.Nose.Y, Me.Nose.X, 0.f);
		const float Far = Reach(Species);
		Grid.Around(Me.At, [&](int32 Other)
		{
			if (Other == Index) return true;
			const FAnimal& They = All[Other];
			const FVector3f To = They.At - Me.At;
			if (To.SizeSquared() > Far * Far) return true;
			const float Ahead = FVector3f::DotProduct(To, Me.Nose);
			// In the air it is the one ahead that is left more room: the nearest fly beside.
			const float D = FMath::Sqrt(FMath::Max(1.f, To.SizeSquared() - 0.55f * Ahead * Ahead));
			const float Own = Space * 0.5f * (Me.Scale + They.Scale) * Ease;
			if (D < Own) Apart -= To.GetSafeNormal(UE_SMALL_NUMBER, Turned(Me.Nose, Index < Other ? 1.5f : -1.5f)) * (FMath::Square(1.f - D / Own) * 4.f + 8.f * FMath::Max(0.f, 1.f - D / (0.45f * Size)));
			// Nobody runs into the back of another: it brakes to the pace of the one in front. Side by side, shoulders give way.
			const float Beside = FMath::Sqrt(FMath::Max(0.f, To.SizeSquared() - Ahead * Ahead)), Body = Size * 0.5f * (Me.Scale + They.Scale);
			if (Ahead > 0.f && Beside < 0.4f * Body && Ahead < 1.6f * Body)
				Free = FMath::Min(Free, FMath::Max(0.f, They.Speed * FVector3f::DotProduct(They.Nose, Me.Nose)) + (Ahead - 0.75f * Body) * 2.f);
			if (Beside < 0.4f * Body && FMath::Abs(Ahead) < 0.8f * Body) Shove += (Me.Nose * Ahead - To).GetSafeNormal(0.01f, Index < Other ? -Right : Right) * (0.5f * (0.4f * Body - Beside));
			if (Heeds)
			{
				const float Q = To.SizeSquared();
				if (Closes < Heeds || Q < CloseD[Closes - 1])
				{
					int32 i = Closes < Heeds ? Closes++ : Closes - 1;
					for (; i > 0 && CloseD[i - 1] > Q; --i) { Close[i] = Close[i - 1]; CloseD[i] = CloseD[i - 1]; }
					Close[i] = Other;
					CloseD[i] = Q;
				}
			}
			else
			{
				const float W = FMath::Exp(-2.5f * D / Far);
				Same += They.Nose * W;
				Near += To * W;
				Weight += W;
			}
			return ++Seen < 96;
		});
		for (int32 i = 0; i < Closes; ++i) { Same += All[Close[i]].Nose; Near += All[Close[i]].At - Me.At; }
		if (Closes) Weight = float(Closes);
		if (Weight > 0.f) { Same /= Weight; Near /= Weight * Far; }
		// Fish keep together by their pace more than by turning alike; calves stay near and do not line up; old males go their own way.
		if (Heeds == 3) { Same *= 0.6f; Near *= 1.4f; }
		if (bGround && Me.Scale < 0.8f) { Same *= 0.3f; Near *= 1.8f; }
		else if (bGround && Me.Own > 0.93f) { Same *= 0.4f; Near *= 0.4f; }

		const float Natural = FMath::Max(Size, Room(S, C, All.Num()));
		const FVector3f ToMiddle = Mind.Middle - Me.At;
		const float Lost = FMath::Clamp(ToMiddle.Size() / (1.5f * Natural + 2.f * Size) - 1.f, 0.f, 1.5f);
		const FVector3f Home = ToMiddle.GetSafeNormal() * Lost;
		const FVector3f ToGoal = (Goal - Me.At).GetSafeNormal(UE_SMALL_NUMBER, Me.Nose);

		FVector3f Want = FVector3f::ZeroVector;
		float Pace = 0.f, Graze = 0.f, Lie = 0.f;
		// A place in the file or in the vee: behind the one it follows.
		auto Follow = [&](int32 Lead, const FVector3f& Slot, float Speed)
		{
			const FVector3f To = Slot - Me.At;
			const float Behind = FVector3f::DotProduct(To, All[Lead].Nose);
			Want = All[Lead].Nose + To / FMath::Max(Space, 1.f) * 0.8f;
			Pace = FMath::Clamp(FMath::Max(All[Lead].Speed, 0.35f * Speed) + Behind * 0.45f, 0.f, 1.7f * Speed);
		};
		auto Together = [&](const FVector3f& Along0, float Speed)
		{
			// No one walks dead straight.
			const FVector3f Way = bGround ? Turned(Along0, 0.22f * FMath::Sin(float(FMath::Fmod(Scene.Now, 1000.0)) * (0.25f + 0.2f * Me.Own) + 40.f * Me.Own)) : Along0;
			Want = Way + Same * (bGround ? 0.5f : 1.1f) + Near * (bGround ? 0.3f : 0.7f) + Home * 1.2f + Apart;
			// Those behind hurry, those in front wait.
			const float Along = FVector3f::DotProduct(ToMiddle, Way) / Natural;
			if (C.Shape == EShape::Front) Want += Way * FMath::Clamp(Along, -0.7f, 0.7f);
			Pace = Speed * (0.93f + 0.14f * Me.Own) * (1.f + FMath::Clamp(0.25f * Along, -0.3f, 0.4f));
			if (Heeds == 3 && Closes) Pace *= 1.f + FMath::Clamp(0.3f * FVector3f::DotProduct(All[Close[0]].At - Me.At, Me.Nose) / Space, -0.25f, 0.25f);
		};
		switch (Doing)
		{
		case EDoing::Feed:
		{
			if (!bGround)
			{
				// Fish and birds never stop: they mill about.
				const float A = float(Scene.Now) * 0.25f + 6.2832f * Me.Own;
				Together(ToGoal * 0.35f + FVector3f(FMath::Cos(A), FMath::Sin(A), 0.3f * FMath::Sin(1.7f * A)) * 0.8f, 0.6f * Cruise);
				break;
			}
			// A few steps, then the head goes down again; each at its own times.
			const double Turn = Scene.Now / (9.0 + 14.0 * FMath::Frac(Me.Own * 7.31)) + Me.Own;
			const bool bSteps = FMath::Frac(Turn) < 0.32;
			const float A = 6.2832f * Hash(Index, int32(FMath::FloorToDouble(Turn)));
			Want = FVector3f(FMath::Cos(A), FMath::Sin(A), 0.f) * 0.7f + ToGoal * 0.5f + Same * 0.3f + Home * 2.f + Apart;
			if (bSteps || Lost > 0.3f || Apart.SizeSquared() > 0.5f) Pace = 0.6f * Cruise;
			else Want = Me.Nose;
			Graze = C.bGrazes && !bSteps ? 1.f : 0.f;
			break;
		}
		case EDoing::Rest:
			Want = Me.Nose;
			if (Me.Lie < 0.05f && (Apart.SizeSquared() > 0.6f || Lost > 0.5f)) { Want = Apart + Home * 2.f; Pace = 0.6f * Cruise; }
			else if (LiesDown(S) && !Sentinel(Me)) Lie = 1.f;
			break;
		case EDoing::Watch:
			// They look at it; those who stand their ground close up.
			Want = Face;
			if (C.Fear == EFear::Stand && (Lost > 0.1f || Apart.SizeSquared() > 0.5f)) { Want = Home * 2.f + Apart + Face * 0.5f; Pace = 0.8f * Cruise; }
			break;
		case EDoing::Travel:
		{
			const float Speed = Cruise * (Mind.Fear > 0.5f ? FMath::Min(C.Fear == EFear::Stand ? 1.4f : 2.2f, 0.7f * Fast / Cruise) : 1.f);
			if (C.Shape == EShape::File || C.Shape == EShape::Vee)
			{
				const bool bVee = C.Shape == EShape::Vee;
				const int32 Files = bVee ? 2 : 1 + (All.Num() - 1) / 14;
				if (bVee ? Index > 0 : Index >= Files)
				{
					const int32 Lead = bVee ? FMath::Max(0, Index - 2) : Index - Files;
					const FAnimal& L = All[Lead];
					const FVector3f Side(-L.Nose.Y, L.Nose.X, 0.f);
					const float Gap = Space * (bVee ? 0.8f : 1.15f);
					// Not in the very steps of the one in front.
					const float Aside = bVee ? (Index % 2 ? 0.62f : -0.62f) * Space : 0.25f * Size * (Me.Own - 0.5f);
					Follow(Lead, L.At - L.Nose * Gap + Side * Aside, Speed);
					Want += Apart * (bVee ? 0.3f : 0.8f);
					break;
				}
				if (!bVee && Files > 1)
				{
					// The heads of the files walk side by side.
					const FVector3f Side(-ToGoal.Y, ToGoal.X, 0.f);
					Want = ToGoal + Side * FMath::Clamp(FVector3f::DotProduct(All[0].At + Side * (((Index + 1) / 2) * (Index % 2 ? 1.f : -1.f) * 1.6f * Size) - Me.At, Side) / Size, -1.f, 1.f) * (Index ? 0.5f : 0.f) + Apart * 0.5f;
					Pace = Speed * (1.f + (Index ? FMath::Clamp(FVector3f::DotProduct(All[0].At - Me.At, ToGoal) / (4.f * Size), -0.4f, 0.5f) : 0.f));
					break;
				}
				// The one who leads waits for a tail that falls too far back.
				Want = ToGoal;
				Pace = Speed * (1.f - 0.45f * FMath::Clamp(FVector3f::DistSquared(Me.At, Mind.Middle) / FMath::Square(FMath::Max(1.f, 1.2f * All.Num() / Files * Space)) - 0.6f, 0.f, 1.f));
				break;
			}
			Together(ToGoal, Speed);
			break;
		}
		case EDoing::Flee:
		{
			FVector3f Way = Face;
			// Flash expansion: from something fast, a flock or a school first bursts open.
			if (!bGround && Mind.bBurst && Out.Since < 0.9f) Way = (Way + (Me.At - Mind.Source).GetSafeNormal() * 1.4f).GetSafeNormal(UE_SMALL_NUMBER, Way);
			if (C.Fear == EFear::Scatter) Way = Turned(Way, (Me.Own - 0.5f) * 1.9f);
			// A hare doubles back and forth.
			if (C.Fear == EFear::Freeze) Way = Turned(Way, 0.9f * FMath::Sin(float(Scene.Now) * 2.3f + 6.2832f * Me.Own));
			const FVector3f Kept = Same;
			if (C.Fear == EFear::Scatter) Same = FVector3f::ZeroVector;
			Together(Way, Fast * (Me.Scale < 0.8f ? 0.9f : 1.f));
			Same = Kept;
			break;
		}
		case EDoing::Stalk:
		case EDoing::Chase:
			// Two rules are enough for a pack to surround: up to a safe distance of the prey, then away from one another.
			if (const float D = FVector3f::Dist(Goal, Me.At); Doing == EDoing::Chase && All.Num() > 1 && All.Num() < 40 && D < 1800.f)
			{
				FVector3f Others = FVector3f::ZeroVector;
				for (int32 i = 0; i < All.Num(); ++i) if (i != Index) { const FVector3f Off = Me.At - All[i].At; Others += Off * (300.f / FMath::Max(100.f, Off.SizeSquared())); }
				Want = ToGoal * FMath::Clamp((D - 900.f) / 400.f, -1.f, 1.f) + Others.GetClampedToMaxSize(1.f) + Apart * 0.5f;
				Pace = 0.5f * Fast;
				break;
			}
			// They come on in a fan.
			Together(Turned(ToGoal, (Me.Own - 0.5f) * (Doing == EDoing::Stalk ? 1.1f : 0.5f)), Doing == EDoing::Stalk ? 0.75f * Cruise : Fast);
			break;
		}

		// Nobody lets themselves be walked through: whoever is there is gone round, whatever the group is doing.
		for (const FThreat& T : Scene.Threats)
		{
			if (T.bHunter && C.bHunts) continue;
			FVector3f Off = Me.At - T.At;
			if (bGround) Off.Z = 0.f;
			const float D = FMath::Max(1.f, Off.Size());
			const float Keep = (T.Room + 0.55f * Size) * (bGround ? 1.f : FMath::Max(1.5f, 0.6f * T.Noise + 6.f * FMath::Min(1.f, 60.f / Size)));
			if (D > 2.f * Keep) continue;
			const float Push = 1.f - D / (2.f * Keep);
			Off /= D;
			// Round it rather than straight back.
			const FVector3f Side = FVector3f(-Off.Y, Off.X, 0.f) * (FVector3f::DotProduct(FVector3f(-Off.Y, Off.X, 0.f), Me.Nose) >= 0.f ? 1.f : -1.f);
			Want = Want.GetSafeNormal() * (1.f - Push) + (Off + Side * 0.4f) * (5.f * Push);
			if (D < 1.3f * Keep || !bGround) { Pace = FMath::Max(Pace, bGround ? FMath::Min(Fast, 1.6f * Cruise) : FMath::Lerp(Cruise, Fast, FMath::Min(1.f, 2.f * Push))); Lie = Graze = 0.f; }
		}
		// Their land has an edge, soft.
		const float Land = float(Territory(Species, All.Num())), Off = Me.At.Size() / Land;
		if (Off > 1.f && Doing != EDoing::Chase) Want -= Me.At / (Land * Off) * FMath::Min(4.f, 5.f * (Off - 1.f));
		if (bGround) Want.Z = 0.f;
		else
		{
			// Those of the water or the air stay in their layer.
			const float Layer = S.Medium == EHabitat::Air ? 0.2f * Land : 0.8f * Natural + Size;
			Want = Want.GetSafeNormal(UE_SMALL_NUMBER, Me.Nose);
			Want.Z -= FMath::Clamp(Me.At.Z / Layer, -1.5f, 1.5f) * 0.4f;
			Want.Z = FMath::Clamp(Want.Z, -0.55f, 0.55f);
		}

		// Up first, then away. Sentinels were never down.
		const bool bAlarm = Doing == EDoing::Flee || Doing == EDoing::Chase;
		Out.Lie = FMath::Clamp(Me.Lie + (Lie > Me.Lie ? 0.3f * (0.4f + Me.Own) : bAlarm ? -1.6f : -0.5f) * Dt, 0.f, Lie > Me.Lie ? Lie : 1.f);
		Out.Graze = FMath::FInterpConstantTo(Me.Graze, Graze, Dt, bAlarm ? 3.f : 0.9f);
		if (Out.Lie > 0.15f) { Pace = 0.f; Want = Me.Nose; }

		// It turns as fast as its weight allows, slower at a gallop, and slows down to turn sharply.
		const FVector3f Way = Want.GetSafeNormal(UE_SMALL_NUMBER, Me.Nose);
		const float Angle = FMath::Acos(FMath::Clamp(FVector3f::DotProduct(Me.Nose, Way), -1.f, 1.f));
		const float Most = FMath::DegreesToRadians(C.Turn) * Dt / (bGround ? 1.f + Me.Speed / 900.f : 1.f) * (Doing == EDoing::Watch ? 0.35f + 0.6f * Me.Own : Pace <= 0.f ? 0.5f : 1.f);
		float Lean = 0.f;
		if (Angle > 1.e-4f)
		{
			const float Share = FMath::Min(1.f, Most / Angle);
			FVector3f Axis = FVector3f::CrossProduct(Me.Nose, Way);
			if (bGround || Axis.SizeSquared() < 1.e-6f) Axis = FVector3f(0.f, 0.f, Axis.Z < 0.f ? -1.f : 1.f);
			Out.Nose = FQuat4f(Axis.GetSafeNormal(), Angle * Share).RotateVector(Me.Nose);
			if (bGround) Out.Nose.Z = 0.f;
			Out.Nose = Out.Nose.GetSafeNormal(UE_SMALL_NUMBER, Me.Nose);
			// A bird turns by leaning: the tighter and the faster, the more.
			if (S.Medium == EHabitat::Air && Dt > 0.f) Lean = FMath::Clamp(FMath::Atan(Me.Speed * (Me.Nose.X * Out.Nose.Y - Me.Nose.Y * Out.Nose.X) / Dt / 981.f), -1.2f, 1.2f);
		}
		// The wave one sees cross a flock or a school is each of them rolling aside and back.
		if (!bGround && Doing == EDoing::Flee && Out.Since < 0.6f) Lean += (Index % 2 ? 0.9f : -0.9f) * FMath::Sin(UE_PI * Out.Since / 0.6f);
		Out.Bank = FMath::FInterpTo(Me.Bank, Lean, Dt, 7.f);
		const float Sharp = bGround ? FMath::Clamp(1.15f - Angle / 1.7f, 0.2f, 1.f) : FMath::Clamp(1.1f - Angle / 4.f, 0.6f, 1.f);
		const float Gain = 100.f * C.Quick * Dt;
		Pace = FMath::Min(Pace, 1.4f * Fast);   // whoever catches up has its limits too
		// What flies or swims does not stop in mid-air, it only gives a little.
		Pace = FMath::Min(Pace, FMath::Max(Free, (bGround ? 0.35f : 0.6f) * Pace));   // nor does a herd stand still, each waiting for the other
		Out.Speed = FMath::Clamp(Pace * Sharp, Me.Speed - 1.5f * Gain, Me.Speed + Gain);
		Out.At += Out.Nose * (Out.Speed * Dt);
		// Too little of a side step to be seen as one.
		if (bGround) Shove.Z = 0.f;
		Out.At += Shove.GetClampedToMaxSize(0.055f * Out.Speed * Dt);

		// The feet go with the ground: a stride is longer at a gallop. Turning on the spot also takes steps.
		if (BodyPlanOf(S) == EBodyPlan::Flier) Out.Beat = float(WingRate(S)) * (Doing == EDoing::Flee ? 1.35f : 1.f);
		else
		{
			const float Long = 0.7f * Size * Me.Scale * (1.f + 0.9f * FMath::SmoothStep(Cruise, FMath::Max(Cruise + 1.f, Fast), Out.Speed));
			Out.Beat = FMath::Max(Out.Speed / Long, bGround && Pace <= 0.f ? 0.6f * FMath::Min(1.f, Angle * 1.5f) * (Out.Lie > 0.f ? 0.f : 1.f) : 0.f);
		}
		Out.Stride += Out.Beat * Dt;
		return Out;
	}
}
