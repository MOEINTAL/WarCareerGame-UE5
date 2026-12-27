#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FighterJetPawn.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UNiagaraSystem;
class USoundBase;
class AFighterMissileActor;
class AEnemyAircraftActor;

UENUM(BlueprintType)
enum class EWingmanOrder : uint8
{
	EngageTarget UMETA(DisplayName = "Engage My Target"),
	FormUp UMETA(DisplayName = "Form Up On Wing"),
	CoverMe UMETA(DisplayName = "Cover My Six")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWingmanRadioOrder, EWingmanOrder, Order);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPilotBailedOut, FVector, EjectionLocation);

/**
 * Career D: Fighter Pilot Playable Aircraft Pawn (Part 3 & Part 6 Step 5).
 * Arcade-sim hybrid flight model: throttle, afterburner, pitch/roll/yaw, cockpit & chase cameras [V],
 * 20mm rotary cannon [LMB], lock-on A2A missiles [RMB], ground bombs [3], countermeasure flares [G],
 * wingman commands [T/Y/U], landing gear [C], engine fire state, and bail-out ejection [X].
 */
UCLASS()
class WARCAREERGAME_API AFighterJetPawn : public APawn
{
	GENERATED_BODY()

public:
	AFighterJetPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> AirframeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> CockpitCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> ChaseBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ordnance")
	TSubclassOf<AFighterMissileActor> MissileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float MinSpeedCmPerSec = 5500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float MaxCruiseSpeedCmPerSec = 18500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float AfterburnerSpeedCmPerSec = 31000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float PitchRateDegPerSec = 95.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float RollRateDegPerSec = 165.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float YawRateDegPerSec = 48.f;

	UPROPERTY(BlueprintReadOnly, Category = "Flight|State")
	float ThrottleNormalized = 0.65f;

	UPROPERTY(BlueprintReadOnly, Category = "Flight|State")
	float CurrentSpeedCmPerSec = 12000.f;

	UPROPERTY(BlueprintReadOnly, Category = "Flight|State")
	float AfterburnerFuelNormalized = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Flight|State")
	bool bAfterburnerActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Flight|State")
	bool bCockpitView = false;

	UPROPERTY(BlueprintReadOnly, Category = "Flight|State")
	bool bLandingGearDown = false;

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	float HullIntegrity = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	bool bEngineOnFire = false;

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	bool bPilotEjected = false;

	UPROPERTY(BlueprintReadOnly, Category = "Ordnance")
	int32 CannonRounds = 600;

	UPROPERTY(BlueprintReadOnly, Category = "Ordnance")
	int32 AirToAirMissiles = 6;

	UPROPERTY(BlueprintReadOnly, Category = "Ordnance")
	int32 GroundBombs = 4;

	UPROPERTY(BlueprintReadOnly, Category = "Ordnance")
	int32 FlareCharges = 8;

	UPROPERTY(BlueprintReadOnly, Category = "Targeting")
	float MissileLockProgress = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Targeting")
	TWeakObjectPtr<AEnemyAircraftActor> LockedAircraft;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> FlareBurstNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> EngineFireNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> CannonSound;

	UPROPERTY(BlueprintAssignable, Category = "Wingman")
	FOnWingmanRadioOrder OnWingmanRadioOrder;

	UPROPERTY(BlueprintAssignable, Category = "Vitals")
	FOnPilotBailedOut OnPilotBailedOut;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleCockpitChaseCamera();

	UFUNCTION(BlueprintCallable, Category = "Ordnance")
	void FireLockedMissile();

	UFUNCTION(BlueprintCallable, Category = "Ordnance")
	void DropGroundBomb();

	UFUNCTION(BlueprintCallable, Category = "Defense")
	void DeployFlares();

	UFUNCTION(BlueprintCallable, Category = "Wingman")
	void IssueWingmanOrder(EWingmanOrder Order);

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	void EjectPilot();

private:
	float PitchInput = 0.f;
	float RollInput = 0.f;
	float YawInput = 0.f;
	float CannonCooldown = 0.f;
	float FlareCooldown = 0.f;
	bool bFiringCannon = false;

	void InputThrottle(float AxisVal);
	void InputRoll(float AxisVal);
	void InputPitchMouse(float AxisVal);
	void InputTurnMouse(float AxisVal);
	void StartAfterburner() { bAfterburnerActive = true; }
	void StopAfterburner() { bAfterburnerActive = false; }
	void StartCannon() { bFiringCannon = true; }
	void StopCannon() { bFiringCannon = false; }
	void ToggleLandingGear() { bLandingGearDown = !bLandingGearDown; }

	void WingmanEngage() { IssueWingmanOrder(EWingmanOrder::EngageTarget); }
	void WingmanFormUp() { IssueWingmanOrder(EWingmanOrder::FormUp); }
	void WingmanCover() { IssueWingmanOrder(EWingmanOrder::CoverMe); }

	void FireCannonBurst();
	void UpdateTargetLock(float DeltaTime);
};
