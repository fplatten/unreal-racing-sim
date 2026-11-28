#pragma once

#include "CoreMinimal.h"

/**
 * Ports of the Java vehicle parameter and force models: VehicleSpec, TireModel, AeroModel,
 * Gearbox and VehicleInput. All SI units.
 *
 * Car local frame (Unreal): +X forward, +Y right, +Z up, origin = center of mass.
 * (The Java frame is +Z forward, +Y up, +X left: Java (x, y, z) -> Unreal (z, -x, y).)
 */

/** Which car: the Indy car races the oval, the Formula car the Grand Prix circuit. */
enum class ECarType : uint8
{
	Indy,
	Formula
};

/**
 * Physical parameters of the open-wheel car (com.racingsim.vehicle.VehicleSpec). The defaults are
 * the 1995-style Indy car (the Java car); Formula() is the 1995-style Formula car. ForTrack() picks
 * the car for the selected track.
 */
struct RACINGSIM_API FVehicleSpec
{
	ECarType Type = ECarType::Indy;

	// ---- Mass & geometry ----
	float Mass = 780.f;
	float WheelRadius = 0.33f;
	float FrontAxleX = 1.65f;
	float RearAxleX = -1.35f;
	float FrontHalfTrack = 0.86f;
	float RearHalfTrack = 0.82f;
	/** Height of the suspension mount points above the center of mass. */
	float MountHeight = 0.10f;
	/** The collider: a 2.0 x 0.5 m box this long (m), 0.12 m above the center of mass, its middle
	 *  this far ahead of the center of mass (m). */
	float BodyLength = 5.0f;
	float BodyCenterAhead = -0.03f;

	// ---- Suspension ----
	float RestLength = 0.12f;
	float SpringFront = 110000.f;
	float SpringRear = 120000.f;
	float DamperBump = 5500.f;
	float DamperRebound = 6500.f;
	float AntiRollFront = 28000.f;
	float AntiRollRear = 20000.f;
	float BumpStopStart = 0.09f;
	float BumpStopRate = 600000.f;
	/** Height above the contact patch at which tire forces are applied (reduces jacking). */
	float TireForceLift = 0.08f;

	// ---- Wheels / brakes / tires ----
	float WheelInertia = 1.4f;
	float BrakeTorqueFront = 3200.f;
	float BrakeTorqueRear = 2200.f;
	float RollingResistance = 0.012f;
	float FrontGrip = 1.0f;
	float RearGrip = 1.10f;
	/** The tires' peak friction coefficient and how it falls off with load (FTireModel). */
	float TireMu = 1.55f;
	float TireLoadSensitivity = 0.07f;
	/** The most the brakes manage (m/s^2): the Grand Prix circuit AI plans its braking with it. */
	float MaxBrakeDecel = 36.f;

	// ---- Aero: drag and downforce areas (Cd A, Cl A in m^2) from minimum to maximum wing ----
	float MinDragArea = 0.75f;
	float MinLiftArea = 2.2f;
	float MaxDragArea = 0.98f;
	float MaxLiftArea = 4.0f;

	// ---- Steering ----
	float MaxSteerLow = 0.40f;
	float MaxSteerHigh = 0.08f;
	float SteerSpeedFalloff = 22.f;

	// ---- Engine & gearbox ----
	TArray<float> TorqueRpm = { 0, 2000, 4000, 6000, 8000, 10000, 11000, 12000, 12500 };
	/** Indy turbo V8 at speedway boost: ~870 hp at 12,000 rpm, at most ~235 mph on the straights
	 *  without a tow (minimum wing); the tow takes it to ~243 (the Java curve x 1.17; it made
	 *  ~740 hp and 215 mph). */
	TArray<float> TorqueNm = { 257, 293, 397, 467, 520, 549, 549, 514, 467 };
	float IdleRpm = 3000.f;
	float RedlineRpm = 12000.f;
	float LimiterRpm = 12300.f;
	TArray<float> GearRatios = { 2.80f, 2.15f, 1.75f, 1.48f, 1.27f, 1.10f };
	float ReverseRatio = 2.9f;
	/** Geared like a 1995 Indy car: the engine stays in its power band (11,000-12,000 rpm) all the
	 *  way round (the Java 3.2 left the turns at ~9,000 rpm, 20% down on power); the limiter
	 *  (12,300 rpm) is ~243 mph in a tow. Tuning: -FinalDrive=. */
	float FinalDrive = 3.55f;
	/** Final drive on a Grand Prix circuit: shorter, for the slow turns and the climb up the long
	 *  straight (~205 mph on the limiter). */
	float GrandPrixFinalDrive = 4.2f;
	float DrivetrainEfficiency = 0.92f;
	float ShiftTime = 0.06f;
	float AutoUpshiftRpm = 11800.f;
	float AutoDownshiftRpm = 7200.f;

	/** Speed-sensitive steering lock (rad). */
	float MaxSteerAngle(float Speed) const
	{
		return FMath::Max(MaxSteerHigh, MaxSteerLow / (1.f + FMath::Abs(Speed) / SteerSpeedFalloff));
	}

	float EngineTorque(float Rpm) const;

