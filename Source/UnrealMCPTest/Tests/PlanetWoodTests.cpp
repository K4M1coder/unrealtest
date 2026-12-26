#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "PlanetCraft.h"
#include "PlanetWood.h"

using namespace PlanetWood;

namespace
{
	FTree Oak(double Height)
	{
		FTree Tree;
		Tree.Height = Height;
		Tree.Crown = Height * 0.25;
		Tree.CrownBase = Height * 0.35;
		return Tree;
	}
	constexpr EAutomationTestFlags WoodFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodTrunkTest, "UnrealMCPTest.Wood.Trunk", WoodFlags)
bool FPlanetWoodTrunkTest::RunTest(const FString&)
{
	TestEqual(TEXT("a 20 m tree is 40 cm thick at its foot"), Trunk(Oak(20.0), 0.0), 0.4, 1.0e-6);
	TestEqual(TEXT("nothing above its top"), Trunk(Oak(20.0), 25.0), 0.0);
	const FHull& Car = Hull(EPlanetCraftKind::Car);
	const FStrike Small = Strike(Car, Oak(6.0), 0.5, 15.0);
	TestTrue(TEXT("a car at 54 km/h fells a 6 m tree"), Small.bFalls);
	TestTrue(TEXT("and loses little by it"), Small.Speed > 13.0 && Small.Speed < 15.0);
	const FStrike Big = Strike(Car, Oak(30.0), 0.5, 15.0);
	TestFalse(TEXT("a 30 m tree holds"), Big.bBreaks);
	TestEqual(TEXT("and stops it dead"), Big.Speed, 0.0);
	TestTrue(TEXT("faster, more goes down"), Strike(Car, Oak(18.0), 0.5, 35.0).bFalls && !Strike(Car, Oak(18.0), 0.5, 10.0).bFalls);
	TestFalse(TEXT("a bicycle fells no 12 m tree"), Strike(Hull(EPlanetCraftKind::Bicycle), Oak(12.0), 0.5, 11.0).bBreaks);
	const FStrike Tip = Strike(Hull(EPlanetCraftKind::Plane), Oak(20.0), 18.0, 50.0);
	TestTrue(TEXT("the tip of a tree bends and stays"), Tip.bBreaks && !Tip.bFalls && Tip.Speed > 49.0);
	// Whatever the blow, speed is only ever lost.
	for (double H = 2.0; H < 45.0; H += 1.0)
		for (double V = 0.0; V < 90.0; V += 5.0)
		{
			const double Left = Strike(Car, Oak(H), 0.5, V).Speed;
			if (Left < 0.0 || Left > V) AddError(FString::Printf(TEXT("%.0f m tree at %.0f m/s leaves %.2f"), H, V, Left));
		}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodWoundTest, "UnrealMCPTest.Wood.Wound", WoodFlags)
bool FPlanetWoodWoundTest::RunTest(const FString&)
{
	const FHull& Car = Hull(EPlanetCraftKind::Car);
	// Every tree that grows here comes down in the end, one blow after the other at 54 km/h.
	for (double Height = 5.0; Height <= 45.0; Height += 5.0)
	{
		double Spent = 0.0;
		int32 Blows = 1;
		while (!Strike(Car, Oak(Height), 0.5, 15.0, Spent).bFalls && Blows < 100)
		{
			Spent += Wound(Car, 15.0);
			++Blows;
		}
		TestTrue(FString::Printf(TEXT("a %.0f m tree falls after %d blows"), Height, Blows), Blows < 30);
		if (Height <= 10.0) TestEqual(TEXT("a small one at once"), Blows, 1);
		if (Height >= 30.0) TestTrue(TEXT("a big one takes several"), Blows > 3);
	}
	TestEqual(TEXT("leaning on a trunk does nothing to it"), Wound(Car, 2.0), 0.0);

	const double Stump = DeadThickness(FVector(1.6, 1.6, 1.2)), Log = DeadThickness(FVector(9.0, 1.0, 0.8));
	TestTrue(TEXT("a log is thinner than its box"), Log > 0.1 && Log < 0.8);
	TestTrue(TEXT("a rotten stump bursts under a car at 60 km/h"), StrikeDead(Car, Stump, 16.7).bBreaks);
	TestTrue(TEXT("which feels it"), StrikeDead(Car, Stump, 16.7).Speed < 15.7);
	TestFalse(TEXT("it holds at walking pace"), StrikeDead(Car, Stump, 1.5).bBreaks);
	TestFalse(TEXT("and against a bicycle"), StrikeDead(Hull(EPlanetCraftKind::Bicycle), Stump, 8.0).bBreaks);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodMeetsTest, "UnrealMCPTest.Wood.Meets", WoodFlags)
