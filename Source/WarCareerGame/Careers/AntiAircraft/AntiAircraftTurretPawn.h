#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AntiAircraftTurretPawn.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UNiagaraSystem;
class USoundBase;
class AEnemyAircraftActor;

UENUM(BlueprintType)
enum class EAAWeaponSystem : uint8
{
	TwinAutocannon UMETA(DisplayName = "Twin 35mm Autocannon"),
	HeavyFlakCannon UMETA(DisplayName = "88mm Proximity Flak"),
	ShoulderSAM UMETA(DisplayName = "MANPADS Lock-On SAM")
};

USTRUCT(BlueprintType)
struct FAARadarContact
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AEnemyAircraftActor> Aircraft;

	UPROPERTY(BlueprintReadOnly)
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	float DistanceMeters = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float BearingDegrees = 0.f;
};

/**
 * Career B: Anti-Aircraft Gunner Playable Pawn (Part 3 & Part 6 Step 3).
 * Features turret yaw/elevation, lead-target computation, barrel heat & reload,
 * 3 AA weapon systems (Twin Autocannon, Proximity Flak, Lock-On SAM), and Radar sweep.
 */
UCLASS()
class WARCAREERGAME_API AAntiAircraftTurretPawn : public APawn
{
	GENERATED_BODY()

public:
	AAntiAircraftTurretPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> BaseRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TurretYawMount;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> GunPitchBarrels;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> GunnerCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA|Stats")
	float YawTurnRateDegPerSec = 78.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA|Stats")
	float PitchMinDeg = -4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA|Stats")
	float PitchMaxDeg = 82.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA|Stats")
	float RadarRangeCm = 48000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AA|Stats")
	float AutocannonProjectileSpeedCm = 45000.f;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	EAAWeaponSystem ActiveWeapon = EAAWeaponSystem::TwinAutocannon;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	float BarrelHeatNormalized = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	bool bOverheated = false;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	int32 AutocannonBeltAmmo = 120;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	int32 FlakShells = 32;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	int32 SamMissiles = 6;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	bool bRadarOverlayOpen = false;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	float MissileLockProgress = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "AA|State")
	TWeakObjectPtr<AEnemyAircraftActor> LockedTarget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> FlakAirburstNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> MuzzleFlashNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> AutocannonSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> FlakBoomSound;

	UFUNCTION(BlueprintCallable, Category = "AA|Weapon")
	void SelectWeaponSystem(EAAWeaponSystem NewWeapon);

	UFUNCTION(BlueprintCallable, Category = "AA|Weapon")
	void ReloadActiveSystem();

	UFUNCTION(BlueprintPure, Category = "AA|Radar")
	TArray<FAARadarContact> ScanRadarContacts() const;

	UFUNCTION(BlueprintPure, Category = "AA|Targeting")
	FVector ComputeTargetLeadPoint(const AEnemyAircraftActor* Target) const;

	UFUNCTION(BlueprintCallable, Category = "AA|Progression")
	void ApplyCareerUpgrades(int32 GunnerLevel);

private:
	float CurrentYaw = 0.f;
	float CurrentPitch = 15.f;
	float FireCooldown = 0.f;
	float ReloadTimer = 0.f;
	bool bFiring = false;
	bool bZoomed = false;
	bool bLeftBarrelNext = true;

	void TurnTurret(float AxisVal);
	void ElevateTurret(float AxisVal);
	void StartFire();
	void StopFire();
	void StartZoom();
	void StopZoom();
	void ToggleRadar();

	void SelectAutocannon() { SelectWeaponSystem(EAAWeaponSystem::TwinAutocannon); }
	void SelectFlak() { SelectWeaponSystem(EAAWeaponSystem::HeavyFlakCannon); }
	void SelectSAM() { SelectWeaponSystem(EAAWeaponSystem::ShoulderSAM); }

	void FireAutocannon();
	void FireFlakAirburst();
	void FireLockedSAM();
	void UpdateMissileLock(float DeltaTime);
};
