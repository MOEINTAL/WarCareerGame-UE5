#include "BehaviorTreeBrainComponent.h"
#include "../WarCareerGame.h"

UBehaviorTreeBrainComponent::UBehaviorTreeBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBehaviorTreeBrainComponent::RequestDecision(const FWarWorldStateSnapshot& WorldState)
{
	CurrentAction = EvaluateTacticalTree(WorldState);
	UE_LOG(LogWarAI, Verbose, TEXT("[BT:%s] Action=%d (%s)"), *WorldState.AgentName, static_cast<int32>(CurrentAction.ActionType), *CurrentAction.Reason);
}

FWarAgentAction UBehaviorTreeBrainComponent::EvaluateTacticalTree(const FWarWorldStateSnapshot& State)
{
	FWarAgentAction Out;
	const float HpRatio = State.Health / FMath::Max(1.f, State.MaxHealth);

	// 1. Critical HP -> fall back to cover
	if (HpRatio < 0.28f && State.bHasNearestCover)
	{
		Out.ActionType = EWarAgentActionType::Retreat;
		Out.TargetLocation = State.NearestCoverLocation;
		Out.Reason = TEXT("Low HP — retreating to cover");
		return Out;
	}

	// 2. Medic heals wounded squadmates
	if (State.Role == EWarSoldierRole::Medic)
	{
		for (const FWarVisibleUnitSummary& Ally : State.VisibleAllies)
		{
			if (Ally.Health < 70.f && Ally.DistanceCm < 2000.f)
			{
				Out.ActionType = EWarAgentActionType::HealAlly;
				Out.TargetUnitId = Ally.UnitId;
				Out.TargetLocation = Ally.Location;
				Out.Reason = FString::Printf(TEXT("Healing wounded ally %s"), *Ally.UnitId);
				return Out;
			}
		}
	}

	// 3. Squad Orders for allied units
	if (State.Team == EWarTeam::Ally)
	{
		if (State.CurrentOrder == ESquadOrderType::Hold && State.bHasNearestCover && !State.bInCover)
		{
			Out.ActionType = EWarAgentActionType::TakeCover;
			Out.TargetLocation = State.NearestCoverLocation;
			Out.Reason = TEXT("Executing HOLD order");
			return Out;
		}
		if (State.CurrentOrder == ESquadOrderType::Flank && State.VisibleEnemies.Num() > 0)
		{
			const FVector FlankOffset(0.f, (State.SelfLocation.Y < 0.f ? -900.f : 900.f), 0.f);
			const FVector FlankGoal = State.OrderTargetLocation + FlankOffset;
			if (FVector::DistSquared2D(State.SelfLocation, FlankGoal) > FMath::Square(450.f))
			{
				Out.ActionType = EWarAgentActionType::Move;
				Out.TargetLocation = FlankGoal;
				Out.Reason = TEXT("Flanking hostile position");
				return Out;
			}
		}
	}

	// 4. Active firefight
	if (State.VisibleEnemies.Num() > 0)
	{
		const FWarVisibleUnitSummary& PrimaryTarget = State.VisibleEnemies[0];

		if (State.VisibleEnemies.Num() >= 2 && PrimaryTarget.DistanceCm > 1100.f && PrimaryTarget.DistanceCm < 2800.f && FMath::FRand() < 0.09f)
		{
			Out.ActionType = EWarAgentActionType::ThrowGrenade;
			Out.TargetUnitId = PrimaryTarget.UnitId;
			Out.TargetLocation = PrimaryTarget.Location;
			Out.Reason = TEXT("Clustered hostiles — frag out");
			return Out;
		}

		if (!State.bInCover && State.bHasNearestCover && HpRatio < 0.72f && FMath::FRand() < 0.45f)
		{
			Out.ActionType = EWarAgentActionType::TakeCover;
			Out.TargetLocation = State.NearestCoverLocation;
			Out.Reason = TEXT("Taking cover under incoming fire");
			return Out;
		}

		Out.ActionType = EWarAgentActionType::Shoot;
		Out.TargetUnitId = PrimaryTarget.UnitId;
		Out.TargetLocation = PrimaryTarget.Location;
		Out.Reason = (State.CurrentOrder == ESquadOrderType::Suppress)
			? TEXT("Suppressive fire")
			: FString::Printf(TEXT("Engaging hostile at %.0fm"), PrimaryTarget.DistanceCm / 100.f);
		return Out;
	}

	// 5. Advance toward objective or defensive cover
	Out.ActionType = EWarAgentActionType::Move;
	Out.TargetLocation = (State.Team == EWarTeam::Ally)
		? (State.OrderTargetLocation.IsNearlyZero() ? State.MissionGoalLocation : State.OrderTargetLocation)
		: (State.bHasNearestCover ? State.NearestCoverLocation : State.SelfLocation + FVector(-600.f, 0.f, 0.f));
	Out.Reason = TEXT("Advancing on sector");
	return Out;
}
