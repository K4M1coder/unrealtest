#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/**
 * Flight sticks, throttles, pedals and wheels: whatever Windows sees as a joystick, found when plugged in, without a list of models.
 * The gamepads the engine already reads (XInput) are left to it. The devices are read on a thread of their own: some drivers take
 * milliseconds to answer. Their buttons become keys like any other, which the menu can bind; their axes are given parts to play.
 */
namespace PlanetSticks
{
	constexpr int32 Slots = 4, Axes = 6, Buttons = 32;

	enum class EKind : uint8 { Stick, Throttle, Pedals, Wheel };
	/** What an axis does. Lever: the throttle of a plane or a ship, 0 to 1; Gas and Brake: pedals of a wheel, 0 to 1. */
	enum class EPart : uint8 { Roll, Pitch, Yaw, Lever, Gas, Brake, Count };

	struct FDevice
	{
		FString Name;
		uint32 Id = 0;          // vendor << 16 | product
		int32 Port = INDEX_NONE;
		uint32 Has = 0;         // one bit per axis: X Y Z R U V
		EKind Kind = EKind::Stick;
	};

	/** Which axis plays a part: INDEX_NONE plays none. */
	struct FBind
	{
		int32 Slot = INDEX_NONE, Axis = INDEX_NONE;
		bool bInvert = false;
		bool IsSet() const { return Slot >= 0 && Slot < Slots && Axis >= 0 && Axis < Axes; }
		bool operator==(const FBind& O) const { return Slot == O.Slot && Axis == O.Axis && bInvert == O.bInvert; }
	};
	using FBinds = TStaticArray<FBind, int32(EPart::Count)>;

	/** What the hands and feet ask, -1..1 (Gas and Brake 0..1). Pitch: pulled back, nose up. Hat: X right, Y up. */
	struct FHands
	{
		double Roll = 0.0, Pitch = 0.0, Yaw = 0.0, Gas = 0.0, Brake = 0.0;
		/** 0..1, only once the lever has been moved: one left half way must not fly a ship off. */
		TOptional<double> Lever;
		FVector2D Hat = FVector2D::ZeroVector;
		bool bPedals = false;   // a gas pedal is bound and has been used
	};

	// Rules, without a device.
	/** Raw reading to -1..1, nothing within DeadZone of the middle, and no step at its edge. */
	CODEXMCPTEST_API double Centred(double Share, double DeadZone);
	CODEXMCPTEST_API EKind KindOf(const FString& Name, uint32 Has);
	/** Hat of the driver, hundredths of a degree clockwise from ahead; anything over 36000 is let go. */
	CODEXMCPTEST_API FVector2D HatOf(uint32 Hundredths);
	/** The main stick first, so that its buttons are always those of slot 0; then throttles, pedals, wheels, by model. */
	CODEXMCPTEST_API void Order(TArray<FDevice>& All);
	/** Parts given to the axes of what is plugged in, before the player's own choice. */
	CODEXMCPTEST_API FBinds Preset(TConstArrayView<FDevice> All);
	CODEXMCPTEST_API const TCHAR* PartName(EPart Part);
	CODEXMCPTEST_API FString NameOf(const FBind& Bind);

	/**
	 * One axis of a gamepad that may be lying on its stick, or whose stick no longer comes back: pushed half way and perfectly still,
	 * which no thumb is. It is let through again as soon as it moves.
	 */
	struct CODEXMCPTEST_API FPadRest
	{
		/** False: nobody is holding it. Now in seconds. */
		bool Lets(double Value, double Now);
	private:
		double Last = 0.0, Since = 0.0;
		bool bKnown = false, bAsleep = false;
	};

	// Keys of the buttons.
	void AddKeys();
	CODEXMCPTEST_API FKey ButtonKey(int32 Slot, int32 Button);
	CODEXMCPTEST_API bool IsStickKey(const FKey& Key);

	// The player's own choice of axes, kept for each set of devices.
	CODEXMCPTEST_API FBind BindOf(EPart Part);
	CODEXMCPTEST_API void SetBind(EPart Part, const FBind& Bind);
	CODEXMCPTEST_API void ClearBinds();
	CODEXMCPTEST_API FString SaveBinds();
	CODEXMCPTEST_API void LoadBinds(const FString& Text);

	/** Starts and stops the reading thread, with the game. */
	void Start();
	void Stop();
	/** Once a frame: takes the last reading, and tells Slate of the buttons that changed. */
	CODEXMCPTEST_API void Pump();
	/** What is plugged in, by slot. */
	CODEXMCPTEST_API TArray<FDevice> Plugged();
	/** A button was pressed or an arm moved since the last call. */
	CODEXMCPTEST_API bool Touched();
	CODEXMCPTEST_API FHands Hands();
	/** The lever counts again only when it is moved: called on boarding and when the ship takes a course by itself. */
	CODEXMCPTEST_API void RestLever();
	/** The axis moved furthest since Watch, for the menu; unset while none has moved enough. The way it went is its positive way. */
	CODEXMCPTEST_API void Watch();
	CODEXMCPTEST_API FBind Moved();

	/** A device that is not there, for tests: X Y Z R U V as shares 0..1, buttons one bit each. Empty name: unplugged. */
	CODEXMCPTEST_API void Pretend(const FString& Name, const TArray<float>& Shares, uint32 ButtonBits, uint32 Hat);
}
