#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "../Core/WarCareerTypes.h"
#include "WarBattleEventSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWarBattleEvent, const FWarBattleEvent&, Event);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSquadOrderBroadcast, ESquadOrderType, OrderType, FVector, TargetLocation);

/**
 * Part 5: Central Data Hooks & Command API Subsystem.
 * Exposes a clean battle event stream (EnemySpotted, AllyDown, ObjectiveUpdated, PlayerHit, Explosion)
 * and Command API that future AI agents (Squad Mate, Enemy Commander, Mission Director, Radio, Narrator) can subscribe to.
 */
UCLASS()
class WARCAREERGAME_API UWarBattleEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "AI|Events")
	FOnWarBattleEvent OnBattleEvent;

	UPROPERTY(BlueprintAssignable, Category = "AI|Commands")
	FOnSquadOrderBroadcast OnSquadOrderBroadcast;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Commands")
	ESquadOrderType ActiveSquadOrder = ESquadOrderType::Move;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Commands")
	FVector ActiveOrderLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Events")
	TArray<FWarBattleEvent> RecentEventLog;

	UFUNCTION(BlueprintCallable, Category = "AI|Events")
	void EmitBattleEvent(EWarBattleEventType EventType, const FVector& Location, const FString& InstigatorId, const FString& TargetId, const FString& Summary);

	UFUNCTION(BlueprintCallable, Category = "AI|Commands")
	void IssueSquadOrder(ESquadOrderType OrderType, const FVector& TargetLocation);

	UFUNCTION(BlueprintCallable, Category = "AI|Settings")
	void SetExternalAIAgentsEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "AI|Settings")
	bool AreExternalAIAgentsEnabled() const { return bExternalAgentsEnabled; }

	UFUNCTION(BlueprintCallable, Category = "AI|Settings")
	void SetExternalAgentEndpointUrl(const FString& NewUrl) { ExternalAgentEndpointUrl = NewUrl; }

	UFUNCTION(BlueprintPure, Category = "AI|Settings")
	FString GetExternalAgentEndpointUrl() const { return ExternalAgentEndpointUrl; }

private:
	bool bExternalAgentsEnabled = false;
	FString ExternalAgentEndpointUrl = TEXT("http://127.0.0.1:8765/api/agent/decide");
};
