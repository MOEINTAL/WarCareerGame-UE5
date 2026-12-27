#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "WarCareerTypes.h"
#include "WarCareerSaveGame.generated.h"

/**
 * Part 3: Permanent Career Save System (Recruit -> Major, XP, Medals, Unlocks, Branching Missions)
 */
UCLASS()
class WARCAREERGAME_API UWarCareerSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UWarCareerSaveGame();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	FString SoldierCallsign;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	EWarCareerPath ActiveCareer;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	ESoldierRank CurrentRank;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalCareerXp;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	int32 MissionsCompleted;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	float SquadMorale;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	float SoldierFatigue;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<FString> UnlockedMedals;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<FName> CompletedMissionBranches;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Career")
	bool bEnableExternalAIAgents;

	UFUNCTION(BlueprintCallable, Category = "Career")
	ESoldierRank ApplyMissionDebrief(const FMissionDebriefStats& Debrief, FName CompletedMissionId);

	UFUNCTION(BlueprintPure, Category = "Career")
	static ESoldierRank ComputeRankForXp(int32 Xp);
};