bool FPlanetWoodMeetsTest::RunTest(const FString&)
{
	const FHull& Plane = Hull(EPlanetCraftKind::Plane);
	TestTrue(TEXT("nose on the trunk"), Meets(Plane, Oak(15.0), 0.0, 0.0) >= 0.0);
	TestTrue(TEXT("the wing meets a tall tree beside the hull"), Meets(Plane, Oak(15.0), 4.0, 0.0) > 1.5);
	TestTrue(TEXT("and passes over a small one"), Meets(Plane, Oak(1.8), 4.0, 0.0) < 0.0);
	TestTrue(TEXT("past the wing tip there is nothing"), Meets(Plane, Oak(15.0), 6.0, 0.0) < 0.0);
	TestTrue(TEXT("nor over the top"), Meets(Plane, Oak(15.0), 0.0, 16.0) < 0.0);
	TestTrue(TEXT("a car has no wings"), Meets(Hull(EPlanetCraftKind::Car), Oak(15.0), 3.0, 0.0) < 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodCrownTest, "UnrealMCPTest.Wood.Crown", WoodFlags)
bool FPlanetWoodCrownTest::RunTest(const FString&)
{
	const FHull& Plane = Hull(EPlanetCraftKind::Plane);
	const FTree Tree = Oak(16.0);
	const FBrush Right = Brush(Plane, Tree, 4.0, 0.0, 9.0);
	TestTrue(TEXT("a crown to the right takes a part of it"), Right.Share > 0.05 && Right.Share < 0.95);
	TestTrue(TEXT("and pulls to the right"), Right.Arm > 0.5);
	const FDrag Pull = Drag(Plane, Right, 60.0);
	TestTrue(TEXT("slows, turns and tips that way"), Pull.Slow > 0.0 && Pull.Yaw > 0.0 && Pull.Roll > 0.0);
	const FBrush Left = Brush(Plane, Tree, -4.0, 0.0, 9.0);
	TestEqual(TEXT("the same on the left, mirrored"), Left.Arm, -Right.Arm, 1.0e-6);
	const FBrush Both = Sum(Left, Right);
	TestEqual(TEXT("one on each side: straight on"), Both.Arm, 0.0, 1.0e-6);
	TestTrue(TEXT("but slowed more"), Both.Share > Right.Share);
	FBrush Wood;
	for (int32 i = 0; i < 20; ++i) Wood = Sum(Wood, Right);
	TestTrue(TEXT("never more than the whole machine"), Wood.Share <= 1.0 && FMath::Abs(Wood.Arm) <= Plane.Span);
	TestEqual(TEXT("over the top: nothing"), Brush(Plane, Tree, 0.0, 0.0, 16.5).Share, 0.0);
	TestEqual(TEXT("a car passes under the crown"), Brush(Hull(EPlanetCraftKind::Car), Tree, 0.0, 0.0, 0.0).Share, 0.0);
	TestTrue(TEXT("faster costs more"), Drag(Plane, Right, 60.0).Slow > Drag(Plane, Right, 20.0).Slow * 2.0);
	TestEqual(TEXT("standing still costs nothing"), Drag(Plane, Right, 0.0).Slow, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodStrainTest, "UnrealMCPTest.Wood.Strain", WoodFlags)
bool FPlanetWoodStrainTest::RunTest(const FString&)
{
	const FHull& Plane = Hull(EPlanetCraftKind::Plane);
	// Seconds until it breaks up with this share of it held in the crowns, engine holding its speed; -1: it does not within 20 s.
	auto Survives = [&](double Share, double Speed, double Dt)
	{
		FStrain Strain;
		FBrush In;
		In.Share = Share;
		for (double T = 0.0; T < 20.0; T += Dt)
			if (Strain.Take(Drag(Plane, In, Speed).Slow * Dt, Plane.Hold, Dt)) return T;
		return -1.0;
	};
	TestTrue(TEXT("skimming the tops goes on"), Survives(0.2, 55.0, 1.0 / 60.0) < 0.0);
	const double Dense = Survives(1.0, 55.0, 1.0 / 60.0);
	TestTrue(TEXT("deep in the wood it breaks up within two seconds"), Dense > 0.1 && Dense < 2.0);
	TestEqual(TEXT("whatever the frame rate"), Survives(1.0, 55.0, 1.0 / 30.0), Dense, 0.08);
	FStrain Blow;
	TestTrue(TEXT("stopped dead at 54 km/h by a trunk: wrecked"), Blow.Take(15.0, Hull(EPlanetCraftKind::Car).Hold, 0.016));
	TestEqual(TEXT("hard braking is no blow"), Jolt(30.0, 28.8, 0.05), 0.0);
	TestTrue(TEXT("a boulder at 60 km/h is one"), Blow.Take(Jolt(17.0, 0.5, 0.016), Hull(EPlanetCraftKind::Car).Hold, 0.016));
	TestEqual(TEXT("gaining speed neither"), Jolt(5.0, 30.0, 0.016), 0.0);
	FStrain Nudge;
	TestFalse(TEXT("nudging a trunk: nothing"), Nudge.Take(2.0, Hull(EPlanetCraftKind::Car).Hold, 0.016));
	for (int32 i = 0; i < 300; ++i) Nudge.Take(0.0, 11.0, 0.016);
	TestTrue(TEXT("and forgotten"), Nudge.Taken < 0.05);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodToppleTest, "UnrealMCPTest.Wood.Topple", WoodFlags)
bool FPlanetWoodToppleTest::RunTest(const FString&)
{
	auto Falls = [](double Height, double Dt)
	{
		FTopple Fall;
		Fall.Rate = 0.3;
		double T = 0.0;
		for (; T < 30.0 && !Fall.bDown; T += Dt) Fall.Step(Height, 9.8, 1.5, Dt);
		return Fall.bDown && FMath::IsNearlyEqual(Fall.Angle, 1.5, 1.0e-3) ? T : -1.0;
	};
	const double Small = Falls(5.0, 1.0 / 60.0), Tall = Falls(20.0, 1.0 / 60.0);
	TestTrue(TEXT("a 5 m tree is down within three seconds"), Small > 0.5 && Small < 3.0);
	TestTrue(TEXT("a 20 m one takes longer, not over seven"), Tall > Small && Tall < 7.0);
	// A car at 17 m/s, its bonnet a metre high, never stands in a trunk that is still upright.
	FTopple Hit;
	const double Dt = 1.0 / 60.0;
	for (double T = Dt; T < 1.0; T += Dt)
	{
		const double Past = 17.0 * T - Dragged(17.0, 8.0, T);
		Hit.Step(8.0, 9.8, 1.5, Dt);
		Hit.Push(Past, 1.0, 1.5, Dt);
		if (Past > 0.0 && Hit.Angle < 1.5 && FMath::Tan(Hit.Angle) < Past / 1.0 - 1.0e-6) AddError(FString::Printf(TEXT("the car is %.2f m into the trunk after %.2f s"), Past - FMath::Tan(Hit.Angle), T));
	}
	TestTrue(TEXT("dragged a few metres, no further"), Dragged(17.0, 8.0, 10.0) > 2.0 && Dragged(17.0, 8.0, 10.0) <= 4.3 && Dragged(60.0, 6.0, 10.0) <= 3.0);
	FTopple Slow;
	Slow.Rate = 0.1;
	double At[4] = {};
	for (int32 k = 1; k < 4; ++k)
	{
		for (int32 i = 0; i < 30; ++i) Slow.Step(20.0, 9.8, 1.5, 1.0 / 60.0);
		At[k] = Slow.Angle;
	}
	TestTrue(TEXT("the fall speeds up"), At[2] - At[1] > At[1] && At[3] - At[2] > At[2] - At[1]);
	TestEqual(TEXT("the same at 30 images per second"), Falls(20.0, 1.0 / 30.0), Tall, 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodStripTest, "UnrealMCPTest.Wood.Strip", WoodFlags)
bool FPlanetWoodStripTest::RunTest(const FString&)
{
	const FHull& Plane = Hull(EPlanetCraftKind::Plane);
	auto With = [](const FHull& Shell, double Height, double Side, double Along)
	{
		FStrip Strip;
		Count(Strip, Shell, Oak(Height), Side, Along);
		return Strip;
	};
	TestTrue(TEXT("open country"), FStrip().IsClear());
	TestFalse(TEXT("a 15 m tree 50 m ahead bars the plane"), With(Plane, 15.0, 0.0, 50.0).IsClear());
	TestTrue(TEXT("150 m ahead it is climbed over"), With(Plane, 15.0, 0.0, 150.0).IsClear());
	TestTrue(TEXT("no more than 130 m asked for a 20 m wood"), With(Plane, 20.0, 0.0, 50.0).Needed < 130.0);
	TestTrue(TEXT("beside the wings"), With(Plane, 15.0, 12.0, 30.0).IsClear());
	TestTrue(TEXT("behind"), With(Plane, 15.0, 0.0, -20.0).IsClear());
	FStrip Two = With(Plane, 5.0, 0.0, 90.0);
	Count(Two, Plane, Oak(20.0), 0.0, 60.0);
	TestFalse(TEXT("the worst of two counts"), Two.IsClear());
	const FHull& Rotor = Hull(EPlanetCraftKind::Helicopter);
	TestTrue(TEXT("a clearing 24 m wide is enough for the helicopter"), With(Rotor, 15.0, 12.0, 0.0).IsClear() && With(Rotor, 15.0, 0.0, -12.0).IsClear());
	TestFalse(TEXT("not a hole between two trunks"), With(Rotor, 15.0, 5.0, 0.0).IsClear());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWoodSpeciesTest, "UnrealMCPTest.Wood.Species", WoodFlags)
bool FPlanetWoodSpeciesTest::RunTest(const FString&)
{
	TestTrue(TEXT("spruces are dressed to the ground"), CrownShare(TEXT("SM_Spruce_A")) < 0.1);
	TestTrue(TEXT("pines are bare below"), CrownShare(TEXT("Pine_C")) > 0.4);
	TestTrue(TEXT("lying trunks and stumps"), IsDeadWood(TEXT("SM_BF_DebrisFallenTree_A")) && IsDeadWood(TEXT("SM_Tree_Stump_01")) && IsDeadWood(TEXT("Log_A")));
	TestFalse(TEXT("a beech stands"), IsDeadWood(TEXT("SM_BF_TreeBeechMedium_A")));
	for (EPlanetCraftKind Kind : { EPlanetCraftKind::Boat, EPlanetCraftKind::Plane, EPlanetCraftKind::Hybrid, EPlanetCraftKind::Bicycle,
		EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Helicopter, EPlanetCraftKind::Submarine })
	{
		const FHull& One = Hull(Kind);
		TestTrue(TEXT("every machine has a hull"), One.Mass > 0.0 && One.Area > 0.0 && One.Hold > 0.0 && One.Top > 0.0);
	}
	return true;
}

#endif
