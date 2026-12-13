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
	};

	CODEXMCPTEST_API FLevels Levels(const FSurroundings& Around);

	/** Mono generator; Target may change at any time, the output glides towards it. */
	struct CODEXMCPTEST_API FDsp
	{
		float SampleRate = 48000.f;
		FLevels Target;

		void Generate(float* Out, int32 Samples);

	private:
		FLevels Current;
		double Time = 0.0;
		uint32 Seed = 0x1234567u;
		float State[3][2] = {};

		// The bird now singing: notes left, samples into the note, its length and sweep.
		int32 NotesLeft = 0, NoteAt = 0, NoteLength = 0, Rest = 0;
		float From = 3000.f, To = 4000.f, Phase = 0.f;

		float Random();
		float Layer(int32 Index, float Cutoff);
		float Bird();
		float Cricket();
	};
}

UCLASS()
class CODEXMCPTEST_API UPlanetAmbience : public USynthComponent
{
	GENERATED_BODY()

public:
	void SetLevels(const PlanetAmbience::FLevels& Levels);

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	PlanetAmbience::FDsp Dsp;  // touched by the audio thread only
};
