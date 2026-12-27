#include "WarAIController.h"
#include "AITypes.h"
#include "Navigation/PathFollowingComponent.h"

AWarAIController::AWarAIController()
{
	bAttachToPawn = true;
}

void AWarAIController::MoveToTacticalLocation(const FVector& Destination)
{
	FAIMoveRequest MoveReq;
	MoveReq.SetGoalLocation(Destination);
	MoveReq.SetAcceptanceRadius(120.f);
	MoveReq.SetUsePathfinding(true);
	MoveTo(MoveReq);
}