	/** Height of the center of mass above the ground at static ride height. */
	float RideHeight() const
	{
		const float StaticComp = Mass * 9.81f / 4.f / SpringFront;
		return WheelRadius + RestLength - StaticComp - MountHeight;
	}

	/** The 1995-style Indy car (the defaults). */
	static FVehicleSpec Indy() { return FVehicleSpec(); }
	/** The 1995-style Formula car (Scripts/make_f1_car.py builds its model). */
	static FVehicleSpec Formula();
	/** The car for the selected track (the Indy car on the oval, the Formula car on the road
	 *  course) with that track's gearing. Tuning: -Car=indy|f1 races that car anywhere. */
	static FVehicleSpec ForTrack();
};

/** Driver commands (com.racingsim.vehicle.VehicleInput), written by the player or an AI. */
struct RACINGSIM_API FVehicleInput
{
	float Throttle = 0.f;   // 0..1
	float Brake = 0.f;      // 0..1
	float Steer = 0.f;      // -1..1, positive = steer LEFT
	bool bShiftUpRequest = false;
	bool bShiftDownRequest = false;
	bool bPitHold = false;

	void Clear()
	{
		Throttle = Brake = Steer = 0.f;
		bShiftUpRequest = bShiftDownRequest = false;
	}
};

/** Pacejka Magic Formula tire with load sensitivity and a friction ellipse (TireModel). */
struct RACINGSIM_API FTireModel
{
	float LatB = 18.f, LatC = 1.6f, LatE = 0.6f;
	float LongB = 20.f, LongC = 1.6f, LongE = 0.6f;
	/** Set from FVehicleSpec::TireMu / TireLoadSensitivity. */
	float Mu = 1.55f;
	float NominalLoad = 2500.f;
	float LoadSensitivity = 0.07f;

	struct FResult
	{
		float Fx = 0.f;     // longitudinal (N), + = forward along the wheel
		float Fy = 0.f;     // lateral (N), + = toward the wheel's LEFT
		float MuEff = 0.f;
		float Usage = 0.f;
	};

	static float Magic(float X, float B, float C, float E)
	{
		const float Bx = B * X;
		return FMath::Sin(C * FMath::Atan(Bx - E * (Bx - FMath::Atan(Bx))));
	}

	float EffectiveMu(float Fz) const
	{
		const float M = Mu * (1.f - LoadSensitivity * (Fz / NominalLoad - 1.f));
		return FMath::Clamp(M, Mu * 0.70f, Mu * 1.1f);
	}

	FResult Compute(float SlipAngle, float SlipRatio, float Fz, float GripScale) const;
};

/** Speed-squared drag and downforce, modulated by drafting (AeroModel). */
struct RACINGSIM_API FAeroModel
{
	static constexpr float AirDensity = 1.225f;
	/** Drag and downforce areas from minimum to maximum wing (from the FVehicleSpec). */
	float MinDragArea = 0.75f;
	float MinLiftArea = 2.2f;
	float MaxDragArea = 0.98f;
	float MaxLiftArea = 4.0f;

	float DragArea = MinDragArea;
	float LiftArea = MinLiftArea;
	float DownforceLevel = 0.f;
	float FrontBalance = 0.40f;
	float DraftDragGain = 1.0f;
	float DraftFrontLiftGain = 0.4f;
	float DraftRearLiftGain = 0.15f;

	struct FResult
	{
		float Drag = 0.f;
		float DownforceFront = 0.f;
		float DownforceRear = 0.f;
		float CdEffective = 0.f;
	};

	/** 0 = minimum downforce (max speed) .. 1 = maximum downforce (max control). */
	void SetDownforceLevel(float Level)
	{
		DownforceLevel = FMath::Clamp(Level, 0.f, 1.f);
		DragArea = MinDragArea + (MaxDragArea - MinDragArea) * DownforceLevel;
		LiftArea = MinLiftArea + (MaxLiftArea - MinLiftArea) * DownforceLevel;
	}

	FResult Compute(float Speed, float ForwardSpeed, float DraftFactor) const;
};

/** 6-speed sequential gearbox, gear 0 = reverse (Gearbox). */
class RACINGSIM_API FGearbox
{
public:
	explicit FGearbox(const FVehicleSpec* InSpec) : Spec(InSpec) {}

	int32 GetGear() const { return Gear; }
	bool IsAutomatic() const { return bAutomatic; }
	void SetAutomatic(bool bAuto) { bAutomatic = bAuto; }
	bool IsShifting() const { return ShiftTimer > 0.f; }
	int32 TopGear() const { return Spec->GearRatios.Num(); }
	float TotalRatio() const;
	void SetGear(int32 G) { Gear = FMath::Clamp(G, 0, TopGear()); }
	void SelectForSpeed(float Speed);
	void Update(float Dt, FVehicleInput& In, float Rpm, float ForwardSpeed);

private:
	float RpmAt(float Speed, int32 G) const;
	void ShiftTo(int32 G);

	const FVehicleSpec* Spec;
	int32 Gear = 1;
	bool bAutomatic = true;
	float ShiftTimer = 0.f;
	float ShiftCooldown = 0.f;
	float ReverseHold = 0.f;
};
