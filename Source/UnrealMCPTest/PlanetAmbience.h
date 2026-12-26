#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "PlanetHair.h"
#include "PlanetShape.h"
#include "PlanetAmbience.generated.h"

/** Ambient sound of the planet, synthesised from noise: wind, surf and the underwater rumble. */
namespace PlanetAmbience
{
	struct FSurroundings
	{
		PlanetHair::EMedium Medium = PlanetHair::EMedium::Air;
		float WindSpeed = 0.f;      // cm/s
		float ListenerSpeed = 0.f;  // cm/s
		float Altitude = 0.f;       // above the sea, cm
		float GroundHeight = 0.f;   // of the ground below, above the sea, cm (negative over water)
		EPlanetBiome Biome = EPlanetBiome::Rock;
		float Outside = 1.f;        // 0 in the depths of a cave: nothing of the outside is heard
		float Damp = 0.f;           // of the cave (PlanetUnderground)
		float Stream = 0.f;         // of an underground stream or fall, 0..1 by its distance
	};

	/** Loudness of each layer, 0..1; Brightness opens the wind's filter. */
	struct FLevels
	{
		float Wind = 0.f;
		float Surf = 0.f;
		float Deep = 0.f;
		float Brightness = 0.f;
		float Birds = 0.f;
		float Insects = 0.f;
		float Drips = 0.f;
		float Stream = 0.f;
	};

	UNREALMCPTEST_API FLevels Levels(const FSurroundings& Around);

	/** Mono generator; Target may change at any time, the output glides towards it. */
	struct UNREALMCPTEST_API FDsp
	{
		float SampleRate = 48000.f;
		FLevels Target;

		void Generate(float* Out, int32 Samples);
		/** Thunder After seconds from now. Near 1 right there, 0 out of earshot; Kept: what walls or water let through. */
		void Clap(float After, float Near, float Kept = 1.f);

	private:
		FLevels Current;
		double Time = 0.0;
		uint32 Seed = 0x1234567u;
		float State[4][2] = {};

		// The bird now singing: notes left, samples into the note, its length and sweep.
		int32 NotesLeft = 0, NoteAt = 0, NoteLength = 0, Rest = 0;
		float From = 3000.f, To = 4000.f, Phase = 0.f;

		float Random();
		float Layer(int32 Index, float Cutoff);
		// The drops of a cave: time since the last one, until the next, its pitch and loudness.
		float DropAt = 10.f, DropRest = 1.f, DropPitch = 1200.f, DropLoud = 0.f;

		struct FClap { float Wait = -1.f, Age = 0.f, Near = 0.f, Kept = 1.f, Roll = 0.f, Swell = 0.f, Low[2] = {}, Crack = 0.f; };
		FClap Claps[5];
		float Rumble(FClap& C);

		float Bird();
		float Drip(float Often);
		float Cricket();
	};
}

UCLASS()
class UNREALMCPTEST_API UPlanetAmbience : public USynthComponent
{
	GENERATED_BODY()

public:
	void SetLevels(const PlanetAmbience::FLevels& Levels);
	void Clap(float After, float Near, float Kept);

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	PlanetAmbience::FDsp Dsp;  // touched by the audio thread only
};
