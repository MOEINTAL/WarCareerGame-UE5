#include "AntiAircraftTurretPawn.h"
#include "EnemyAircraftActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"

AAntiAircraftTurretPawn::AAntiAircraftTurretPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	BaseRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BaseRoot"));
	RootComponent = BaseRoot;

	TurretYawMount = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TurretYawMount"));
	TurretYawMount->SetupAttachment(BaseRoot);

	GunPitchBarrels = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunPitchBarrels"));
	GunPitchBarrels->SetupAttachment(TurretYawMount);
	GunPitchBarrels->SetRelativeLocation(FVector(0.f, 0.f, 120.f));

	GunnerCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("GunnerCamera"));
	GunnerCamera->SetupAttachment(GunPitchBarrels);
	GunnerCamera->SetRelativeLocation(FVector(-65.f, 0.f, 55.f));
}

void AAntiAircraftTurretPawn::BeginPlay()
{
	Super::BeginPlay();
	CurrentYaw = GetActorRotation().Yaw;
}

void AAntiAircraftTurretPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	FireCooldown = FMath::Max(0.f, FireCooldown - DeltaTime);

	// Reload timer
	if (ReloadTimer > 0.f)
	{
		ReloadTimer -= DeltaTime;
		if (ReloadTimer <= 0.f)
		{
			if (ActiveWeapon == EAAWeaponSystem::TwinAutocannon) AutocannonBeltAmmo = 120;
			else if (ActiveWeapon == EAAWeaponSystem::HeavyFlakCannon) FlakShells = 32;
		}
	}

	// Barrel cooling
	const float CoolRate = bOverheated ? 0.24f : 0.34f;
	BarrelHeatNormalized = FMath::Max(0.f, BarrelHeatNormalized - CoolRate * DeltaTime);
	if (bOverheated && BarrelHeatNormalized <= 0.25f)
	{
		bOverheated = false;
	}

	// Zoom FOV interpolation
	const float TargetFov = bZoomed ? 40.f : 76.f;
	GunnerCamera->SetFieldOfView(FMath::FInterpTo(GunnerCamera->FieldOfView, TargetFov, DeltaTime, 10.f));

	if (ActiveWeapon == EAAWeaponSystem::ShoulderSAM)
	{
		UpdateMissileLock(DeltaTime);
	}
	else
	{
		MissileLockProgress = 0.f;
	}

	if (bFiring && ReloadTimer <= 0.f && FireCooldown <= 0.f)
	{
		if (ActiveWeapon == EAAWeaponSystem::TwinAutocannon) FireAutocannon();
		else if (ActiveWeapon == EAAWeaponSystem::HeavyFlakCannon) FireFlakAirburst();
		else if (ActiveWeapon == EAAWeaponSystem::ShoulderSAM) FireLockedSAM();
	}
}

void AAntiAircraftTurretPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AAntiAircraftTurretPawn::TurnTurret);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AAntiAircraftTurretPawn::ElevateTurret);

	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AAntiAircraftTurretPawn::StartFire);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &AAntiAircraftTurretPawn::StopFire);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Pressed, this, &AAntiAircraftTurretPawn::StartZoom);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Released, this, &AAntiAircraftTurretPawn::StopZoom);
	PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AAntiAircraftTurretPawn::ReloadActiveSystem);
	PlayerInputComponent->BindAction(TEXT("ToggleCamera"), IE_Pressed, this, &AAntiAircraftTurretPawn::ToggleRadar);

	PlayerInputComponent->BindAction(TEXT("Weapon1"), IE_Pressed, this, &AAntiAircraftTurretPawn::SelectAutocannon);
	PlayerInputComponent->BindAction(TEXT("Weapon2"), IE_Pressed, this, &AAntiAircraftTurretPawn::SelectFlak);
	PlayerInputComponent->BindAction(TEXT("Weapon3"), IE_Pressed, this, &AAntiAircraftTurretPawn::SelectSAM);
}

void AAntiAircraftTurretPawn::TurnTurret(float AxisVal)
{
	if (FMath::IsNearlyZero(AxisVal)) return;
	const float ZoomMult = bZoomed ? 0.45f : 1.0f;
	CurrentYaw += AxisVal * YawTurnRateDegPerSec * ZoomMult * GetWorld()->GetDeltaSeconds();
	TurretYawMount->SetRelativeRotation(FRotator(0.f, CurrentYaw, 0.f));
}

