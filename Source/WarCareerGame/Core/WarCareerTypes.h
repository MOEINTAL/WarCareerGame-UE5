#pragma once

#include "CoreMinimal.h"
#include "WarCareerTypes.generated.h"

UENUM(BlueprintType)
enum class EWarCareerPath : uint8
{
	Infantry UMETA(DisplayName = "Infantry Soldier"),
	AntiAircraft UMETA(DisplayName = "Anti-Aircraft Gunner"),
	Artillery UMETA(DisplayName = "Artillery Gunner"),
	FighterPilot UMETA(DisplayName = "Fighter Pilot")
};

UENUM(BlueprintType)
enum class ESoldierRank : uint8
{
	Recruit UMETA(DisplayName = "Recruit (E-1)"),
	Private UMETA(DisplayName = "Private (E-2)"),
	Corporal UMETA(DisplayName = "Corporal (E-3)"),
	Sergeant UMETA(DisplayName = "Sergeant (E-4)"),
	Lieutenant UMETA(DisplayName = "Lieutenant (O-1)"),
	Captain UMETA(DisplayName = "Captain (O-2)"),
	Major UMETA(DisplayName = "Major (O-3)")
};

UENUM(BlueprintType)
enum class EWarTeam : uint8
{
	Ally UMETA(DisplayName = "Allied Forces"),
	Enemy UMETA(DisplayName = "Hostile Forces")
};

UENUM(BlueprintType)
enum class EWarSoldierRole : uint8
{
	Sergeant,
	Medic,
	Rifleman,
	SupportGunner,
	Spotter,
	EnemyRifleman,
	EnemyHeavyGunner,
	EnemyOfficer,
	EnemySniper
};

UENUM(BlueprintType)
enum class ESquadOrderType : uint8
{
	Move UMETA(DisplayName = "Move"),
	Hold UMETA(DisplayName = "Hold"),
	Suppress UMETA(DisplayName = "Suppress"),
	Flank UMETA(DisplayName = "Flank"),
	Medic UMETA(DisplayName = "Medic Support")
};

UENUM(BlueprintType)
enum class EWarWeaponFireMode : uint8
{
	Auto,
	Semi,
	Pump
};

UENUM(BlueprintType)
enum class EWarWeatherMode : uint8
{
	Dusk,
	Night,
	Storm,
	Day
};

UENUM(BlueprintType)
enum class EWarAgentActionType : uint8
{
	Move,
	TakeCover,
	Shoot,
	ThrowGrenade,
	CallSupport,
	Retreat,
	Speak,
	HealAlly
};

UENUM(BlueprintType)
enum class EWarBattleEventType : uint8
{
	EnemySpotted,
	AllyDown,
	ObjectiveUpdated,
	PlayerHit,
	Explosion,
	OrderIssued,
	KillConfirmed,
	BarricadeBreached
};

USTRUCT(BlueprintType)
struct FWarWeaponSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName WeaponId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWarWeaponFireMode FireMode = EWarWeaponFireMode::Auto;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BaseDamage = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RoundsPerMinute = 640.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MagSize = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxReserveAmmo = 180;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ReloadDuration = 1.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpreadHipDegrees = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float SpreadAdsDegrees = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RecoilPitchKick = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PelletsPerShot = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EffectiveRangeCm = 12000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AdsFieldOfView = 55.f;
};

USTRUCT(BlueprintType)
struct FWarWeaponRuntime
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FWarWeaponSpec Spec;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CurrentMag = 30;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ReserveAmmo = 180;
};

USTRUCT(BlueprintType)
struct FWarVisibleUnitSummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FString UnitId;

	UPROPERTY(BlueprintReadWrite)
	EWarTeam Team = EWarTeam::Enemy;

	UPROPERTY(BlueprintReadWrite)
	EWarSoldierRole Role = EWarSoldierRole::EnemyRifleman;

	UPROPERTY(BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	float DistanceCm = 0.f;

	UPROPERTY(BlueprintReadWrite)
	float Health = 100.f;
};

/** Part 5: WorldState snapshot passed to every character's Brain slot */
USTRUCT(BlueprintType)
struct FWarWorldStateSnapshot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FString AgentId;

	UPROPERTY(BlueprintReadWrite)
	FString AgentName;

	UPROPERTY(BlueprintReadWrite)
	EWarTeam Team = EWarTeam::Ally;

	UPROPERTY(BlueprintReadWrite)
	EWarSoldierRole Role = EWarSoldierRole::Rifleman;

	UPROPERTY(BlueprintReadWrite)
	FVector SelfLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	float Health = 100.f;

	UPROPERTY(BlueprintReadWrite)
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintReadWrite)
	int32 AmmoInMag = 30;

	UPROPERTY(BlueprintReadWrite)
	bool bInCover = false;

	UPROPERTY(BlueprintReadWrite)
	float Morale = 100.f;

	UPROPERTY(BlueprintReadWrite)
	TArray<FWarVisibleUnitSummary> VisibleEnemies;

	UPROPERTY(BlueprintReadWrite)
	TArray<FWarVisibleUnitSummary> VisibleAllies;

	UPROPERTY(BlueprintReadWrite)
	bool bHasNearestCover = false;

	UPROPERTY(BlueprintReadWrite)
	FVector NearestCoverLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	ESquadOrderType CurrentOrder = ESquadOrderType::Move;

	UPROPERTY(BlueprintReadWrite)
	FVector OrderTargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	int32 MissionStage = 1;

	UPROPERTY(BlueprintReadWrite)
	FVector MissionGoalLocation = FVector::ZeroVector;
};

/** Part 5: Standardized Action returned by BehaviorTree or external AI Agent */
USTRUCT(BlueprintType)
struct FWarAgentAction
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	EWarAgentActionType ActionType = EWarAgentActionType::Move;

	UPROPERTY(BlueprintReadWrite)
	FVector TargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	FString TargetUnitId;

	UPROPERTY(BlueprintReadWrite)
	FString SpokenLine;

	UPROPERTY(BlueprintReadWrite)
	FString Reason;

	UPROPERTY(BlueprintReadWrite)
	bool bFromFallback = false;
};

USTRUCT(BlueprintType)
struct FWarBattleEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	EWarBattleEventType EventType = EWarBattleEventType::EnemySpotted;

	UPROPERTY(BlueprintReadOnly)
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	FString InstigatorId;

	UPROPERTY(BlueprintReadOnly)
	FString TargetId;

	UPROPERTY(BlueprintReadOnly)
	FString Summary;

	UPROPERTY(BlueprintReadOnly)
	double TimestampSeconds = 0.0;
};

USTRUCT(BlueprintType)
struct FMissionDebriefStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 Kills = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 Headshots = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 SquadKills = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 ObjectivesCompleted = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 OrdersIssued = 0;

	UPROPERTY(BlueprintReadWrite)
	int32 BreachesCompleted = 0;

	UPROPERTY(BlueprintReadWrite)
	float DamageDealt = 0.f;

	UPROPERTY(BlueprintReadWrite)
	float DamageTaken = 0.f;

	UPROPERTY(BlueprintReadWrite)
	bool bSurvived = true;

	UPROPERTY(BlueprintReadWrite)
	int32 TotalXpEarned = 0;

	UPROPERTY(BlueprintReadWrite)
	TArray<FString> MedalsEarned;
};
