#include "WarProjectile.h"
#include "../AI/WarBattleEventSubsystem.h"
#include "../Core/WarCareerGameMode.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"

AWarProjectile::AWarProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(12.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Projectile"));
	RootComponent = CollisionSphere;

	OrdnanceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrdnanceMesh"));
	OrdnanceMesh->SetupAttachment(CollisionSphere);
	OrdnanceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->InitialSpeed = 1900.f;
	ProjectileMovement->MaxSpeed = 2400.f;
	ProjectileMovement->bShouldBounce = true;
	ProjectileMovement->Bounciness = 0.35f;
	ProjectileMovement->Friction = 0.45f;
	ProjectileMovement->ProjectileGravityScale = 1.15f;
	ProjectileMovement->OnProjectileStop.AddDynamic(this, &AWarProjectile::OnProjectileStop);
}

void AWarProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (OrdnanceType == EWarOrdnanceType::C4BreachCharge)
	{
		ProjectileMovement->bShouldBounce = false;
		ProjectileMovement->InitialSpeed = 1250.f;
		// C4 waits for remote detonation via InfantryCharacter::UseC4
	}
	else
	{
		FTimerHandle FuseHandle;
		GetWorldTimerManager().SetTimer(FuseHandle, this, &AWarProjectile::Detonate, FuseTimeSeconds, false);
	}
}

void AWarProjectile::OnProjectileStop(const FHitResult& ImpactResult)
{
	if (OrdnanceType == EWarOrdnanceType::C4BreachCharge && ImpactResult.GetActor())
	{
		AttachToActor(ImpactResult.GetActor(), FAttachmentTransformRules::KeepWorldTransform);
	}
}

void AWarProjectile::Detonate()
{
	if (bHasDetonated) return;
	bHasDetonated = true;

	const FVector Loc = GetActorLocation();

	if (OrdnanceType == EWarOrdnanceType::SmokeGrenade)
	{
		if (SmokeScreenNiagara)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SmokeScreenNiagara, Loc);
		}
		Destroy();
		return;
	}

	// Frag or C4 explosion
	const float PowerScale = (OrdnanceType == EWarOrdnanceType::C4BreachCharge) ? 1.55f : 1.0f;
	if (ExplosionNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ExplosionNiagara, Loc, FRotator::ZeroRotator, FVector(PowerScale));
	}
	if (DetonationSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DetonationSound, Loc);
	}
	if (CraterDecalMaterial)
	{
		UGameplayStatics::SpawnDecalAtLocation(
			this,
			CraterDecalMaterial,
			FVector(240.f * PowerScale, 240.f * PowerScale, 80.f),
			Loc,
			FRotator(-90.f, FMath::FRandRange(0.f, 360.f), 0.f),
			0.f // Persistent crater on the battlefield
		);
	}

	UGameplayStatics::ApplyRadialDamageWithFalloff(
		this,
		MaxBlastDamage * PowerScale,
		20.f,
		Loc + FVector(0.f, 0.f, 35.f),
		220.f,
		BlastRadiusCm * PowerScale,
		1.0f,
		nullptr,
		TArray<AActor*>(),
		this,
		GetInstigatorController()
	);

	// Check barricade breach proximity
	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		if (FVector::Dist(Loc, GM->BarricadeWorldLocation) < BlastRadiusCm * PowerScale)
		{
			GM->NotifyBarricadeBreached(GM->BarricadeWorldLocation);
		}
	}

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::Explosion,
			Loc,
			GetName(),
			TEXT(""),
			OrdnanceType == EWarOrdnanceType::C4BreachCharge ? TEXT("C4 breach detonation") : TEXT("Frag grenade detonation")
		);
	}

	Destroy();
}
