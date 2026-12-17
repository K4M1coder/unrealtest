// Freezes the 3 km planet (docs/specs/planete-100km.md, step 0): whatever is done to make the shape parametric,
// with the radius, heights and depth of today it must stay the same, bit for bit.
#include "Misc/AutomationTest.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto ReferenceFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	template <typename T>
	void Mix(uint32& Crc, const T& Value) { Crc = FCrc::MemCrc32(&Value, sizeof(T), Crc); }

	/** Everything the shape answers at 1500 directions spread over the sphere, folded into one checksum. */
	uint32 Fingerprint(const FPlanetShape& Shape, int32 Directions)
	{
		uint32 Crc = 0;
		const double Golden = PI * (3.0 - FMath::Sqrt(5.0));
		for (int32 i = 0; i < Directions; ++i)
		{
			const double Z = 1.0 - 2.0 * (i + 0.5) / Directions;
			const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
			const FVector Dir(FMath::Cos(Golden * i) * R, FMath::Sin(Golden * i) * R, Z);
			const double Height = Shape.Height(Dir);
			const double Slope = FVector::DotProduct(Shape.Normal(Dir, 200.0), Dir);
			const FLinearColor W = Shape.Weights(Dir, Height, Slope);
			const FPlanetClimate Climate = Shape.Climate(Dir, Height);
			Mix(Crc, Height);
			Mix(Crc, Shape.RawHeight(Dir));
			Mix(Crc, Slope);
			Mix(Crc, W);
			Mix(Crc, Climate.TemperatureC);
			Mix(Crc, Climate.Moisture);
			Mix(Crc, Shape.Continent(Dir));
			Mix(Crc, Shape.River(Dir));
			Mix(Crc, Shape.LakeMask(Dir));
			Mix(Crc, Shape.MarshMask(Dir));
			Mix(Crc, Shape.GrassGrowth(Dir));
			Mix(Crc, Shape.VolcanoDistance(Dir));
			Mix(Crc, Shape.WaterLevel(Dir));
			Mix(Crc, uint8(Shape.Biome(Dir, Height, W, Slope)));
		}
		return Crc;
	}

	/** The same, near the volcanoes and the courses, where the sphere sampling rarely lands. */
	uint32 Details(const FPlanetShape& Shape)
	{
		uint32 Crc = 0;
		for (int32 i = 0; i < Shape.VolcanoCount; ++i)
		{
			FVector T, B;
			Shape.Volcanoes[i].FindBestAxisVectors(T, B);
			for (int32 k = 0; k < 40; ++k)
			{
				const FVector Dir = (Shape.Volcanoes[i] + (T * FMath::Cos(k * 0.7) + B * FMath::Sin(k * 0.7)) * (k * 600.0 / Shape.Radius)).GetSafeNormal();
				Mix(Crc, Shape.Height(Dir));
			}
		}
		if (Shape.Hydrology.IsValid())
		{
			for (const FPlanetCourse& Course : Shape.Hydrology->Courses)
			{
				for (int32 i = 0; i < Course.Nodes.Num(); i += 20)
				{
					Mix(Crc, Shape.Height(Course.Nodes[i].Dir));
					Mix(Crc, Shape.WaterLevel(Course.Nodes[i].Dir));
				}
			}
		}
		return Crc;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetReferenceTest, "CodexMCPTest.Planet.Reference3km", ReferenceFlags)
bool FPlanetReferenceTest::RunTest(const FString&)
{
	struct FCase { int32 Seed; uint32 Sphere; uint32 Near; };
	const FCase Cases[] = { { 1337, 2836281973u, 2036765935u }, { 7, 502802501u, 3708366352u } };
	for (const FCase& Case : Cases)
	{
		FPlanetShape Shape;
		Shape.Init(Case.Seed, 300000.0, 20000.0, 6000.0);
		const uint32 Sphere = Fingerprint(Shape, 1500), Near = Details(Shape);
		AddInfo(FString::Printf(TEXT("seed %d: sphere %u, near %u"), Case.Seed, Sphere, Near));
		TestEqual(*FString::Printf(TEXT("seed %d, the sphere"), Case.Seed), Sphere, Case.Sphere);
		TestEqual(*FString::Printf(TEXT("seed %d, volcanoes and courses"), Case.Seed), Near, Case.Near);
	}
	return true;
}

#endif
