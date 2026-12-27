#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WarProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UNiagaraSystem;
class USoundBase;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EWarOrdnanceType : uint8
{
	FragGrenade,
	SmokeGrenade,
	C4BreachCharge
};

/**
 * Infantry Tactical Ordnance: Frag Grenade, Smoke Screen, and Remote-Detonated Sticky C4.
 */
UCLASS()
class WARCAREERGAME_API AWarProjectile : public AActor
{
	GENERATED_BODY()

public:
	AWarProjectile();

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> OrdnanceMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ordnance")
	EWarOrdnanceType OrdnanceType = EWarOrdnanceType::FragGrenade;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ordnance")
	float FuseTimeSeconds = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ordnance")
	float BlastRadiusCm = 850.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ordnance")
	float MaxBlastDamage = 140.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> ExplosionNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> SmokeScreenNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UMaterialInterface> CraterDecalMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> DetonationSound;

	UFUNCTION(BlueprintCallable, Category = "Ordnance")
	void Detonate();

protected:
	UFUNCTION()
	void OnProjectileStop(const FHitResult& ImpactResult);

private:
	bool bHasDetonated = false;
};
