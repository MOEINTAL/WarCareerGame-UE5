#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FutureCareerPawns.generated.h"

/**
 * Part 6 Step 3 Skeleton: Career B — Anti-Aircraft Gunner
 * Rotate/elevate twin autocannons, flak guns, shoulder-fired missiles, barrel heat & radar view.
 */
UCLASS(Abstract, Blueprintable)
class WARCAREERGAME_API AAntiAircraftTurretPawn : public APawn
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA Turret")
	float YawTurnRateDegPerSec = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA Turret")
	float PitchMinDeg = -5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA Turret")
	float PitchMaxDeg = 82.f;

	UPROPERTY(BlueprintReadOnly, Category = "AA Turret")
	float BarrelHeatNormalized = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA Turret")
	float RadarDetectionRadiusCm = 45000.f;
};

/**
 * Part 6 Step 4 Skeleton: Career C — Artillery Gunner
 * Receive spotter grid coordinates, dial azimuth & elevation, shell types (HE/Smoke/Illumination), counter-battery relocation.
 */
UCLASS(Abstract, Blueprintable)
class WARCAREERGAME_API AArtilleryHowitzerPawn : public APawn
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	float AzimuthDegrees = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	float ElevationDegrees = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	float MuzzleVelocityCmPerSec = 24000.f;

	UPROPERTY(BlueprintReadWrite, Category = "Artillery")
	bool bCounterBatteryWarningActive = false;
};

/**
 * Part 6 Step 5 Skeleton: Career D — Fighter Pilot
 * Arcade-sim hybrid flight physics: throttle, pitch, roll, afterburner, flares, guns, lock-on missiles, wingman commands.
 */
UCLASS(Abstract, Blueprintable)
class WARCAREERGAME_API AFighterJetPawn : public APawn
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float CruiseSpeedCmPerSec = 18000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float AfterburnerSpeedCmPerSec = 32000.f;

	UPROPERTY(BlueprintReadOnly, Category = "Flight")
	float ThrottleNormalized = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	int32 FlareCharges = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	int32 AirToAirMissiles = 6;
};
