#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FighterMissileActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UNiagaraSystem;
class USoundBase;

/**
 * Homing Air-to-Air Missile / Ground-Attack Bomb for Career D (Fighter Pilot).
 * Tracks locked aircraft with proportional turn pursuit and detonates on proximity or impact.
 */
UCLASS()
class WARCAREERGAME_API AFighterMissileActor : public AActor
{
	GENERATED_BODY()

public:
	AFighterMissileActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MissileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	bool bIsGroundBomb = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float SpeedCmPerSec = 36000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float HomingTurnRateDegPerSec = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float ProximityFuseCm = 550.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float BlastDamage = 210.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile")
	float BlastRadiusCm = 1500.f;

	UPROPERTY(BlueprintReadWrite, Category = "Missile")
	TWeakObjectPtr<AActor> HomingTarget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> SmokeTrailNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> ImpactExplosionNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ExplosionSound;

	UFUNCTION(BlueprintCallable, Category = "Missile")
	void InitializeLaunch(const FVector& InitialVelocity, AActor* TargetActor, bool bDropAsBomb = false);

private:
	FVector CurrentVelocity = FVector::ZeroVector;
	bool bDetonated = false;

	UFUNCTION()
	void OnMissileHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	void Detonate();
};
