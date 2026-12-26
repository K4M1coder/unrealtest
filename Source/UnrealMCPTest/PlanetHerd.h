#pragma once

#include "CoreMinimal.h"
#include "PlanetFauna.h"

/**
 * How animals live together, species by species: the size of their groups, what they do of their day, how they stand to one another, what frightens
 * them and how they answer. Pure rules over plain data, no engine object: PlanetHerdMass runs them on the engine's crowd tool (Mass), the tests on arrays.
 * All in the group's own frame: X and Y along the ground from its home, Z above the height it is carried at, cm.
 */
namespace PlanetHerd
{
	/** What a group does when something comes too near. */
	enum class EFear : uint8
	{
		Bolt,      // all together, the same way
		Scatter,   // each its own way
		Stand,     // faces it, shoulder to shoulder, and runs only at the last moment
		Freeze,    // does not move, then bursts away from under one's feet
		Wary,      // walks off early and keeps its distance
		Bold,      // looks, and only steps aside
	};

	/** The shape of a group on the move. */
	enum class EShape : uint8 { Loose, File, Front, Vee };

	enum class EDoing : uint8 { Feed, Rest, Travel, Watch, Flee, Stalk, Chase };

	/** The ways of one species. Distances in metres, lengths in bodies. */
	struct FConduct
	{
		const TCHAR* Name = TEXT("");
		float Alone = 0.1f;                       // share of the groups that are a single animal
		int32 Least = 2, Usual = 8, Most = 40;    // size of the others
		float Spacing = 1.8f, March = 1.0f;       // bodies between neighbours: feeding, travelling
		float Feed = 0.5f, Rest = 0.25f, Travel = 0.25f;   // shares of the day
		float Sight = 100.f, Flight = 40.f;       // sees a walker, runs from one, m
		EFear Fear = EFear::Bolt;
		EShape Shape = EShape::Loose;
		float Turn = 120.f;                       // most it turns, degrees/s
		float Quick = 4.f;                        // how fast it gathers speed, m/s2
		float Young = 0.15f;                      // share of young ones
		bool bGrazes = false;                     // feeds with its head to the ground
		bool bHunts = false;
	};

	/** Whether the group is moved by these rules; clouds of insects and birds in a thermal keep to PlanetFauna::MemberOffset. */
	UNREALMCPTEST_API bool Lives(const PlanetFauna::FSpecies& Species);
	UNREALMCPTEST_API const FConduct& ConductOf(int32 Species);
	/** Whether the species lies down to rest: not birds in flight nor fish. */
	UNREALMCPTEST_API bool LiesDown(const PlanetFauna::FSpecies& Species);
	/** How many animals this group has: one, a few, or hundreds, always the same for a seed. */
	UNREALMCPTEST_API int32 SizeOf(int32 Species, int32 Seed);
	/** Half of the height a group takes above and under its middle; 0 for those of the ground. */
	UNREALMCPTEST_API float HalfHeight(int32 Species, int32 Count);
	/** How far from home a group of that size goes, cm. */
	UNREALMCPTEST_API double Territory(int32 Species, int32 Count);

	/** One animal. */
	struct FAnimal
	{
		FVector3f At = FVector3f::ZeroVector;
		FVector3f Nose = FVector3f::ForwardVector;   // unit; it only ever moves that way, so its feet do not slide
		float Speed = 0.f;                           // cm/s
		float Stride = 0.f;                          // cycles of the limbs since the start
		float Beat = 0.f;                            // cycles a second now
		float Graze = 0.f, Lie = 0.f;                // 0..1: head down, lying
		float Own = 0.f;                             // 0..1, its own temper
		float Scale = 1.f;                           // 1 an adult
		int32 Rank = 0;                              // place in a file; 0 leads
		EDoing Does = EDoing::Feed;                  // what it is at itself: news takes time to cross a group
		float Since = 100.f;                         // for how long, s
		float Bank = 0.f;                            // radians it leans, towards the left of its nose when positive
	};

	/** Something to be wary of, in the group's frame. */
	struct FThreat
	{
		FVector3f At = FVector3f::ZeroVector;
		float Noise = 1.f;     // 0.4 someone who crouches, 1 who walks, 1.6 who runs, 2.5 an engine
		float Room = 150.f;    // nobody comes nearer than that, cm
		bool bHunter = false;
	};

