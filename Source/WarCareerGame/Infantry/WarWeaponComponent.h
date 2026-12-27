#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "../Core/WarCareerTypes.h"
#include "WarWeaponComponent.generated.h"

class UNiagaraSystem;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnWeaponAmmoChanged, int32, SlotIndex, int32, CurrentMag, int32, ReserveAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnWeaponHitTarget, AActor*, HitActor, bool, bHeadshot, bool, bFatal);

/**
 * Career A: Infantry 5-Weapon Loadout & Ballistic Trace Component
 * Slots: 0=M41 Carbine, 1=MP-9 SMG, 2=M870 Breacher Shotgun, 3=MK-14 Marksman, 4=M9 Pistol
 */
UCLASS(ClassGroup=(WarCareer), meta=(BlueprintSpawnableComponent))
class WARCAREERGAME_API UWarWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWarWeaponComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	TArray<FWarWeaponRuntime> Loadout;

	UPROPERTY(BlueprintReadOnly, Category = "Weapons")
	int32 ActiveSlotIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Weapons")
	bool bIsReloading = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> MuzzleFlashNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> TracerBeamNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> ConcreteImpactNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> GunshotSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ReloadSound;

	UPROPERTY(BlueprintAssignable, Category = "Weapons")
	FOnWeaponAmmoChanged OnAmmoChanged;

	UPROPERTY(BlueprintAssignable, Category = "Weapons")
	FOnWeaponHitTarget OnHitTarget;

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void InitializeDefaultInfantryLoadout();

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	bool SwitchToSlot(int32 NewSlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	bool TryFire(const FVector& TraceStart, const FVector& AimDir, bool bIsAiming, float& OutRecoilPitch);

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void StartReload();

	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void ResupplyActiveWeapon(int32 MagazinesToAdd = 1);

	UFUNCTION(BlueprintPure, Category = "Weapons")
	FWarWeaponRuntime GetActiveWeapon() const;

private:
	float FireCooldown = 0.f;
	float ReloadTimeRemaining = 0.f;

	void FinishReload();
};
