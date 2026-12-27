#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "../Core/WarCareerTypes.h"
#include "WarAgentBrain.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UWarAgentBrain : public UInterface
{
	GENERATED_BODY()
};

/**
 * Part 5: Swappable Brain Slot Interface.
 * Every soldier holds a brain implementing IWarAgentBrain.
 * Receives a FWarWorldStateSnapshot and produces a FWarAgentAction.
 * Swap BehaviorTreeBrainComponent for HttpAgentBrainComponent (or an LLM/RL brain) without touching character code.
 */
class WARCAREERGAME_API IWarAgentBrain
{
	GENERATED_BODY()

public:
	virtual void RequestDecision(const FWarWorldStateSnapshot& WorldState) = 0;
	virtual FWarAgentAction GetLatestAction() const = 0;
};
