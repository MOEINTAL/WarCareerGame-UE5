#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyAircraftActor.h"
#include "AirRaidWaveDirector.generated.h"

/**
 * Spawns escalating air raid waves (bombers, attack helicopters, interceptors) for Career B missions.
 */
UCLASS()
class WARCAREERGAME_API AAirRaidWaveDirector : public AActor
{
	GENERATED_BODY()

public:
	AAirRaidWaveDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AirRaid")
	TSubclassOf<AEnemyAircraftActor> AircraftClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AirRaid")
	int32 TotalWaves = 4;

	UPROPERTY(BlueprintReadOnly, Category = "AirRaid")
	int32 CurrentWave = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AirRaid")
	float SpawnRadiusCm = 22000.f;

	UFUNCTION(BlueprintCallable, Category = "AirRaid")
	void LaunchNextWave();

private:
	float WaveDelayTimer = 4.f;
	TArray<TWeakObjectPtr<AEnemyAircraftActor>> ActiveRaid;
};
