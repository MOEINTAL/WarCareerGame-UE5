#include "WarSoldierBase.h"
#include "WarAIController.h"
#include "BehaviorTreeBrainComponent.h"
#include "HttpAgentBrainComponent.h"
#include "WarBattleEventSubsystem.h"
#include "../Core/WarCareerGameMode.h"
#include "../Infantry/InfantryCharacter.h"
#include "../Infantry/WarWeaponComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"

AWarSoldierBase::AWarSoldierBase()
{
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = AWarAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCharacterMovement()->MaxWalkSpeed = 430.f;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;

	// Visible 3D tactical silhouette so Alpha Squad & hostiles are immediately readable in combat
	SoldierBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SoldierBodyMesh"));
	SoldierBodyMesh->SetupAttachment(RootComponent);
	SoldierBodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -15.f));
	SoldierBodyMesh->SetRelativeScale3d(FVector(0.48f, 0.54f, 1.35f));
	SoldierBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SoldierHelmetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SoldierHelmetMesh"));
	SoldierHelmetMesh->SetupAttachment(RootComponent);
	SoldierHelmetMesh->SetRelativeLocation(FVector(0.f, 0.f, 68.f));
	SoldierHelmetMesh->SetRelativeScale3d(FVector(0.32f, 0.32f, 0.32f));
	SoldierHelmetMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SoldierRifleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SoldierRifleMesh"));
	SoldierRifleMesh->SetupAttachment(RootComponent);
	SoldierRifleMesh->SetRelativeLocation(FVector(42.f, 16.f, 22.f));
	SoldierRifleMesh->SetRelativeScale3d(FVector(0.85f, 0.08f, 0.11f));
	SoldierRifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		SoldierBodyMesh->SetStaticMesh(CubeMesh.Object);
		SoldierRifleMesh->SetStaticMesh(CubeMesh.Object);
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		SoldierHelmetMesh->SetStaticMesh(SphereMesh.Object);
	}

	BehaviorTreeBrain = CreateDefaultSubobject<UBehaviorTreeBrainComponent>(TEXT("BehaviorTreeBrain"));
	ExternalHttpBrain = CreateDefaultSubobject<UHttpAgentBrainComponent>(TEXT("ExternalHttpBrain"));
	WeaponComponent = CreateDefaultSubobject<UWarWeaponComponent>(TEXT("WeaponComponent"));
}

void AWarSoldierBase::BeginPlay()
{
	Super::BeginPlay();

	if (SoldierRole == EWarSoldierRole::EnemyHeavyGunner) MaxHealth = 165.f;
	else if (SoldierRole == EWarSoldierRole::EnemyOfficer) MaxHealth = 180.f;
	else if (Team == EWarTeam::Ally) MaxHealth = 145.f;

	Health = MaxHealth;
	DecisionTimer = FMath::FRandRange(0.1f, BrainDecisionIntervalSeconds);
}

IWarAgentBrain* AWarSoldierBase::GetActiveBrain() const
{
	if (UWarBattleEventSubsystem* Bus = GetWorld() ? GetWorld()->GetSubsystem<UWarBattleEventSubsystem>() : nullptr)
	{
		if (Bus->AreExternalAIAgentsEnabled() && ExternalHttpBrain)
		{
			return ExternalHttpBrain;
		}
	}
	return BehaviorTreeBrain;
}

void AWarSoldierBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bAlive) return;

	FireTimer = FMath::Max(0.f, FireTimer - DeltaTime);
	DecisionTimer -= DeltaTime;

	IWarAgentBrain* Brain = GetActiveBrain();
	if (!Brain) return;

	if (DecisionTimer <= 0.f)
	{
		DecisionTimer = BrainDecisionIntervalSeconds + FMath::FRandRange(-0.05f, 0.08f);
		Brain->RequestDecision(GatherWorldState());
	}

	ExecuteCurrentAction(DeltaTime, Brain->GetLatestAction());
}

FWarWorldStateSnapshot AWarSoldierBase::GatherWorldState() const
{
	FWarWorldStateSnapshot Snap;
	Snap.AgentId = GetName();
	Snap.AgentName = Callsign;
	Snap.Team = Team;
	Snap.Role = SoldierRole;
	Snap.SelfLocation = GetActorLocation();
	Snap.Health = Health;
	Snap.MaxHealth = MaxHealth;
	Snap.AmmoInMag = WeaponComponent ? WeaponComponent->GetActiveWeapon().CurrentMag : 30;
	Snap.bInCover = bInCover;
	Snap.Morale = Morale;

	UWorld* World = GetWorld();
	if (!World) return Snap;

	const FVector MyEye = GetActorLocation() + FVector(0.f, 0.f, 70.f);
	FCollisionQueryParams LineParams;
	LineParams.AddIgnoredActor(this);

	// Perceive other AI soldiers
	for (TActorIterator<AWarSoldierBase> It(World); It; ++It)
	{
		AWarSoldierBase* Other = *It;
		if (!Other || Other == this || !Other->bAlive) continue;

		const float Dist = FVector::Dist(GetActorLocation(), Other->GetActorLocation());
		if (Dist > 6000.f) continue;

		FWarVisibleUnitSummary Sum;
		Sum.UnitId = Other->GetName();
		Sum.Team = Other->Team;
		Sum.Role = Other->SoldierRole;
		Sum.Location = Other->GetActorLocation();
		Sum.DistanceCm = Dist;
		Sum.Health = Other->Health;

		if (Other->Team != Team)
		{
			FHitResult Hit;
			const FVector OtherEye = Other->GetActorLocation() + FVector(0.f, 0.f, 70.f);
			if (!World->LineTraceSingleByChannel(Hit, MyEye, OtherEye, ECC_Visibility, LineParams) || Hit.GetActor() == Other)
			{
				Snap.VisibleEnemies.Add(Sum);
			}
		}
		else
		{
			Snap.VisibleAllies.Add(Sum);
		}
	}

	// Perceive the player character
	if (AInfantryCharacter* Player = Cast<AInfantryCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		if (Player->Health > 0.f)
		{
			const float Dist = FVector::Dist(GetActorLocation(), Player->GetActorLocation());
			if (Dist < 5800.f)
			{
				FWarVisibleUnitSummary PSum;
				PSum.UnitId = TEXT("Player");
				PSum.Team = EWarTeam::Ally;
				PSum.Role = EWarSoldierRole::Rifleman;
				PSum.Location = Player->GetActorLocation();
				PSum.DistanceCm = Dist;
				PSum.Health = Player->Health;

				if (Team == EWarTeam::Enemy)
				{
					Snap.VisibleEnemies.Add(PSum);
				}
				else
				{
					Snap.VisibleAllies.Add(PSum);
				}
			}
		}
	}

	Snap.VisibleEnemies.Sort([](const FWarVisibleUnitSummary& A, const FWarVisibleUnitSummary& B)
	{
		return A.DistanceCm < B.DistanceCm;
	});

	if (UWarBattleEventSubsystem* Bus = World->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Snap.CurrentOrder = Bus->ActiveSquadOrder;
		Snap.OrderTargetLocation = Bus->ActiveOrderLocation;
	}

	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		Snap.MissionStage = GM->CurrentMissionStage;
		Snap.MissionGoalLocation = GM->GetActiveObjectiveLocation();
	}

	return Snap;
}