	/** What a group has in mind. */
	struct FMind
	{
		EDoing Doing = EDoing::Feed;
		double Until = 0.0;
		FVector3f Goal = FVector3f::ZeroVector;
		FVector3f Middle = FVector3f::ZeroVector;
		FVector3f Away = FVector3f::ForwardVector;   // the way it runs, or where what it looks at stands
		float Extent = 0.f;                          // how far from the middle most of them are
		float Fear = 0.f;                            // 0..1
		double Hungry = 0.0;                         // when a hunter will look for prey again
		double Used = 0.0;                           // until then it no longer minds someone far off
		double Changed = -1.0e9;                     // when it last changed its mind
		FVector3f Source = FVector3f::ZeroVector;    // the one that began
		FVector3f OldGoal = FVector3f::ZeroVector, OldAway = FVector3f::ForwardVector;   // for those the news has not reached
		float Temper = 1.f;                          // some groups let one nearer than others
		bool bBurst = false;                         // what comes, comes fast
		FRandomStream Rng;
	};

	struct FAround
	{
		double Now = 0.0;
		float Dt = 0.f;
		bool bAwake = true;                               // its hours of the day
		TConstArrayView<FThreat> Threats;
		TOptional<FVector3f> Prey;                        // for a hunter: the nearest group it eats
		TFunctionRef<bool(const FVector3f&)> CanGo;       // dry land for a deer, deep water for a whale
	};

	/** Neighbours found by place: animals in cells, each looks only at the cells around it. */
	struct FGrid
	{
		UNREALMCPTEST_API void Build(TConstArrayView<FAnimal> All, float Reach);
		template <typename TVisit> void Around(const FVector3f& At, TVisit&& Visit) const
		{
			const FIntVector C = Cell(At);
			for (int32 Z = FMath::Max(0, C.Z - 1); Z <= FMath::Min(Side.Z - 1, C.Z + 1); ++Z)
			for (int32 Y = FMath::Max(0, C.Y - 1); Y <= FMath::Min(Side.Y - 1, C.Y + 1); ++Y)
			for (int32 X = FMath::Max(0, C.X - 1); X <= FMath::Min(Side.X - 1, C.X + 1); ++X)
			{
				const int32 Slot = X + Side.X * (Y + Side.Y * Z);
				for (int32 i = First[Slot]; i < First[Slot + 1]; ++i) if (!Visit(Who[i])) return;
			}
		}
	private:
		FIntVector Cell(const FVector3f& At) const
		{
			const FVector3f L = (At - Low) / Size;
			return FIntVector(FMath::Clamp(int32(L.X), 0, Side.X - 1), FMath::Clamp(int32(L.Y), 0, Side.Y - 1), FMath::Clamp(int32(L.Z), 0, Side.Z - 1));
		}
		TArray<int32> First, Who;
		FVector3f Low = FVector3f::ZeroVector;
		FIntVector Side = FIntVector(1);
		float Size = 1.f;
	};

	/** The group as it first shows: spread over the ground at its usual spacing, busy with something of its day. */
	UNREALMCPTEST_API void Begin(int32 Species, int32 Seed, int32 Count, double Now, FMind& Mind, TArray<FAnimal>& Out);
	/** The group takes up something else; the news starts from Source and crosses it at the pace known for its kind. */
	UNREALMCPTEST_API void Change(FMind& Mind, EDoing To, const FVector3f& Source, double Now);
	/** How long until an animal so far from the one that began does the same, s. */
	UNREALMCPTEST_API float Delay(int32 Species, EDoing To, float Distance, float Own);
	/** What the group decides, from where its animals are (All) and what is around. */
	UNREALMCPTEST_API void Think(int32 Species, const FAround& Scene, TConstArrayView<FAnimal> All, FMind& Mind);
	/** One step of one animal, from its neighbours as they were (All). Threads may run it side by side. */
	UNREALMCPTEST_API FAnimal Move(int32 Species, const FAround& Scene, const FMind& Mind, TConstArrayView<FAnimal> All, const FGrid& Grid, int32 Index);
	/** How far neighbours count, cm. */
	UNREALMCPTEST_API float Reach(int32 Species);
}
