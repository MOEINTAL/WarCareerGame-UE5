#include "EnemyAircraftActor.h"
#include "../../Core/WarCareerGameMode.h"
#include "../../AI/WarBattleEventSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

AEnemyAircraftActor::AEnemyAircraftActor()
{
	PrimaryActorTick.bCanEverTick = true;

	FuselageMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FuselageMesh"));
	RootComponent = FuselageMesh;
	FuselageMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AEnemyAircraftActor::BeginPlay()
{
	Super::BeginPlay();

	if (AircraftType == EEnemyAircraftType::Bomber)
	{
		MaxHealth = 260.f;
		CruiseSpeedCmPerSec = 4200.f;
	}
	else if (AircraftType == EEnemyAircraftType::AttackHelicopter)
	{
		MaxHealth = 160.f;
		CruiseSpeedCmPerSec = 2600.f;
	}
	else
	{
		MaxHealth = 135.f;
		CruiseSpeedCmPerSec = 7800.f;
	}

	Health = MaxHealth;
	OrbitAngleRad = FMath::FRandRange(0.f, UE_TWO_PI);
	BombTimer = FMath::FRandRange(4.f, BombDropIntervalSec);
}

void AEnemyAircraftActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsCrashing)
	{
		CrashVelocity.Z -= 1400.f * DeltaTime;
		const FVector NextLoc = GetActorLocation() + CrashVelocity * DeltaTime;
		SetActorLocation(NextLoc);
		AddActorLocalRotation(FRotator(-22.f * DeltaTime, 15.f * DeltaTime, 145.f * DeltaTime));

		if (NextLoc.Z <= DefendedSiteLocation.Z + 80.f)
		{
			DetonateOnGround();
		}
		return;
	}

	// Fly attack orbit over defended site
	const float AngularVel = CruiseSpeedCmPerSec / FMath::Max(2500.f, OrbitRadiusCm);
	OrbitAngleRad += AngularVel * DeltaTime;

	const float Altitude = (AircraftType == EEnemyAircraftType::AttackHelicopter)
		? 2400.f + FMath::Sin(OrbitAngleRad * 2.f) * 350.f
		: 5600.f + FMath::Sin(OrbitAngleRad * 1.5f) * 600.f;

	const FVector PrevLoc = GetActorLocation();
	const FVector TargetLoc(
		DefendedSiteLocation.X + FMath::Cos(OrbitAngleRad) * OrbitRadiusCm,
		DefendedSiteLocation.Y + FMath::Sin(OrbitAngleRad) * OrbitRadiusCm,
		DefendedSiteLocation.Z + Altitude
	);

	const FVector MoveDir = (TargetLoc - PrevLoc).GetSafeNormal();
	const FVector NewLoc = PrevLoc + MoveDir * CruiseSpeedCmPerSec * DeltaTime;
	CurrentVelocity = (NewLoc - PrevLoc) / FMath::Max(0.001f, DeltaTime);

	SetActorLocation(NewLoc);
	if (!MoveDir.IsNearlyZero())
	{
		const FRotator DesiredRot = MoveDir.Rotation();
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(DesiredRot.Pitch, DesiredRot.Yaw, -24.f), DeltaTime, 3.5f));
	}

	// Periodic bombing run against defended base/convoy
	BombTimer -= DeltaTime;
	if (BombTimer <= 0.f)
	{
		BombTimer = BombDropIntervalSec;
		DropBombAtDefendedSite();
	}
}

float AEnemyAircraftActor::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsCrashing || Health <= 0.f) return 0.f;

	Health = FMath::Max(0.f, Health - DamageAmount);

	if (!bSmoking && Health < MaxHealth * 0.55f)
	{
		bSmoking = true;
		if (EngineFireSmokeNiagara)
		{
			UNiagaraFunctionLibrary::SpawnSystemAttached(
				EngineFireSmokeNiagara,
				FuselageMesh,
				NAME_None,
				FVector::ZeroVector,
				FRotator::ZeroRotator,
				EAttachLocation::KeepRelativeOffset,
				true
			);
		}
	}

	if (Health <= 0.f)
	{
		BeginCrashSpiral(EventInstigator);
	}
	return DamageAmount;
}

void AEnemyAircraftActor::BeginCrashSpiral(AController* KillerController)
{
	bIsCrashing = true;
	CrashVelocity = CurrentVelocity * 0.65f + FVector(0.f, 0.f, -550.f);

	const bool bPlayerKill = KillerController && KillerController->IsPlayerController();
	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->NotifyEnemyEliminated(bPlayerKill, false);
	}
	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::KillConfirmed,
			GetActorLocation(),
			bPlayerKill ? TEXT("Player") : TEXT("Ally"),
			Callsign,
			FString::Printf(TEXT("%s shot down and spiraling!"), *Callsign)
		);
	}
	SetLifeSpan(10.f);
}

void AEnemyAircraftActor::DetonateOnGround()
{
	const FVector Loc = GetActorLocation();
	if (CrashExplosionNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, CrashExplosionNiagara, Loc, FRotator::ZeroRotator, FVector(2.2f));
	}
	if (CrashExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CrashExplosionSound, Loc);
	}
	UGameplayStatics::ApplyRadialDamage(this, 90.f, Loc, 1200.f, nullptr, TArray<AActor*>(), this);
	Destroy();
}

void AEnemyAircraftActor::DropBombAtDefendedSite()
{
	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		const FVector BombTarget = DefendedSiteLocation + FVector(
			FMath::FRandRange(-1800.f, 1800.f),
			FMath::FRandRange(-1800.f, 1800.f),
			0.f
		);
		GM->TriggerArtilleryStrikeAt(BombTarget);
	}
}
