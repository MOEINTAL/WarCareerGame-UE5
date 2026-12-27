#include "FighterJetPawn.h"
#include "FighterMissileActor.h"
#include "../AntiAircraft/EnemyAircraftActor.h"
#include "../../Core/WarCareerGameMode.h"
#include "../../AI/WarBattleEventSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"

AFighterJetPawn::AFighterJetPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	AirframeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AirframeMesh"));
	RootComponent = AirframeMesh;
	AirframeMesh->SetCollisionProfileName(TEXT("Pawn"));

	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(AirframeMesh);
	CockpitCamera->SetRelativeLocation(FVector(165.f, 0.f, 75.f));

	ChaseBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseBoom"));
	ChaseBoom->SetupAttachment(AirframeMesh);
	ChaseBoom->TargetArmLength = 1250.f;
	ChaseBoom->SocketOffset = FVector(0.f, 0.f, 220.f);
	ChaseBoom->bEnableCameraLag = true;
	ChaseBoom->CameraLagSpeed = 6.5f;
	ChaseBoom->bEnableCameraRotationLag = true;
	ChaseBoom->CameraRotationLagSpeed = 5.5f;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(ChaseBoom, USpringArmComponent::SocketName);

	MissileClass = AFighterMissileActor::StaticClass();
}

void AFighterJetPawn::BeginPlay()
{
	Super::BeginPlay();
	CockpitCamera->SetActive(bCockpitView);
	ChaseCamera->SetActive(!bCockpitView);
}

void AFighterJetPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bPilotEjected) return;

	CannonCooldown = FMath::Max(0.f, CannonCooldown - DeltaTime);
	FlareCooldown = FMath::Max(0.f, FlareCooldown - DeltaTime);

	// Afterburner fuel & speed target
	const bool bCanBurn = bAfterburnerActive && AfterburnerFuelNormalized > 0.02f && !bLandingGearDown;
	if (bCanBurn)
	{
		AfterburnerFuelNormalized = FMath::Max(0.f, AfterburnerFuelNormalized - 0.18f * DeltaTime);
	}
	else
	{
		AfterburnerFuelNormalized = FMath::Min(1.f, AfterburnerFuelNormalized + 0.08f * DeltaTime);
	}

	const float GearCap = bLandingGearDown ? 9000.f : MaxCruiseSpeedCmPerSec;
	const float DesiredSpeed = bCanBurn
		? AfterburnerSpeedCmPerSec
		: FMath::Lerp(MinSpeedCmPerSec, GearCap, ThrottleNormalized);
	CurrentSpeedCmPerSec = FMath::FInterpTo(CurrentSpeedCmPerSec, DesiredSpeed, DeltaTime, 2.2f);

	// 6-DOF arcade-sim flight rotation
	const FRotator DeltaRot(
		PitchInput * PitchRateDegPerSec * DeltaTime,
		YawInput * YawRateDegPerSec * DeltaTime,
		RollInput * RollRateDegPerSec * DeltaTime
	);
	AddActorLocalRotation(DeltaRot, false);

	// Subtle banked-turn yaw assist for intuitive dogfight feel
	const float BankRad = FMath::DegreesToRadians(GetActorRotation().Roll);
	AddActorWorldRotation(FRotator(0.f, FMath::Sin(BankRad) * 28.f * DeltaTime, 0.f));

	// Forward flight motion
	FHitResult MoveHit;
	AddActorWorldOffset(GetActorForwardVector() * CurrentSpeedCmPerSec * DeltaTime, true, &MoveHit);
	if (MoveHit.bBlockingHit && !bLandingGearDown)
	{
		// Ground/obstacle crash impact
		UGameplayStatics::ApplyDamage(this, 100.f, GetController(), this, nullptr);
	}

	// Dynamic speed FOV feel
	UCameraComponent* ActiveCam = bCockpitView ? CockpitCamera : ChaseCamera;
	if (ActiveCam)
	{
		const float TargetFov = bCanBurn ? 98.f : FMath::Lerp(74.f, 88.f, ThrottleNormalized);
		ActiveCam->SetFieldOfView(FMath::FInterpTo(ActiveCam->FieldOfView, TargetFov, DeltaTime, 4.5f));
	}

	// Weapons & lock-on acquisition
	UpdateTargetLock(DeltaTime);
	if (bFiringCannon && CannonCooldown <= 0.f)
	{
		FireCannonBurst();
	}

	// Decay transient mouse inputs
	PitchInput = FMath::FInterpTo(PitchInput, 0.f, DeltaTime, 8.f);
	YawInput = FMath::FInterpTo(YawInput, 0.f, DeltaTime, 8.f);
}

void AFighterJetPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AFighterJetPawn::InputThrottle);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AFighterJetPawn::InputRoll);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AFighterJetPawn::InputPitchMouse);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AFighterJetPawn::InputTurnMouse);

	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AFighterJetPawn::StartAfterburner);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AFighterJetPawn::StopAfterburner);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AFighterJetPawn::StartCannon);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &AFighterJetPawn::StopCannon);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Pressed, this, &AFighterJetPawn::FireLockedMissile);
	PlayerInputComponent->BindAction(TEXT("Weapon2"), IE_Pressed, this, &AFighterJetPawn::FireLockedMissile);
	PlayerInputComponent->BindAction(TEXT("Weapon3"), IE_Pressed, this, &AFighterJetPawn::DropGroundBomb);
	PlayerInputComponent->BindAction(TEXT("ThrowFrag"), IE_Pressed, this, &AFighterJetPawn::DeployFlares);
	PlayerInputComponent->BindAction(TEXT("ToggleCamera"), IE_Pressed, this, &AFighterJetPawn::ToggleCockpitChaseCamera);
	PlayerInputComponent->BindAction(TEXT("CrouchToggle"), IE_Pressed, this, &AFighterJetPawn::ToggleLandingGear);
	PlayerInputComponent->BindAction(TEXT("UseC4"), IE_Pressed, this, &AFighterJetPawn::EjectPilot);

	PlayerInputComponent->BindAction(TEXT("OrderMove"), IE_Pressed, this, &AFighterJetPawn::WingmanEngage);
	PlayerInputComponent->BindAction(TEXT("OrderHold"), IE_Pressed, this, &AFighterJetPawn::WingmanFormUp);
	PlayerInputComponent->BindAction(TEXT("OrderSuppress"), IE_Pressed, this, &AFighterJetPawn::WingmanCover);
}

void AFighterJetPawn::InputThrottle(float AxisVal)
{
	if (!FMath::IsNearlyZero(AxisVal))
	{
		ThrottleNormalized = FMath::Clamp(ThrottleNormalized + AxisVal * 0.65f * GetWorld()->GetDeltaSeconds(), 0.f, 1.f);
	}
}

void AFighterJetPawn::InputRoll(float AxisVal)
{
	RollInput = FMath::Clamp(AxisVal, -1.f, 1.f);
}

void AFighterJetPawn::InputPitchMouse(float AxisVal)
{
	if (!FMath::IsNearlyZero(AxisVal))
	{
		PitchInput = FMath::Clamp(PitchInput - AxisVal * 0.85f, -1.f, 1.f);
	}
}

void AFighterJetPawn::InputTurnMouse(float AxisVal)
{
	if (!FMath::IsNearlyZero(AxisVal))
	{
		YawInput = FMath::Clamp(YawInput + AxisVal * 0.65f, -1.f, 1.f);
	}
}

void AFighterJetPawn::ToggleCockpitChaseCamera()
{
	bCockpitView = !bCockpitView;
	CockpitCamera->SetActive(bCockpitView);
	ChaseCamera->SetActive(!bCockpitView);
}

void AFighterJetPawn::FireCannonBurst()
{
	if (CannonRounds <= 0) return;
	CannonRounds--;
	CannonCooldown = 0.065f;

	const FVector Origin = GetActorLocation() + GetActorForwardVector() * 480.f;
	const FVector Dir = FMath::VRandCone(GetActorForwardVector(), FMath::DegreesToRadians(0.7f));

	if (CannonSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CannonSound, Origin);
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Dir * 42000.f, ECC_Visibility, Params) && Hit.GetActor())
	{
		FPointDamageEvent Dmg(22.f, Hit, Dir, nullptr);
		Hit.GetActor()->TakeDamage(22.f, Dmg, GetController(), this);
	}
}

