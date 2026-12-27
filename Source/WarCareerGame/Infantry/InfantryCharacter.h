#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "../Core/WarCareerTypes.h"
#include "InfantryCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UWarWeaponComponent;
class AWarProjectile;

/**
 * Career A: Playable Infantry Soldier
 * Features dual 1st-Person & 3rd-Person camera toggle [V], ADS zoom, sprint/stamina,
 * crouch/cover health regen, 5-weapon loadout [1-5], Frag/Smoke/C4 [G/Q/X], and Squad Orders [T/Y/U/I/H].
 */
UCLASS()
class WARCAREERGAME_API AInfantryCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AInfantryCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> ThirdPersonBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ThirdPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|ViewModel")
	TObjectPtr<UStaticMeshComponent> FirstPersonRifleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|ViewModel")
	TObjectPtr<UStaticMeshComponent> FirstPersonBarrelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|ViewModel")
	TObjectPtr<UPointLightComponent> MuzzleFlashLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UWarWeaponComponent> WeaponComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Ordnance")
	TSubclassOf<AWarProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vitals")
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	float Health = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Vitals")
	float Stamina = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Camera")
	bool bFirstPersonMode = true;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsAiming = false;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 FragCount = 3;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 SmokeCount = 2;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 C4Count = 2;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleCameraPerspective();

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void IssueSquadOrder(ESquadOrderType OrderType);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void CallMedicSupport();

	UFUNCTION(BlueprintImplementableEvent, Category = "Effects")
	void OnShellshockTriggered(float Intensity);

	UFUNCTION(BlueprintImplementableEvent, Category = "Effects")
	void OnPlayerHitFeedback(float RemainingHealthRatio);

private:
	bool bWantsToFire = false;
	bool bSprinting = false;
	float WeaponKickback = 0.f;
	float MuzzleFlashTimer = 0.f;
	UPROPERTY()
	TObjectPtr<AWarProjectile> PlantedC4;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void StartFire();
	void StopFire();
	void StartAim();
	void StopAim();
	void StartSprint();
	void StopSprint();
	void ToggleCrouchCover();
	void HandleReload();
	void ThrowFrag();
	void ThrowSmoke();
	void HandleC4Action();
	void SpawnOrdnance(uint8 OrdnanceEnumVal);

	void SelectSlot0();
	void SelectSlot1();
	void SelectSlot2();
	void SelectSlot3();
	void SelectSlot4();

	void OrderMove() { IssueSquadOrder(ESquadOrderType::Move); }
	void OrderHold() { IssueSquadOrder(ESquadOrderType::Hold); }
	void OrderSuppress() { IssueSquadOrder(ESquadOrderType::Suppress); }
	void OrderFlank() { IssueSquadOrder(ESquadOrderType::Flank); }
	void ToggleExternalAI();
};
