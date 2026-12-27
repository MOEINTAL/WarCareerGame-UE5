#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WarAgentBrain.h"
#include "Interfaces/IHttpRequest.h"
#include "HttpAgentBrainComponent.generated.h"

/**
 * Part 5: External AI Agent Brain Adapter.
 * Posts WorldState JSON to an external AI agent server (LLM / RL / Voice Squad Agent) on a safe timer.
 * Automatically falls back to UBehaviorTreeBrainComponent if the agent times out (>450ms) or is offline,
 * and logs every decision for debugging.
 */
UCLASS(ClassGroup=(WarCareerAI), meta=(BlueprintSpawnableComponent))
class WARCAREERGAME_API UHttpAgentBrainComponent : public UActorComponent, public IWarAgentBrain
{
	GENERATED_BODY()

public:
	UHttpAgentBrainComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|External")
	float RequestTimeoutSeconds = 0.45f;

	virtual void RequestDecision(const FWarWorldStateSnapshot& WorldState) override;
	virtual FWarAgentAction GetLatestAction() const override { return CurrentAction; }

private:
	FWarAgentAction CurrentAction;
	bool bRequestInFlight = false;

	void OnHttpResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded, FWarWorldStateSnapshot FallbackState);
};
