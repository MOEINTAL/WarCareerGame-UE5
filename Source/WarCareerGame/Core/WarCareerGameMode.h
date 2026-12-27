#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WarCareerTypes.h"
#include "WarCareerGameMode.generated.h"

class UWarCareerSaveGame;
class UNiagaraSystem;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnObjectiveChanged, int32, NewStage, const FString&, ObjectiveLabel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMissionFinished, bool, bVictory, const FMissionDebriefStats&, DebriefStats);

/**
 * Sector 4: Operation Ashfall Campaign GameMode.
 * Coordinates linked objectives, ambient artillery strikes, career XP/medals, and permanent saves.
 */
UCLASS()
class WARCAREERGAME_API AWarCareerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWarCareerGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	EWarCareerPath ActiveCareerPath = EWarCareerPath::Infantry;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Career|Save")
	FString CareerSaveSlotName = TEXT("WarCareerSlot01");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission")
	int32 CurrentMissionStage = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission")
	int32 Stage1KillTarget = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission")
	FVector BarricadeWorldLocation = FVector(0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission")
	FVector CitadelGoalLocation = FVector(6400.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Artillery")
	bool bEnableAmbientArtillery = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Artillery")
	float ArtilleryMinIntervalSec = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission|Artillery")
	float ArtilleryMaxIntervalSec = 19.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> ArtilleryExplosionNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ShellWhistleSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> ExplosionSound;

	UPROPERTY(BlueprintReadOnly, Category = "Mission")
	FMissionDebriefStats ActiveStats;

	UPROPERTY(BlueprintReadOnly, Category = "Career")
	TObjectPtr<UWarCareerSaveGame> CareerSave;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnObjectiveChanged OnObjectiveChanged;

	UPROPERTY(BlueprintAssignable, Category = "Mission")
	FOnMissionFinished OnMissionFinished;

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyEnemyEliminated(bool bKilledByPlayer, bool bHeadshot);

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyBarricadeBreached(const FVector& BreachLocation);

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void NotifyOrderIssued();

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void TriggerArtilleryStrikeAt(const FVector& TargetLocation);

	UFUNCTION(BlueprintCallable, Category = "Mission")
	void CompleteMission(bool bVictory);

	UFUNCTION(BlueprintPure, Category = "Mission")
	FVector GetActiveObjectiveLocation() const;

	UFUNCTION(BlueprintPure, Category = "Mission")
	FString GetActiveObjectiveLabel() const;

private:
	int32 Stage1Kills = 0;
	int32 RemainingStage3Enemies = 6;
	float ArtilleryCountdown = 9.f;
	bool bMissionConcluded = false;

	void LoadOrCreateCareerSave();
	void ExecuteArtilleryImpact(FVector TargetLocation);
};
