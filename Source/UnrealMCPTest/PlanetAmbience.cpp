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

		Out.Wind = Air * FMath::Min(0.6f + 0.3f * FMath::SmoothStep(800.f, 2200.f, Around.WindSpeed), 0.06f + 0.1f * Around.WindSpeed / 130.f + 0.4f * Rush);
		Out.Surf = 0.4f * Coast * Near;
		Out.Brightness = FMath::Clamp(Around.WindSpeed / 400.f + Rush, 0.f, 1.f);
		// Life by biome, within earshot of the ground; birds hush when the wind picks up.
		const float Ground = Air * (1.f - FMath::Clamp((Around.Altitude - FMath::Max(0.f, Around.GroundHeight)) / 4000.f, 0.f, 1.f));
		const float Calm = 1.f - FMath::Clamp((Around.WindSpeed - 200.f) / 300.f, 0.f, 1.f);
		switch (Around.Biome)
		{
		case EPlanetBiome::Forest: Out.Birds = 0.5f * Ground * Calm; break;
		case EPlanetBiome::Grassland: Out.Birds = 0.2f * Ground * Calm; Out.Insects = 0.3f * Ground; break;
		case EPlanetBiome::Desert: Out.Insects = 0.25f * Ground; break;
		case EPlanetBiome::TropicalForest: Out.Birds = 0.8f * Ground * Calm; Out.Insects = 0.5f * Ground; break;
		case EPlanetBiome::MountainForest: Out.Birds = 0.35f * Ground * Calm; break;
		case EPlanetBiome::Marsh: Out.Birds = 0.25f * Ground * Calm; Out.Insects = 0.7f * Ground; break;
		case EPlanetBiome::Savanna: Out.Birds = 0.15f * Ground * Calm; Out.Insects = 0.45f * Ground; break;
		case EPlanetBiome::HighPlains: Out.Birds = 0.1f * Ground * Calm; Out.Insects = 0.1f * Ground; break;
		default: break;
		}
		// Under the rock the outside fades with the way in; only the drops are left.
		Out.Wind *= Around.Outside;
		Out.Surf *= Around.Outside;
		Out.Birds *= Around.Outside;
		Out.Insects *= Around.Outside;
		Out.Drips = Air * (1.f - Around.Outside) * FMath::Clamp((Around.Damp - 0.12f) * 1.3f, 0.f, 1.f);
		Out.Stream = Air * Around.Stream;
		if (Around.Medium == EMedium::Cabin)
		{
			Out.Birds *= 0.2f;
			Out.Insects *= 0.1f;
			Out.Wind *= 0.4f;
			Out.Surf *= 0.3f;
			Out.Brightness *= 0.3f;
		}
		return Out;
	}

	float FDsp::Random()
	{
		Seed ^= Seed << 13;
		Seed ^= Seed >> 17;
		Seed ^= Seed << 5;
		return float(Seed) / float(MAX_uint32);
	}

	float FDsp::Bird()
	{
		if (NoteAt >= NoteLength)
		{
			if (Rest > 0)
			{
				--Rest;
				return 0.f;
			}
			if (NotesLeft <= 0)
			{
				// Another bird: its own pitch, a phrase of a few notes, then silence.
				NotesLeft = 2 + int32(Random() * 4.f);
				From = 2200.f + 2500.f * Random();
				To = From * (0.7f + 0.7f * Random());
				Rest = int32(SampleRate * (0.3f + 1.7f * Random()));
				return 0.f;
			}
			--NotesLeft;
			NoteAt = 0;
			NoteLength = int32(SampleRate * (0.05f + 0.08f * Random()));
			Rest = int32(SampleRate * 0.04f);
		}
		const float T = float(NoteAt++) / NoteLength;
		Phase = FMath::Fmod(Phase + 2.f * PI * FMath::Lerp(From, To, T) / SampleRate, 2.f * PI);
		return FMath::Sin(Phase) * FMath::Square(FMath::Sin(PI * T));
	}

	float FDsp::Drip(float Often)
	{
		if (Often < 0.005f) return 0.f;
		const float Step = 1.f / SampleRate;
		DropAt += Step;
		if (DropAt > DropRest)
		{
			DropAt = 0.f;
			DropRest = FMath::Lerp(5.f, 0.9f, Often) * (0.4f + 1.2f * Random());
			DropPitch = 700.f + 1300.f * Random();
			DropLoud = 0.25f + 0.75f * FMath::Square(Random());
		}
		// A bubble that closes: the pitch rises as it dies out. The walls send it back twice, duller.
		auto Plink = [this](float T, float Pitch) { return T < 0.f || T > 0.25f ? 0.f : FMath::Min(1.f, T * 2000.f) * FMath::Exp(-T / 0.035f) * FMath::Sin(2.f * PI * Pitch * T * (1.f + 2.f * T)); };
		return DropLoud * (Plink(DropAt, DropPitch) + 0.35f * Plink(DropAt - 0.11f, DropPitch * 0.98f) + 0.15f * Plink(DropAt - 0.24f, DropPitch * 0.96f));
	}

	void FDsp::Clap(float After, float Near, float Kept)
	{
		if (Near < 0.01f) return;
		// The oldest gives way.
		FClap* Free = &Claps[0];
		for (FClap& C : Claps)
		{
			if (C.Near <= 0.f) { Free = &C; break; }
			if (C.Age > Free->Age) Free = &C;
		}
		*Free = FClap();
		Free->Wait = After;
		Free->Near = Near;
		Free->Kept = Kept;
	}

	float FDsp::Rumble(FClap& C)
	{
		const float Step = 1.f / SampleRate;
		if (C.Wait > 0.f) { C.Wait -= Step; return 0.f; }
		C.Age += Step;
		// From far off it is longer and softer: each part of the channel is heard at its own time.
		const float Long = FMath::Lerp(3.4f, 1.9f, C.Near), Rise = FMath::Lerp(0.5f, 0.008f, FMath::Min(1.f, 2.f * C.Near));
		const float Fade = FMath::Exp(-C.Age / Long);
		if (Fade < 0.01f) { C.Near = 0.f; return 0.f; }
		const float White = Random() * 2.f - 1.f;
		// It rolls: a new swell a few times a second, reached smoothly.
		C.Roll -= Step;
		if (C.Roll < 0.f) { C.Roll = 0.12f + 0.4f * Random(); C.Swell = 0.25f + 1.1f * Random(); }
		C.Crack += (C.Swell - C.Crack) * Step * 9.f;
		const float Cutoff = 70.f + 260.f * C.Near + 2600.f * C.Near * C.Near * FMath::Exp(-C.Age / 0.18f), A = FMath::Exp(-2.f * PI * Cutoff / SampleRate);
		C.Low[0] = White + A * (C.Low[0] - White);
		C.Low[1] = C.Low[0] + A * (C.Low[1] - C.Low[0]);
		const float Even = FMath::Sqrt(FMath::Cube(1.f + A) / ((1.f - A) * (1.f + A * A)));
		const float Body = C.Low[1] * Even * FMath::Min(1.f, C.Age / Rise) * Fade * (0.35f + C.Crack);
		// Right there, it tears before it rolls.
		const float Tear = C.Near * C.Near * White * 1.6f * FMath::Exp(-C.Age / 0.07f);
		return C.Kept * (Body * (0.25f + 2.2f * C.Near) + Tear);
	}

	float FDsp::Cricket()
	{
		// Bursts of 0.4 s every 0.7 s, pulsing 30 times a second.
		if (FMath::Fmod(Time, 0.7) > 0.4) return 0.f;
		const float Pulse = FMath::Max(0.f, float(FMath::Sin(Time * 2.0 * PI * 30.0)));
		return float(FMath::Sin(FMath::Fmod(Time * 2.0 * PI * 4400.0, 2.0 * PI))) * Pulse;
	}

	float FDsp::Layer(int32 Index, float Cutoff)
	{
		const float Noise = Random() * 2.f - 1.f;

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
			Current.Birds += (Target.Birds - Current.Birds) * Glide;
			Current.Insects += (Target.Insects - Current.Insects) * Glide;
			Current.Drips += (Target.Drips - Current.Drips) * Glide;
			Current.Stream += (Target.Stream - Current.Stream) * Glide;

			// Breakers come in two overlapping rhythms of 7 and 11 seconds.
			const float Swell = 0.5f + 0.25f * float(FMath::Sin(Time * 2.0 * PI / 7.0) + FMath::Sin(Time * 2.0 * PI / 11.0));
			Time += 1.0 / SampleRate;

			float Sky = 0.f;
			for (FClap& C : Claps) if (C.Near > 0.f) Sky += Rumble(C);
			const float Mix = Sky + Current.Wind * Layer(0, 250.f + 900.f * Current.Brightness)
				+ Current.Surf * (0.2f + 1.3f * Swell * Swell) * Layer(1, 500.f + 1200.f * Swell)
				+ Current.Deep * Layer(2, 110.f)
				+ Current.Birds * 0.6f * Bird()
				+ Current.Insects * 0.15f * Cricket()
				+ FMath::Min(1.f, 0.25f + Current.Drips) * 0.5f * Drip(Current.Drips)
				+ Current.Stream * 0.5f * (1.f + 0.2f * float(FMath::Sin(Time * 9.0) * FMath::Sin(Time * 3.7))) * Layer(3, 700.f + 1100.f * Current.Stream);
			Out[i] = FMath::Tanh(0.5f * Mix);
		}
	}
}

void UPlanetAmbience::SetLevels(const PlanetAmbience::FLevels& Levels)
{
	SynthCommand([this, Levels]() { Dsp.Target = Levels; });
}

void UPlanetAmbience::Clap(float After, float Near, float Kept)
{
	SynthCommand([this, After, Near, Kept]() { Dsp.Clap(After, Near, Kept); });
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
