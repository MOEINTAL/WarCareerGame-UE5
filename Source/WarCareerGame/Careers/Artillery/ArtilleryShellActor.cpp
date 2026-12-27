#include "ArtilleryShellActor.h"
#include "ArtilleryHowitzerPawn.h"
#include "../../AI/WarBattleEventSubsystem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"

AArtilleryShellActor::AArtilleryShellActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(18.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Projectile"));
	RootComponent = CollisionSphere;

	ShellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShellMesh"));
	ShellMesh->SetupAttachment(CollisionSphere);
	ShellMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 1.0f;
	ProjectileMovement->OnProjectileStop.AddDynamic(this, &AArtilleryShellActor::OnShellImpact);

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(RootComponent);
	FollowCamera->SetRelativeLocation(FVector(-420.f, 0.f, 110.f));
	FollowCamera->SetRelativeRotation(FRotator(-8.f, 0.f, 0.f));

	FlareLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FlareLight"));
	FlareLight->SetupAttachment(RootComponent);
	FlareLight->SetIntensity(0.f);
	FlareLight->SetAttenuationRadius(12000.f);
	FlareLight->SetLightColor(FLinearColor(1.0f, 0.92f, 0.72f));
}

void AArtilleryShellActor::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(26.f);
}

void AArtilleryShellActor::LaunchWithVelocity(const FVector& InitialVelocity)
{
	ProjectileMovement->Velocity = InitialVelocity;
}

void AArtilleryShellActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bImpacted) return;

	// Subtle battlefield wind drift on ballistic arc
	if (!bFlareDeployed)
	{
		ProjectileMovement->Velocity += WindAccelerationCm * DeltaTime;
	}

	// Night Illumination Flare deploys parachute near apex descending phase
	if (ShellType == EArtilleryShellType::IlluminationFlare && !bFlareDeployed && ProjectileMovement->Velocity.Z < -120.f)
	{
		DeployIlluminationParachute();
	}
}

void AArtilleryShellActor::DeployIlluminationParachute()
{
	bFlareDeployed = true;
	ProjectileMovement->ProjectileGravityScale = 0.04f;
	ProjectileMovement->Velocity = FVector(WindAccelerationCm.X * 1.5f, WindAccelerationCm.Y * 1.5f, -260.f);
	FlareLight->SetIntensity(450000.f);

	if (FiringBattery.IsValid())
	{
		FiringBattery->NotifyShellImpact(GetActorLocation(), ShellType);
	}
	ReturnCameraToBattery();
}

void AArtilleryShellActor::OnShellImpact(const FHitResult& ImpactResult)
{
	if (bImpacted) return;
	bImpacted = true;

	const FVector Loc = ImpactResult.ImpactPoint.IsNearlyZero() ? GetActorLocation() : FVector(ImpactResult.ImpactPoint);

	if (ShellType == EArtilleryShellType::HighExplosive)
	{
		if (MassiveExplosionNiagara)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, MassiveExplosionNiagara, Loc, FRotator::ZeroRotator, FVector(2.4f));
		}
		if (ImpactBoomSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, ImpactBoomSound, Loc);
		}
		if (CraterDecalMaterial)
		{
			UGameplayStatics::SpawnDecalAtLocation(
				this,
				CraterDecalMaterial,
				FVector(520.f, 520.f, 120.f),
				Loc,
				FRotator(-90.f, FMath::FRandRange(0.f, 360.f), 0.f),
				0.f
			);
		}

		UGameplayStatics::ApplyRadialDamageWithFalloff(
			this,
			BlastDamage,
			35.f,
			Loc + FVector(0.f, 0.f, 50.f),
			450.f,
			BlastRadiusCm,
			1.0f,
			nullptr,
			TArray<AActor*>(),
			this,
			GetInstigatorController()
		);
	}
	else if (ShellType == EArtilleryShellType::SmokeScreen)
	{
		if (SmokeBarrageNiagara)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SmokeBarrageNiagara, Loc, FRotator::ZeroRotator, FVector(2.8f));
		}
	}

	if (FiringBattery.IsValid())
	{
		FiringBattery->NotifyShellImpact(Loc, ShellType);
	}

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::Explosion,
			Loc,
			TEXT("ArtilleryBattery"),
			TEXT(""),
			TEXT("155mm artillery impact on target grid")
		);
	}

	// Hold impact view briefly so player sees massive fire & smoke before returning to howitzer
	FTimerHandle CamHandle;
	GetWorldTimerManager().SetTimer(CamHandle, this, &AArtilleryShellActor::ReturnCameraToBattery, 1.45f, false);
	SetLifeSpan(2.2f);
}

void AArtilleryShellActor::ReturnCameraToBattery()
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (FiringBattery.IsValid())
		{
			PC->SetViewTargetWithBlend(FiringBattery.Get(), 0.45f);
		}
	}
}
