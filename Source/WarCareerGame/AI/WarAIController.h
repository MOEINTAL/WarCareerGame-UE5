#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "WarAIController.generated.h"

/**
 * Tactical NavMesh AIController for Allied Squadmates and Enemy Soldiers.
 */
UCLASS()
class WARCAREERGAME_API AWarAIController : public AAIController
{
	GENERATED_BODY()

public:
	AWarAIController();

	UFUNCTION(BlueprintCallable, Category = "WarAI")
	void MoveToTacticalLocation(const FVector& Destination);
};
