#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetStorm.generated.h"

/** Gusts, lightning and thunder: pure rules, shown by UPlanetStorm. Lengths in cm, times in seconds. */
namespace PlanetStorm
{
	/** 0..1: a gust comes on within a second or two, holds a few seconds and dies slowly; never at a beat one could guess. */
	UNREALMCPTEST_API double Gust(double Time);
	/** The wind of the air near the ground, cm/s. Storm 0..1. The swell keeps to PlanetWaves::Wind, which the ocean shader shares. */
	UNREALMCPTEST_API FVector Wind(double Time, double Storm);

	/** How far that wind bends the plants, 1 for the breeze of 1.3 m/s: a gale lays them over, it does not lay them flat. */
	UNREALMCPTEST_API double Bend(double Speed);

	/** Never more than three flashes in any second, whatever flashes (R150): what is dangerous to photosensitive people starts above. */
	struct UNREALMCPTEST_API FLimiter
	{
		static constexpr int32 Most = 3;
		/** How many of the Wanted flashes, spread over Lasting seconds from Now on, may be shown. */
		int32 Grant(double Now, int32 Wanted, double Lasting);
	private:
		TArray<double> Ends;
	};

	/** One flash of the storm. */
	struct FFlash
	{
		double At = 0.0;                   // when
		FVector2D Off = FVector2D::ZeroVector;   // from the viewer along the ground, cm
		bool bGround = false;              // strikes the ground, or stays in the cloud
		int32 Strokes = 1;                 // the same channel lights up again
		int32 Seed = 0;
	};
	constexpr double StrokeGap = 0.13;

	/** When the next flash comes and where: some forty seconds apart in a passing storm, six in the thick of it. */
	struct UNREALMCPTEST_API FClock
	{
		explicit FClock(int32 Seed = 1) : Rng(Seed) {}
		bool Step(double Now, double Storm, FFlash& Out);
	private:
		FRandomStream Rng;
		double Next = -1.0;
	};

	/** Brightness of a flash Since seconds after it began, 0..1. */
	UNREALMCPTEST_API double Light(double Since, int32 Strokes);
	/** Seconds until the thunder of a strike at that distance is heard. */
	inline double ThunderAfter(double DistanceCm) { return DistanceCm / 34300.0; }
	/** 1 right there, 0 out of earshot (some 12 km). */
	UNREALMCPTEST_API double Nearness(double DistanceCm);

	struct FSegment { FVector A, B; float Width = 1.f; };
	/** The channel from the cloud to the ground with its side branches; Width 1 on the trunk. */
	UNREALMCPTEST_API void Bolt(int32 Seed, const FVector& From, const FVector& To, TArray<FSegment>& Out);
}

/** Shows the storm around the player: the channel, the glow of the cloud, the light on the land, what the strike does where it falls. */
UCLASS()
class UNREALMCPTEST_API UPlanetStorm : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Storm 0..1; Open: 1 outside, 0 in the depths of a cave; Day: light of the sun now, 0..1. */
	void Show(class AProceduralPlanet& Planet, const FVector& Eye, float Storm, float Open, float Day);

	/** A strike some metres ahead of the way one looks, on a tree if there is one. For pictures and tests. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void Strike(float Metres);
	/** Flashes, strikes to the ground, trees struck. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FIntVector GetCounts() const { return FIntVector(Flashes, Strikes, Trees); }

	/** Thunder to be heard: after how long, and how near. Taken by whoever makes the sound. */
	struct FThunder { double After = 0.0; float Near = 0.f; };
	TArray<FThunder> Thunder;

private:
	void Flash(class AProceduralPlanet& Planet, const FVector& Eye, const PlanetStorm::FFlash& F);

	PlanetStorm::FClock Clock = PlanetStorm::FClock(7919);
	PlanetStorm::FLimiter Limiter;
	double Began = -10.0, Puff = -10.0;
	int32 Strokes = 0;
	float Near = 0.f;
	int32 Flashes = 0, Strikes = 0, Trees = 0;
	float Ask = 0.f;

	UPROPERTY()
	TObjectPtr<class UProceduralMeshComponent> Channel;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> ChannelSkin;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> GlowSkin;
	UPROPERTY()
	TObjectPtr<class UDirectionalLightComponent> Lamp;
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> Smoke;
};
