#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyAircraftActor.generated.h"

class UStaticMeshComponent;
class UNiagaraSystem;
class USoundBase;

UENUM(BlueprintType)
enum class EEnemyAircraftType : uint8
{
	Bomber UMETA(DisplayName = "Heavy Bomber"),
	AttackHelicopter UMETA(DisplayName = "Attack Helicopter"),
	EnemyFighter UMETA(DisplayName = "Enemy Fighter / Ace")
};

/**
 * Hostile air target for Career B (Anti-Aircraft) and Career D (Fighter Pilot).
 * Executes attack runs, drops bombs, emits smoke when damaged, and crashes in flames when destroyed.
 */
UCLASS()
class WARCAREERGAME_API AEnemyAircraftActor : public AActor
{
	GENERATED_BODY()

public:
	AEnemyAircraftActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FuselageMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	EEnemyAircraftType AircraftType = EEnemyAircraftType::Bomber;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	FString Callsign = TEXT("HOSTILE BOMBER");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	float MaxHealth = 180.f;

	UPROPERTY(BlueprintReadOnly, Category = "Aircraft")
	float Health = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	float CruiseSpeedCmPerSec = 5200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	float OrbitRadiusCm = 14000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	FVector DefendedSiteLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aircraft")
	float BombDropIntervalSec = 7.5f;

	UPROPERTY(BlueprintReadOnly, Category = "Aircraft")
	bool bIsCrashing = false;

	UPROPERTY(BlueprintReadOnly, Category = "Aircraft")
	FVector CurrentVelocity = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> EngineFireSmokeNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> CrashExplosionNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> CrashExplosionSound;

	UFUNCTION(BlueprintPure, Category = "Aircraft")
	bool IsAlive() const { return !bIsCrashing && Health > 0.f; }

private:
	float OrbitAngleRad = 0.f;
	float BombTimer = 5.f;
	bool bSmoking = false;
	FVector CrashVelocity = FVector::ZeroVector;

	void BeginCrashSpiral(AController* KillerController);
	void DetonateOnGround();
	void DropBombAtDefendedSite();
};
