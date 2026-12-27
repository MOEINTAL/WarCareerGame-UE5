#include "FighterMissileActor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

AFighterMissileActor::AFighterMissileActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(24.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Projectile"));
	CollisionSphere->OnComponentHit.AddDynamic(this, &AFighterMissileActor::OnMissileHit);
	RootComponent = CollisionSphere;

	MissileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MissileMesh"));
	MissileMesh->SetupAttachment(CollisionSphere);
	MissileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFighterMissileActor::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(14.f);

	if (SmokeTrailNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			SmokeTrailNiagara,
			MissileMesh,
			NAME_None,
			FVector(-80.f, 0.f, 0.f),
			FRotator::ZeroRotator,
			EAttachLocation::KeepRelativeOffset,
			true
		);
	}
}

void AFighterMissileActor::InitializeLaunch(const FVector& InitialVelocity, AActor* TargetActor, bool bDropAsBomb)
{
	bIsGroundBomb = bDropAsBomb;
	HomingTarget = TargetActor;
	CurrentVelocity = bIsGroundBomb
		? InitialVelocity
		: InitialVelocity.GetSafeNormal() * FMath::Max(SpeedCmPerSec, InitialVelocity.Size() + 8000.f);
}

void AFighterMissileActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDetonated) return;

	if (bIsGroundBomb)
	{
		CurrentVelocity.Z -= 980.f * DeltaTime;
	}
	else if (HomingTarget.IsValid())
	{
		const FVector ToTarget = HomingTarget->GetActorLocation() - GetActorLocation();
		if (ToTarget.Size() <= ProximityFuseCm)
		{
			Detonate();
			return;
		}
		const FRotator CurrentRot = CurrentVelocity.Rotation();
		const FRotator DesiredRot = ToTarget.Rotation();
		const FRotator NewRot = FMath::RInterpConstantTo(CurrentRot, DesiredRot, DeltaTime, HomingTurnRateDegPerSec);
		CurrentVelocity = NewRot.Vector() * SpeedCmPerSec;
	}

	FHitResult Hit;
	SetActorLocation(GetActorLocation() + CurrentVelocity * DeltaTime, true, &Hit);
	SetActorRotation(CurrentVelocity.Rotation());

	if (Hit.bBlockingHit)
	{
		Detonate();
	}
}

void AFighterMissileActor::OnMissileHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && OtherActor != GetOwner())
	{
		Detonate();
	}
}

void AFighterMissileActor::Detonate()
{
	if (bDetonated) return;
	bDetonated = true;

	const FVector Loc = GetActorLocation();
	if (ImpactExplosionNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactExplosionNiagara, Loc, FRotator::ZeroRotator, FVector(2.0f));
	}
	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, Loc);
	}

	UGameplayStatics::ApplyRadialDamageWithFalloff(
		this,
		BlastDamage,
		30.f,
		Loc,
		350.f,
		BlastRadiusCm,
		1.0f,
		nullptr,
		TArray<AActor*>(),
		this,
		GetInstigatorController()
	);

	Destroy();
}
