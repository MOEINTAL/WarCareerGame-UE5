#include "WarCareerGameMode.h"
#include "WarCareerSaveGame.h"
#include "../Infantry/InfantryCharacter.h"
#include "../Careers/AntiAircraft/AntiAircraftTurretPawn.h"
#include "../Careers/Artillery/ArtilleryHowitzerPawn.h"
#include "../Careers/Fighter/FighterJetPawn.h"
#include "../AI/WarBattleEventSubsystem.h"
#include "../WarCareerGame.h"
#include "../UI/WarHud.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"

AWarCareerGameMode::AWarCareerGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AInfantryCharacter::StaticClass();
	HUDClass = AWarHud::StaticClass();
}

UClass* AWarCareerGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	switch (ActiveCareerPath)
	{
	case EWarCareerPath::AntiAircraft:
		return AAntiAircraftTurretPawn::StaticClass();
	case EWarCareerPath::Artillery:
		return AArtilleryHowitzerPawn::StaticClass();
	case EWarCareerPath::FighterPilot:
		return AFighterJetPawn::StaticClass();
	case EWarCareerPath::Infantry:
	default:
		return AInfantryCharacter::StaticClass();
	}
}

void AWarCareerGameMode::BeginPlay()
{
	Super::BeginPlay();
	LoadOrCreateCareerSave();

	CurrentMissionStage = 1;
	Stage1Kills = 0;
	bMissionConcluded = false;
	ActiveStats = FMissionDebriefStats();
	ArtilleryCountdown = FMath::FRandRange(ArtilleryMinIntervalSec, ArtilleryMaxIntervalSec);

	OnObjectiveChanged.Broadcast(CurrentMissionStage, GetActiveObjectiveLabel());

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::ObjectiveUpdated,
			GetActiveObjectiveLocation(),
			TEXT("GameMode"),
			TEXT(""),
			GetActiveObjectiveLabel()
		);
	}
}

void AWarCareerGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bMissionConcluded || !bEnableAmbientArtillery)
	{
		return;
	}

	ArtilleryCountdown -= DeltaSeconds;
	if (ArtilleryCountdown <= 0.f)
	{
		ArtilleryCountdown = FMath::FRandRange(ArtilleryMinIntervalSec, ArtilleryMaxIntervalSec);
		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const FVector Forward = PlayerPawn->GetActorForwardVector();
			const FVector StrikePos =
				PlayerPawn->GetActorLocation() +
				Forward * FMath::FRandRange(1600.f, 3400.f) +
				FVector(FMath::FRandRange(-1400.f, 1400.f), FMath::FRandRange(-1400.f, 1400.f), 0.f);
			TriggerArtilleryStrikeAt(StrikePos);
		}
	}
}

void AWarCareerGameMode::LoadOrCreateCareerSave()
{
	if (UGameplayStatics::DoesSaveGameExist(CareerSaveSlotName, 0))
	{
		CareerSave = Cast<UWarCareerSaveGame>(UGameplayStatics::LoadGameFromSlot(CareerSaveSlotName, 0));
	}
	if (!CareerSave)
	{
		CareerSave = Cast<UWarCareerSaveGame>(UGameplayStatics::CreateSaveGameObject(UWarCareerSaveGame::StaticClass()));
	}
}

void AWarCareerGameMode::NotifyEnemyEliminated(bool bKilledByPlayer, bool bHeadshot)
{
	if (bMissionConcluded) return;

	if (bKilledByPlayer)
	{
		ActiveStats.Kills++;
		if (bHeadshot) ActiveStats.Headshots++;
	}
	else
	{
		ActiveStats.SquadKills++;
	}

	if (CurrentMissionStage == 1)
	{
		Stage1Kills++;
		if (Stage1Kills >= Stage1KillTarget)
		{
			CurrentMissionStage = 2;
			ActiveStats.ObjectivesCompleted++;
			OnObjectiveChanged.Broadcast(CurrentMissionStage, GetActiveObjectiveLabel());

			if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
			{
				Bus->EmitBattleEvent(
					EWarBattleEventType::ObjectiveUpdated,
					BarricadeWorldLocation,
					TEXT("GameMode"),
					TEXT("Barricade"),
					GetActiveObjectiveLabel()
				);
			}
		}
	}
	else if (CurrentMissionStage == 3)
	{
		RemainingStage3Enemies = FMath::Max(0, RemainingStage3Enemies - 1);
		if (RemainingStage3Enemies == 0)
		{
			ActiveStats.ObjectivesCompleted++;
			CompleteMission(true);
		}
	}
}