void AAntiAircraftTurretPawn::ElevateTurret(float AxisVal)
{
	if (FMath::IsNearlyZero(AxisVal)) return;
	const float ZoomMult = bZoomed ? 0.45f : 1.0f;
	CurrentPitch = FMath::Clamp(
		CurrentPitch - AxisVal * YawTurnRateDegPerSec * 0.85f * ZoomMult * GetWorld()->GetDeltaSeconds(),
		PitchMinDeg,
		PitchMaxDeg
	);
	GunPitchBarrels->SetRelativeRotation(FRotator(CurrentPitch, 0.f, 0.f));
}

void AAntiAircraftTurretPawn::StartFire() { bFiring = true; }
void AAntiAircraftTurretPawn::StopFire() { bFiring = false; }
void AAntiAircraftTurretPawn::StartZoom() { bZoomed = true; }
void AAntiAircraftTurretPawn::StopZoom() { bZoomed = false; }
void AAntiAircraftTurretPawn::ToggleRadar() { bRadarOverlayOpen = !bRadarOverlayOpen; }

void AAntiAircraftTurretPawn::SelectWeaponSystem(EAAWeaponSystem NewWeapon)
{
	ActiveWeapon = NewWeapon;
	ReloadTimer = 0.f;
}

void AAntiAircraftTurretPawn::ReloadActiveSystem()
{
	if (ReloadTimer > 0.f) return;
	ReloadTimer = (ActiveWeapon == EAAWeaponSystem::TwinAutocannon) ? 2.4f : 1.8f;
}

void AAntiAircraftTurretPawn::FireAutocannon()
{
	if (bOverheated || AutocannonBeltAmmo <= 0)
	{
		if (AutocannonBeltAmmo <= 0) ReloadActiveSystem();
		return;
	}

	AutocannonBeltAmmo--;
	FireCooldown = 0.095f;
	BarrelHeatNormalized = FMath::Min(1.f, BarrelHeatNormalized + 0.045f);
	if (BarrelHeatNormalized >= 1.f) bOverheated = true;

	const FVector LateralOffset = GunnerCamera->GetRightVector() * (bLeftBarrelNext ? -32.f : 32.f);
	bLeftBarrelNext = !bLeftBarrelNext;

	const FVector Origin = GunnerCamera->GetComponentLocation() + GunnerCamera->GetForwardVector() * 140.f + LateralOffset;
	const FVector Dir = FMath::VRandCone(GunnerCamera->GetForwardVector(), FMath::DegreesToRadians(0.85f));

	if (MuzzleFlashNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, MuzzleFlashNiagara, Origin, Dir.Rotation());
	}
	if (AutocannonSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AutocannonSound, Origin);
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Dir * RadarRangeCm, ECC_Visibility, Params) && Hit.GetActor())
	{
		FPointDamageEvent Dmg(26.f, Hit, Dir, nullptr);
		Hit.GetActor()->TakeDamage(26.f, Dmg, GetController(), this);
	}
}

void AAntiAircraftTurretPawn::FireFlakAirburst()
{
	if (FlakShells <= 0)
	{
		ReloadActiveSystem();
		return;
	}

	FlakShells--;
	FireCooldown = 0.72f;
	BarrelHeatNormalized = FMath::Min(1.f, BarrelHeatNormalized + 0.16f);

	const FVector Origin = GunnerCamera->GetComponentLocation() + GunnerCamera->GetForwardVector() * 160.f;
	const FVector Dir = GunnerCamera->GetForwardVector();

	if (FlakBoomSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FlakBoomSound, Origin);
	}

	// Proximity fuse airburst near closest aircraft along aim ray
	FVector BurstPos = Origin + Dir * 12000.f;
	float BestAlong = 12000.f;

	for (TActorIterator<AEnemyAircraftActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive()) continue;
		const FVector ToAir = It->GetActorLocation() - Origin;
		const float Proj = FVector::DotProduct(ToAir, Dir);
		if (Proj > 1500.f && Proj < RadarRangeCm)
		{
			const FVector ClosestPt = Origin + Dir * Proj;
			if (FVector::Dist(ClosestPt, It->GetActorLocation()) < 1600.f && Proj < BestAlong)
			{
				BestAlong = Proj;
				BurstPos = ClosestPt;
			}
		}
	}

	if (FlakAirburstNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FlakAirburstNiagara, BurstPos);
	}

	UGameplayStatics::ApplyRadialDamage(this, 105.f, BurstPos, 1750.f, nullptr, TArray<AActor*>(), this, GetController());
}

