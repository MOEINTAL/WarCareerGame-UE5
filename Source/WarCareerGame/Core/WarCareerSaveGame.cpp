#include "WarCareerSaveGame.h"

UWarCareerSaveGame::UWarCareerSaveGame()
	: SoldierCallsign(TEXT("RECRUIT VANGUARD"))
	, ActiveCareer(EWarCareerPath::Infantry)
	, CurrentRank(ESoldierRank::Recruit)
	, TotalCareerXp(0)
	, MissionsCompleted(0)
	, SquadMorale(100.f)
	, SoldierFatigue(0.f)
	, bEnableExternalAIAgents(false)
{
}

ESoldierRank UWarCareerSaveGame::ComputeRankForXp(int32 Xp)
{
	if (Xp >= 6500) return ESoldierRank::Major;
	if (Xp >= 4800) return ESoldierRank::Captain;
	if (Xp >= 3400) return ESoldierRank::Lieutenant;
	if (Xp >= 2200) return ESoldierRank::Sergeant;
	if (Xp >= 1300) return ESoldierRank::Corporal;
	if (Xp >= 600) return ESoldierRank::Private;
	return ESoldierRank::Recruit;
}

ESoldierRank UWarCareerSaveGame::ApplyMissionDebrief(const FMissionDebriefStats& Debrief, FName CompletedMissionId)
{
	TotalCareerXp += FMath::Max(0, Debrief.TotalXpEarned);
	CurrentRank = ComputeRankForXp(TotalCareerXp);

	if (Debrief.bSurvived)
	{
		MissionsCompleted++;
		SquadMorale = FMath::Clamp(SquadMorale + 8.f, 0.f, 100.f);
		if (CompletedMissionId != NAME_None)
		{
			CompletedMissionBranches.AddUnique(CompletedMissionId);
		}
	}
	else
	{
		SquadMorale = FMath::Clamp(SquadMorale - 15.f, 20.f, 100.f);
	}

	SoldierFatigue = FMath::Clamp(SoldierFatigue + 14.f, 0.f, 100.f);

	for (const FString& Medal : Debrief.MedalsEarned)
	{
		UnlockedMedals.AddUnique(Medal);
	}

	return CurrentRank;
}