void AFighterJetPawn::UpdateTargetLock(float DeltaTime)
{
	AEnemyAircraftActor* Best = nullptr;
	float BestDot = 0.92f;
	const FVector MyLoc = GetActorLocation();
	const FVector Forward = GetActorForwardVector();

	for (TActorIterator<AEnemyAircraftActor> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive()) continue;
		const float Dist = FVector::Dist(MyLoc, It->GetActorLocation());
		if (Dist > 55000.f) continue;
		const float Dot = FVector::DotProduct(Forward, (It->GetActorLocation() - MyLoc).GetSafeNormal());
		if (Dot > BestDot)
		{
			BestDot = Dot;
			Best = *It;
		}
	}

	if (Best)
	{
		if (LockedAircraft.Get() != Best)
		{
			LockedAircraft = Best;
			MissileLockProgress = 0.f;
		}
		MissileLockProgress = FMath::Min(1.f, MissileLockProgress + DeltaTime * 0.85f);
	}
	else
	{
		LockedAircraft = nullptr;
		MissileLockProgress = FMath::Max(0.f, MissileLockProgress - DeltaTime * 1.5f);
	}
}

void AFighterJetPawn::FireLockedMissile()
{
	if (AirToAirMissiles <= 0 || !MissileClass) return;
	AirToAirMissiles--;

	const FVector SpawnLoc = GetActorLocation() + GetActorForwardVector() * 420.f - GetActorUpVector() * 90.f;
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;

	if (AFighterMissileActor* Missile = GetWorld()->SpawnActor<AFighterMissileActor>(MissileClass, SpawnLoc, GetActorRotation(), Params))
	{
		AActor* Target = (MissileLockProgress >= 1.f && LockedAircraft.IsValid()) ? LockedAircraft.Get() : nullptr;
		Missile->InitializeLaunch(GetActorForwardVector() * CurrentSpeedCmPerSec, Target, false);
	}
}

void AFighterJetPawn::DropGroundBomb()
{
	if (GroundBombs <= 0 || !MissileClass) return;
	GroundBombs--;

	const FVector SpawnLoc = GetActorLocation() - GetActorUpVector() * 140.f;
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;

	if (AFighterMissileActor* Bomb = GetWorld()->SpawnActor<AFighterMissileActor>(MissileClass, SpawnLoc, GetActorRotation(), Params))
	{
		Bomb->InitializeLaunch(GetActorForwardVector() * CurrentSpeedCmPerSec, nullptr, true);
	}
}

void AFighterJetPawn::DeployFlares()
{
	if (FlareCharges <= 0 || FlareCooldown > 0.f) return;
	FlareCharges--;
	FlareCooldown = 2.0f;

	if (FlareBurstNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FlareBurstNiagara, GetActorLocation() - GetActorForwardVector() * 350.f);
	}
}

void AFighterJetPawn::IssueWingmanOrder(EWingmanOrder Order)
{
	OnWingmanRadioOrder.Broadcast(Order);
	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::OrderIssued,
			GetActorLocation(),
			TEXT("LeadPilot"),
			TEXT("WingmanAI"),
			FString::Printf(TEXT("Wingman order issued: %d"), static_cast<int32>(Order))
		);
	}
}

void AFighterJetPawn::EjectPilot()
{
	if (bPilotEjected) return;
	bPilotEjected = true;
	OnPilotBailedOut.Broadcast(GetActorLocation());
	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->CompleteMission(false);
	}
}

float AFighterJetPawn::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (HullIntegrity <= 0.f) return 0.f;
	HullIntegrity = FMath::Max(0.f, HullIntegrity - DamageAmount);

	if (!bEngineOnFire && HullIntegrity <= 35.f)
	{
		bEngineOnFire = true;
		if (EngineFireNiagara)
		{
			UNiagaraFunctionLibrary::SpawnSystemAttached(
				EngineFireNiagara,
				AirframeMesh,
				NAME_None,
				FVector(-320.f, 0.f, 0.f),
				FRotator::ZeroRotator,
				EAttachLocation::KeepRelativeOffset,
				true
			);
		}
	}

	if (HullIntegrity <= 0.f)
	{
		EjectPilot();
	}
	return DamageAmount;
}