void AWarCareerGameMode::NotifyBarricadeBreached(const FVector& BreachLocation)
{
	if (bMissionConcluded) return;

	ActiveStats.BreachesCompleted++;
	ActiveStats.ObjectivesCompleted++;

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::BarricadeBreached,
			BreachLocation,
			TEXT("Player"),
			TEXT("Sector4_Barricade"),
			TEXT("Iron barricade breached — Citadel plaza open")
		);
	}

	if (CurrentMissionStage <= 2)
	{
		CurrentMissionStage = 3;
		OnObjectiveChanged.Broadcast(CurrentMissionStage, GetActiveObjectiveLabel());
	}
}

void AWarCareerGameMode::NotifyOrderIssued()
{
	ActiveStats.OrdersIssued++;
}

void AWarCareerGameMode::TriggerArtilleryStrikeAt(const FVector& TargetLocation)
{
	if (ShellWhistleSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ShellWhistleSound, TargetLocation + FVector(0.f, 0.f, 1200.f));
	}

	FTimerHandle ImpactHandle;
	FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &AWarCareerGameMode::ExecuteArtilleryImpact, TargetLocation);
	GetWorldTimerManager().SetTimer(ImpactHandle, Delegate, 1.35f, false);
}

void AWarCareerGameMode::ExecuteArtilleryImpact(FVector TargetLocation)
{
	if (ArtilleryExplosionNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ArtilleryExplosionNiagara, TargetLocation);
	}
	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, TargetLocation);
	}

	UGameplayStatics::ApplyRadialDamageWithFalloff(
		this,
		110.f,
		15.f,
		TargetLocation + FVector(0.f, 0.f, 40.f),
		250.f,
		900.f,
		1.0f,
		nullptr,
		TArray<AActor*>(),
		this
	);

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::Explosion,
			TargetLocation,
			TEXT("Artillery"),
			TEXT(""),
			TEXT("Incoming artillery shell impact")
		);
	}
}

void AWarCareerGameMode::CompleteMission(bool bVictory)
{
	if (bMissionConcluded) return;
	bMissionConcluded = true;
	ActiveStats.bSurvived = bVictory;

	const int32 KillXp = ActiveStats.Kills * 110 + ActiveStats.Headshots * 50;
	const int32 ObjXp = ActiveStats.ObjectivesCompleted * 320;
	const int32 SurvivalXp = bVictory ? 450 : 100;
	const int32 TeamworkXp = ActiveStats.OrdersIssued * 45 + ActiveStats.SquadKills * 35;
	ActiveStats.TotalXpEarned = KillXp + ObjXp + SurvivalXp + TeamworkXp;

	ActiveStats.MedalsEarned.Reset();
	if (bVictory) ActiveStats.MedalsEarned.Add(TEXT("ASHFALL CAMPAIGN RIBBON"));
	if (ActiveStats.BreachesCompleted > 0) ActiveStats.MedalsEarned.Add(TEXT("SAPPER BREACHER MEDAL"));
	if (ActiveStats.Headshots >= 2) ActiveStats.MedalsEarned.Add(TEXT("MARKSMANSHIP CITATION"));
	if (ActiveStats.OrdersIssued >= 3) ActiveStats.MedalsEarned.Add(TEXT("SQUAD TACTICIAN STAR"));
	if (ActiveStats.Kills >= 6) ActiveStats.MedalsEarned.Add(TEXT("FRONTLINE VALOR CROSS"));

	if (CareerSave)
	{
		CareerSave->ApplyMissionDebrief(ActiveStats, FName(TEXT("Sector4_Ashfall")));
		UGameplayStatics::SaveGameToSlot(CareerSave, CareerSaveSlotName, 0);
	}

	UE_LOG(LogWarCareer, Log, TEXT("Mission ended (Victory=%d) — Total XP=%d"), bVictory ? 1 : 0, ActiveStats.TotalXpEarned);
	OnMissionFinished.Broadcast(bVictory, ActiveStats);
}

FVector AWarCareerGameMode::GetActiveObjectiveLocation() const
{
	if (CurrentMissionStage == 1) return FVector(2000.f, 0.f, 0.f);
	if (CurrentMissionStage == 2) return BarricadeWorldLocation;
	return CitadelGoalLocation;
}

FString AWarCareerGameMode::GetActiveObjectiveLabel() const
{
	if (CurrentMissionStage == 1) return TEXT("CLEAR RUINED AVENUE — ADVANCE WITH ALPHA SQUAD");
	if (CurrentMissionStage == 2) return TEXT("BREACH ENEMY BARRICADE [X: C4 / G: FRAG]");
	return TEXT("ELIMINATE COMMANDANT KRAUSS & GARRISON");
}
