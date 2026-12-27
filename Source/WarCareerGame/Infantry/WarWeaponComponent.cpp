#include "WarWeaponComponent.h"
#include "../UI/WarHud.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "GameFramework/Character.h"
#include "Engine/DamageEvents.h"

UWarWeaponComponent::UWarWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UWarWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Loadout.Num() == 0)
	{
		InitializeDefaultInfantryLoadout();
	}
}

void UWarWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FireCooldown = FMath::Max(0.f, FireCooldown - DeltaTime);

	if (bIsReloading)
	{
		ReloadTimeRemaining -= DeltaTime;
		if (ReloadTimeRemaining <= 0.f)
		{
			FinishReload();
		}
	}
}

void UWarWeaponComponent::InitializeDefaultInfantryLoadout()
{
	Loadout.Reset();

	auto AddWeapon = [this](FName Id, const TCHAR* Name, EWarWeaponFireMode Mode, float Dmg, float Rpm,
		int32 Mag, int32 Reserve, float Reload, float HipDeg, float AdsDeg, float Recoil, int32 Pellets, float RangeCm, float AdsFov)
	{
		FWarWeaponRuntime Entry;
		Entry.Spec.WeaponId = Id;
		Entry.Spec.DisplayName = FText::FromString(Name);
		Entry.Spec.FireMode = Mode;
		Entry.Spec.BaseDamage = Dmg;
		Entry.Spec.RoundsPerMinute = Rpm;
		Entry.Spec.MagSize = Mag;
		Entry.Spec.MaxReserveAmmo = Reserve;
		Entry.Spec.ReloadDuration = Reload;
		Entry.Spec.SpreadHipDegrees = HipDeg;
		Entry.Spec.SpreadAdsDegrees = AdsDeg;
		Entry.Spec.RecoilPitchKick = Recoil;
		Entry.Spec.PelletsPerShot = Pellets;
		Entry.Spec.EffectiveRangeCm = RangeCm;
		Entry.Spec.AdsFieldOfView = AdsFov;
		Entry.CurrentMag = Mag;
		Entry.ReserveAmmo = Reserve;
		Loadout.Add(Entry);
	};

	AddWeapon(TEXT("AR"), TEXT("M41 CARBINE"), EWarWeaponFireMode::Auto, 28.f, 640.f, 30, 180, 1.75f, 1.4f, 0.35f, 0.85f, 1, 12000.f, 54.f);
	AddWeapon(TEXT("SMG"), TEXT("MP-9 TACTICAL SMG"), EWarWeaponFireMode::Auto, 20.f, 900.f, 36, 216, 1.45f, 2.0f, 0.75f, 0.6f, 1, 7500.f, 60.f);
	AddWeapon(TEXT("SG"), TEXT("M870 BREACHER"), EWarWeaponFireMode::Pump, 17.f, 82.f, 8, 40, 2.1f, 4.2f, 2.6f, 2.8f, 8, 4200.f, 62.f);
	AddWeapon(TEXT("DMR"), TEXT("MK-14 MARKSMAN"), EWarWeaponFireMode::Semi, 64.f, 230.f, 12, 72, 2.0f, 1.6f, 0.14f, 1.85f, 1, 16500.f, 36.f);
	AddWeapon(TEXT("PISTOL"), TEXT("M9 SERVICE PISTOL"), EWarWeaponFireMode::Semi, 25.f, 380.f, 15, 90, 1.15f, 1.25f, 0.45f, 0.75f, 1, 6500.f, 64.f);

	ActiveSlotIndex = 0;
}

bool UWarWeaponComponent::SwitchToSlot(int32 NewSlotIndex)
{
	if (!Loadout.IsValidIndex(NewSlotIndex) || NewSlotIndex == ActiveSlotIndex)
	{
		return false;
	}
	ActiveSlotIndex = NewSlotIndex;
	bIsReloading = false;
	ReloadTimeRemaining = 0.f;
	const FWarWeaponRuntime& W = Loadout[ActiveSlotIndex];
	OnAmmoChanged.Broadcast(ActiveSlotIndex, W.CurrentMag, W.ReserveAmmo);
	return true;
}

