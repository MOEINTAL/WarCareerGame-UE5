#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArtilleryShellActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UCameraComponent;
class UPointLightComponent;
class UNiagaraSystem;
class USoundBase;
class UMaterialInterface;
class AArtilleryHowitzerPawn;

UENUM(BlueprintType)
enum class EArtilleryShellType : uint8
{
	HighExplosive UMETA(DisplayName = "155mm High Explosive"),
	SmokeScreen UMETA(DisplayName = "155mm Tactical Smoke"),
	IlluminationFlare UMETA(DisplayName = "Night Illumination Flare")
};

/**
 * Long-range ballistic artillery shell with optional Follow-Shell Camera,
 * HE blast + persistent crater, Smoke curtain, or descending Night Illumination Flare.
 */
UCLASS()
class WARCAREERGAME_API AArtilleryShellActor : public AActor
{
	GENERATED_BODY()

public:
	AArtilleryShellActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ShellMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> FlareLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	EArtilleryShellType ShellType = EArtilleryShellType::HighExplosive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	float BlastDamage = 260.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	float BlastRadiusCm = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery")
	FVector WindAccelerationCm = FVector(45.f, 25.f, 0.f);

	UPROPERTY(BlueprintReadWrite, Category = "Artillery")
	TWeakObjectPtr<AArtilleryHowitzerPawn> FiringBattery;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> MassiveExplosionNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> SmokeBarrageNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UMaterialInterface> CraterDecalMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ImpactBoomSound;

	UFUNCTION(BlueprintCallable, Category = "Artillery")
	void LaunchWithVelocity(const FVector& InitialVelocity);

protected:
	UFUNCTION()
	void OnShellImpact(const FHitResult& ImpactResult);

private:
	bool bImpacted = false;
	bool bFlareDeployed = false;

	void DeployIlluminationParachute();
	void ReturnCameraToBattery();
};
