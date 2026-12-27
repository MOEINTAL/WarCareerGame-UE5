#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WarAgentBrain.h"
#include "BehaviorTreeBrainComponent.generated.h"

/**
 * Default deterministic Behavior Tree Brain.
 * Drives autonomous Living Battlefield combat, cover seeking, flanking, medic heals, and grenade usage.
 * Also serves as the zero-latency fallback when External AI Agents are slow or offline.
 */
UCLASS(ClassGroup=(WarCareerAI), meta=(BlueprintSpawnableComponent))
class WARCAREERGAME_API UBehaviorTreeBrainComponent : public UActorComponent, public IWarAgentBrain
{
	GENERATED_BODY()

public:
	UBehaviorTreeBrainComponent();

	virtual void RequestDecision(const FWarWorldStateSnapshot& WorldState) override;
	virtual FWarAgentAction GetLatestAction() const override { return CurrentAction; }

	UFUNCTION(BlueprintCallable, Category = "AI|Brain")
	static FWarAgentAction EvaluateTacticalTree(const FWarWorldStateSnapshot& State);

private:
	FWarAgentAction CurrentAction;
};