void AAntiAircraftTurretPawn::UpdateMissileLock(float DeltaTime)
{
	AEnemyAircraftActor* BestCandidate = nullptr;
	float BestDot = 0.94f; // ~20 deg lock cone

	const FVector CamLoc = GunnerCamera->GetComponentLocation();
	const FVector CamDir = GunnerCamera->GetForwardVector();

	for (TActorIterator<AEnemyAircraftActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive()) continue;
		const FVector ToAir = (It->GetActorLocation() - CamLoc).GetSafeNormal();
		const float Dot = FVector::DotProduct(CamDir, ToAir);
		if (Dot > BestDot && FVector::Dist(CamLoc, It->GetActorLocation()) < RadarRangeCm)
		{
			BestDot = Dot;
			BestCandidate = *It;
		}
	}

	if (BestCandidate)
	{
		if (LockedTarget.Get() != BestCandidate)
		{
			LockedTarget = BestCandidate;
			MissileLockProgress = 0.f;
		}
		MissileLockProgress = FMath::Min(1.f, MissileLockProgress + DeltaTime * 0.72f);
	}
	else
	{
		LockedTarget = nullptr;
		MissileLockProgress = FMath::Max(0.f, MissileLockProgress - DeltaTime * 1.4f);
	}
}

void AAntiAircraftTurretPawn::FireLockedSAM()
{
	if (SamMissiles <= 0 || MissileLockProgress < 1.f || !LockedTarget.IsValid())
	{
		return;
	}

	SamMissiles--;
	FireCooldown = 1.6f;
	MissileLockProgress = 0.f;

	if (FlakAirburstNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FlakAirburstNiagara, LockedTarget->GetActorLocation(), FRotator::ZeroRotator, FVector(1.8f));
	}
	UGameplayStatics::ApplyDamage(LockedTarget.Get(), 195.f, GetController(), this, nullptr);
}

TArray<FAARadarContact> AAntiAircraftTurretPawn::ScanRadarContacts() const
{
	TArray<FAARadarContact> Results;
	if (!GetWorld()) return Results;

	const FVector MyLoc = GetActorLocation();
	for (TActorIterator<AEnemyAircraftActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive()) continue;
		const float Dist = FVector::Dist(MyLoc, It->GetActorLocation());
		if (Dist <= RadarRangeCm)
		{
			FAARadarContact Contact;
			Contact.Aircraft = *It;
			Contact.WorldLocation = It->GetActorLocation();
			Contact.Velocity = It->CurrentVelocity;
			Contact.DistanceMeters = Dist / 100.f;
			Contact.BearingDegrees = (It->GetActorLocation() - MyLoc).Rotation().Yaw;
			Results.Add(Contact);
		}
	}
	return Results;
}

FVector AAntiAircraftTurretPawn::ComputeTargetLeadPoint(const AEnemyAircraftActor* Target) const
{
	if (!Target) return FVector::ZeroVector;
	const float Dist = FVector::Dist(GunnerCamera->GetComponentLocation(), Target->GetActorLocation());
	const float TimeOfFlight = Dist / FMath::Max(5000.f, AutocannonProjectileSpeedCm);
	return Target->GetActorLocation() + Target->CurrentVelocity * TimeOfFlight;
}

void AAntiAircraftTurretPawn::ApplyCareerUpgrades(int32 GunnerLevel)
{
	YawTurnRateDegPerSec = 78.f + GunnerLevel * 8.f;
	RadarRangeCm = 48000.f + GunnerLevel * 6000.f;
	SamMissiles = 6 + GunnerLevel * 2;
}