bool UWarWeaponComponent::TryFire(const FVector& TraceStart, const FVector& AimDir, bool bIsAiming, float& OutRecoilPitch)
{
	OutRecoilPitch = 0.f;
	if (!Loadout.IsValidIndex(ActiveSlotIndex) || bIsReloading || FireCooldown > 0.f)
	{
		return false;
	}

	FWarWeaponRuntime& W = Loadout[ActiveSlotIndex];
	if (W.CurrentMag <= 0)
	{
		StartReload();
		return false;
	}

	W.CurrentMag--;
	FireCooldown = 60.f / FMath::Max(1.f, W.Spec.RoundsPerMinute);
	OutRecoilPitch = W.Spec.RecoilPitchKick * (bIsAiming ? 0.62f : 1.0f);

	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner) return false;

	if (MuzzleFlashNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, MuzzleFlashNiagara, TraceStart + AimDir * 60.f, AimDir.Rotation());
	}
	if (GunshotSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, GunshotSound, TraceStart);
	}

	const float HalfConeRad = FMath::DegreesToRadians(bIsAiming ? W.Spec.SpreadAdsDegrees : W.Spec.SpreadHipDegrees);
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Owner);
	QueryParams.bReturnPhysicalMaterial = true;

	AController* InstigatorController = Owner->GetInstigatorController();

	for (int32 Pellet = 0; Pellet < W.Spec.PelletsPerShot; ++Pellet)
	{
		const FVector ShotDir = FMath::VRandCone(AimDir.GetSafeNormal(), HalfConeRad);
		const FVector TraceEnd = TraceStart + ShotDir * W.Spec.EffectiveRangeCm;

		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
		const FVector EndPt = bHit ? FVector(Hit.ImpactPoint) : TraceEnd;
		const bool bIsPlayerShot = InstigatorController && InstigatorController->IsPlayerController();
		const FColor TracerColor = bIsPlayerShot ? FColor(255, 205, 95) : FColor(255, 72, 32);
		DrawDebugLine(World, TraceStart + AimDir * 55.f, EndPt, TracerColor, false, 0.09f, 0, 2.2f);

		if (bHit && Hit.GetActor())
		{
			const bool bHeadshot = Hit.BoneName == FName(TEXT("head")) || Hit.BoneName == FName(TEXT("neck_01"));
			const float FinalDamage = W.Spec.BaseDamage * (bHeadshot ? 2.1f : 1.0f);

			FPointDamageEvent DamageEvent(FinalDamage, Hit, ShotDir, nullptr);
			const float Applied = Hit.GetActor()->TakeDamage(FinalDamage, DamageEvent, InstigatorController, Owner);

			DrawDebugPoint(World, Hit.ImpactPoint, 10.f, FColor(255, 130, 35), false, 0.14f);

			if (ConcreteImpactNiagara)
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ConcreteImpactNiagara, Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
			}

			if (bIsPlayerShot && Applied > 0.f)
			{
				if (APlayerController* PC = Cast<APlayerController>(InstigatorController))
				{
					if (AWarHud* Hud = Cast<AWarHud>(PC->GetHUD()))
					{
						Hud->TriggerHitmarker(bHeadshot);
					}
				}
			}

			OnHitTarget.Broadcast(Hit.GetActor(), bHeadshot, Applied > 0.f);
		}
	}

	OnAmmoChanged.Broadcast(ActiveSlotIndex, W.CurrentMag, W.ReserveAmmo);
	if (W.CurrentMag == 0 && W.ReserveAmmo > 0)
	{
		StartReload();
	}
	return true;
}

void UWarWeaponComponent::StartReload()
{
	if (!Loadout.IsValidIndex(ActiveSlotIndex) || bIsReloading) return;
	const FWarWeaponRuntime& W = Loadout[ActiveSlotIndex];
	if (W.CurrentMag >= W.Spec.MagSize || W.ReserveAmmo <= 0) return;

	bIsReloading = true;
	ReloadTimeRemaining = W.Spec.ReloadDuration;
	if (ReloadSound && GetOwner())
	{
		UGameplayStatics::PlaySoundAtLocation(this, ReloadSound, GetOwner()->GetActorLocation());
	}
}

void UWarWeaponComponent::FinishReload()
{
	bIsReloading = false;
	if (!Loadout.IsValidIndex(ActiveSlotIndex)) return;
	FWarWeaponRuntime& W = Loadout[ActiveSlotIndex];
	const int32 Needed = W.Spec.MagSize - W.CurrentMag;
	const int32 Taken = FMath::Min(Needed, W.ReserveAmmo);
	W.CurrentMag += Taken;
	W.ReserveAmmo -= Taken;
	OnAmmoChanged.Broadcast(ActiveSlotIndex, W.CurrentMag, W.ReserveAmmo);
}

void UWarWeaponComponent::ResupplyActiveWeapon(int32 MagazinesToAdd)
{
	if (!Loadout.IsValidIndex(ActiveSlotIndex)) return;
	FWarWeaponRuntime& W = Loadout[ActiveSlotIndex];
	W.ReserveAmmo = FMath::Min(W.Spec.MaxReserveAmmo, W.ReserveAmmo + W.Spec.MagSize * MagazinesToAdd);
	OnAmmoChanged.Broadcast(ActiveSlotIndex, W.CurrentMag, W.ReserveAmmo);
}

FWarWeaponRuntime UWarWeaponComponent::GetActiveWeapon() const
{
	return Loadout.IsValidIndex(ActiveSlotIndex) ? Loadout[ActiveSlotIndex] : FWarWeaponRuntime();
}
