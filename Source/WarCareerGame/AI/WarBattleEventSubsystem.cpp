#include "WarBattleEventSubsystem.h"
#include "../WarCareerGame.h"
#include "Engine/World.h"

void UWarBattleEventSubsystem::EmitBattleEvent(
	EWarBattleEventType EventType,
	const FVector& Location,
	const FString& InstigatorId,
	const FString& TargetId,
	const FString& Summary)
{
	FWarBattleEvent Evt;
	Evt.EventType = EventType;
	Evt.WorldLocation = Location;
	Evt.InstigatorId = InstigatorId;
	Evt.TargetId = TargetId;
	Evt.Summary = Summary;
	Evt.TimestampSeconds = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	RecentEventLog.Insert(Evt, 0);
	if (RecentEventLog.Num() > 100)
	{
		RecentEventLog.SetNum(100);
	}

	UE_LOG(LogWarAI, Verbose, TEXT("[BattleEvent] %s (%s -> %s)"), *Summary, *InstigatorId, *TargetId);
	OnBattleEvent.Broadcast(Evt);
}

void UWarBattleEventSubsystem::IssueSquadOrder(ESquadOrderType OrderType, const FVector& TargetLocation)
{
	ActiveSquadOrder = OrderType;
	ActiveOrderLocation = TargetLocation;
	OnSquadOrderBroadcast.Broadcast(OrderType, TargetLocation);

	EmitBattleEvent(
		EWarBattleEventType::OrderIssued,
		TargetLocation,
		TEXT("Player"),
		TEXT("AlphaSquad"),
		FString::Printf(TEXT("Squad order issued: %d"), static_cast<int32>(OrderType))
	);
}

void UWarBattleEventSubsystem::SetExternalAIAgentsEnabled(bool bEnabled)
{
	bExternalAgentsEnabled = bEnabled;
	UE_LOG(LogWarAI, Log, TEXT("External AI Agent Brain Layer %s"), bEnabled ? TEXT("ENABLED") : TEXT("DISABLED (BehaviorTree active)"));
}