void AWarSoldierBase::ExecuteCurrentAction(float DeltaTime, const FWarAgentAction& Action)
{
	AWarAIController* AICtrl = Cast<AWarAIController>(GetController());

	if (Action.ActionType == EWarAgentActionType::Move ||
		Action.ActionType == EWarAgentActionType::TakeCover ||
		Action.ActionType == EWarAgentActionType::Retreat)
	{
		bInCover = false;
		if (AICtrl && !Action.TargetLocation.IsNearlyZero())
		{
			AICtrl->MoveToTacticalLocation(Action.TargetLocation);
		}
		if (Action.ActionType != EWarAgentActionType::Move &&
			FVector::Dist2D(GetActorLocation(), Action.TargetLocation) < 160.f)
		{
			bInCover = true;
			Crouch();
		}
		else
		{
			UnCrouch();
		}
	}
	else if (Action.ActionType == EWarAgentActionType::Shoot)
	{
		if (AICtrl) AICtrl->StopMovement();

		const FVector ToTarget = (Action.TargetLocation - GetActorLocation()).GetSafeNormal();
		const FRotator LookRot = ToTarget.Rotation();
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, LookRot.Yaw, 0.f), DeltaTime, 10.f));

		if (FireTimer <= 0.f && WeaponComponent)
		{
			FireTimer = (SoldierRole == EWarSoldierRole::EnemyHeavyGunner) ? 0.18f : FMath::FRandRange(0.36f, 0.62f);
			float DummyRecoil = 0.f;
			const FVector MuzzleOrigin = GetActorLocation() + FVector(0.f, 0.f, 62.f) + GetActorForwardVector() * 45.f;
			WeaponComponent->TryFire(MuzzleOrigin, ToTarget, false, DummyRecoil);
		}
	}
	else if (Action.ActionType == EWarAgentActionType::HealAlly)
	{
		if (AICtrl) AICtrl->MoveToTacticalLocation(Action.TargetLocation);
		if (FVector::Dist2D(GetActorLocation(), Action.TargetLocation) < 280.f)
		{
			for (TActorIterator<AWarSoldierBase> It(GetWorld()); It; ++It)
			{
				if (It->GetName() == Action.TargetUnitId && It->bAlive)
				{
					It->HealSoldier(35.f * DeltaTime);
					break;
				}
			}
		}
	}
}

void AWarSoldierBase::HealSoldier(float Amount)
{
	if (!bAlive) return;
	Health = FMath::Min(MaxHealth, Health + Amount);
}

float AWarSoldierBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!bAlive) return 0.f;

	const float CoverMult = bInCover ? 0.5f : 1.0f;
	const float ActualDamage = DamageAmount * CoverMult;
	Health = FMath::Max(0.f, Health - ActualDamage);
	Morale = FMath::Max(15.f, Morale - ActualDamage * 0.35f);

	bool bHeadshot = false;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent* PointEvt = static_cast<const FPointDamageEvent*>(&DamageEvent);
		bHeadshot = PointEvt->HitInfo.BoneName == FName(TEXT("head"));
	}

	if (Health <= 0.f)
	{
		HandleDeath(EventInstigator, bHeadshot);
	}
	return ActualDamage;
}

void AWarSoldierBase::HandleDeath(AController* KillerController, bool bWasHeadshot)
{
	bAlive = false;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	if (GetMesh())
	{
		GetMesh()->SetSimulatePhysics(true);
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
	}

	const bool bKilledByPlayer = KillerController && KillerController->IsPlayerController();

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			Team == EWarTeam::Enemy ? EWarBattleEventType::KillConfirmed : EWarBattleEventType::AllyDown,
			GetActorLocation(),
			bKilledByPlayer ? TEXT("Player") : TEXT("SquadAI"),
			Callsign,
			FString::Printf(TEXT("%s neutralized"), *Callsign)
		);
	}

	if (Team == EWarTeam::Enemy)
	{
		if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GM->NotifyEnemyEliminated(bKilledByPlayer, bWasHeadshot);
		}
	}

	SetLifeSpan(14.f);
}
