#include "HttpAgentBrainComponent.h"
#include "BehaviorTreeBrainComponent.h"
#include "WarBattleEventSubsystem.h"
#include "../WarCareerGame.h"
#include "Engine/World.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "JsonObjectConverter.h"

UHttpAgentBrainComponent::UHttpAgentBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UHttpAgentBrainComponent::RequestDecision(const FWarWorldStateSnapshot& WorldState)
{
	UWarBattleEventSubsystem* Bus = GetWorld() ? GetWorld()->GetSubsystem<UWarBattleEventSubsystem>() : nullptr;
	if (!Bus || !Bus->AreExternalAIAgentsEnabled() || bRequestInFlight)
	{
		CurrentAction = UBehaviorTreeBrainComponent::EvaluateTacticalTree(WorldState);
		return;
	}

	FString PayloadJson;
	if (!FJsonObjectConverter::UStructToJsonObjectString(WorldState, PayloadJson))
	{
		CurrentAction = UBehaviorTreeBrainComponent::EvaluateTacticalTree(WorldState);
		CurrentAction.bFromFallback = true;
		return;
	}

	bRequestInFlight = true;
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(Bus->GetExternalAgentEndpointUrl());
	Req->SetVerb(TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Req->SetTimeout(RequestTimeoutSeconds);
	Req->SetContentAsString(PayloadJson);

	Req->OnProcessRequestComplete().BindUObject(this, &UHttpAgentBrainComponent::OnHttpResponse, WorldState);
	Req->ProcessRequest();
}

void UHttpAgentBrainComponent::OnHttpResponse(
	FHttpRequestPtr Request,
	FHttpResponsePtr Response,
	bool bSucceeded,
	FWarWorldStateSnapshot FallbackState)
{
	bRequestInFlight = false;

	if (bSucceeded && Response.IsValid() && EHttpResponseCodes::IsOk(Response->GetResponseCode()))
	{
		FWarAgentAction Parsed;
		if (FJsonObjectConverter::JsonObjectStringToUStruct(Response->GetContentAsString(), &Parsed))
		{
			Parsed.bFromFallback = false;
			CurrentAction = Parsed;
			UE_LOG(LogWarAI, Log, TEXT("[ExternalAI:%s] Action=%d (%s)"), *FallbackState.AgentName, static_cast<int32>(CurrentAction.ActionType), *CurrentAction.Reason);
			return;
		}
	}

	// Timeout or offline -> seamless fallback to local BehaviorTree
	CurrentAction = UBehaviorTreeBrainComponent::EvaluateTacticalTree(FallbackState);
	CurrentAction.bFromFallback = true;
	UE_LOG(LogWarAI, Warning, TEXT("[ExternalAI:%s] Timeout/offline -> Fallback BT Action=%d"), *FallbackState.AgentName, static_cast<int32>(CurrentAction.ActionType));
}
