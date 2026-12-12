#include "PlanetAmbience.h"

namespace PlanetAmbience
{
	FLevels Levels(const FSurroundings& Around)
	{
		using PlanetHair::EMedium;
		FLevels Out;
		if (Around.Medium == EMedium::Vacuum) return Out;
		if (Around.Medium == EMedium::Water)
		{
			Out.Deep = 0.5f;
			return Out;
		}

		// The air thins between 200 m and 600 m: silence in orbit.
		const float Air = 1.f - FMath::Clamp((Around.Altitude - 20000.f) / 40000.f, 0.f, 1.f);
		const float Rush = FMath::Clamp((Around.ListenerSpeed - 400.f) / 3000.f, 0.f, 1.f);
		// Surf over the water and on the shore, gone 5 m up the beach or 30 m above the waves.
		const float Coast = 1.f - FMath::Clamp(Around.GroundHeight / 500.f, 0.f, 1.f);
		const float Near = 1.f - FMath::Clamp(Around.Altitude / 3000.f, 0.f, 1.f);

		Out.Wind = Air * FMath::Min(0.6f, 0.06f + 0.1f * Around.WindSpeed / 130.f + 0.4f * Rush);
		Out.Surf = 0.4f * Coast * Near;
		Out.Brightness = FMath::Clamp(Around.WindSpeed / 400.f + Rush, 0.f, 1.f);
		if (Around.Medium == EMedium::Cabin)
		{
			Out.Wind *= 0.4f;
			Out.Surf *= 0.3f;
			Out.Brightness *= 0.3f;
		}
		return Out;
	}

	float FDsp::Layer(int32 Index, float Cutoff)
	{
		Seed ^= Seed << 13;
		Seed ^= Seed >> 17;
		Seed ^= Seed << 5;
		const float Noise = float(Seed) / float(MAX_uint32) * 2.f - 1.f;

		// Two one-pole low passes, rescaled so the cutoff changes the colour and not the loudness.
		const float A = FMath::Exp(-2.f * PI * Cutoff / SampleRate);
		State[Index][0] = Noise + A * (State[Index][0] - Noise);
		State[Index][1] = State[Index][0] + A * (State[Index][1] - State[Index][0]);
		return State[Index][1] * FMath::Sqrt(FMath::Cube(1.f + A) / ((1.f - A) * (1.f + A * A)));
	}

	void FDsp::Generate(float* Out, int32 Samples)
	{
		const float Glide = 1.f - FMath::Exp(-1.f / (0.2f * SampleRate));
		for (int32 i = 0; i < Samples; ++i)
		{
			Current.Wind += (Target.Wind - Current.Wind) * Glide;
			Current.Surf += (Target.Surf - Current.Surf) * Glide;
			Current.Deep += (Target.Deep - Current.Deep) * Glide;
			Current.Brightness += (Target.Brightness - Current.Brightness) * Glide;

			// Breakers come in two overlapping rhythms of 7 and 11 seconds.
			const float Swell = 0.5f + 0.25f * float(FMath::Sin(Time * 2.0 * PI / 7.0) + FMath::Sin(Time * 2.0 * PI / 11.0));
			Time += 1.0 / SampleRate;

			const float Mix = Current.Wind * Layer(0, 250.f + 900.f * Current.Brightness)
				+ Current.Surf * (0.2f + 1.3f * Swell * Swell) * Layer(1, 500.f + 1200.f * Swell)
				+ Current.Deep * Layer(2, 110.f);
			Out[i] = FMath::Tanh(0.5f * Mix);
		}
	}
}

void UPlanetAmbience::SetLevels(const PlanetAmbience::FLevels& Levels)
{
	SynthCommand([this, Levels]() { Dsp.Target = Levels; });
}

bool UPlanetAmbience::Init(int32& SampleRate)
{
	NumChannels = 1;
	Dsp.SampleRate = float(SampleRate);
	return true;
}

int32 UPlanetAmbience::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	Dsp.Generate(OutAudio, NumSamples);
	return NumSamples;
}
