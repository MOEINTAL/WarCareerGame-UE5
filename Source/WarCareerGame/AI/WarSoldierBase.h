#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "../Core/WarCareerTypes.h"
#include "WarSoldierBase.generated.h"

class UBehaviorTreeBrainComponent;
class UHttpAgentBrainComponent;
class UWarWeaponComponent;
class UStaticMeshComponent;
class IWarAgentBrain;

/**
 * Living Battlefield AI Soldier (Allied Squadmates & Hostile Garrison).
 * Equipped with a swappable Brain Slot (BehaviorTreeBrainComponent by default, or HttpAgentBrainComponent when external AI is enabled).
 * Allies and enemies autonomously engage each other even if the player stands still.
 */
UCLASS()
class WARCAREERGAME_API AWarSoldierBase : public ACharacter
{
	GENERATED_BODY()

public:
	AWarSoldierBase();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soldier|Visuals")
	TObjectPtr<UStaticMeshComponent> SoldierBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soldier|Visuals")
	TObjectPtr<UStaticMeshComponent> SoldierHelmetMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soldier|Visuals")
	TObjectPtr<UStaticMeshComponent> SoldierRifleMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soldier")
	FString Callsign = TEXT("SOLDIER");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soldier")
	EWarTeam Team = EWarTeam::Enemy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soldier")
	EWarSoldierRole SoldierRole = EWarSoldierRole::EnemyRifleman;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soldier|Vitals")
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Soldier|Vitals")
	float Health = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Soldier|Vitals")
	float Morale = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Soldier|Vitals")
	bool bAlive = true;

	UPROPERTY(BlueprintReadOnly, Category = "Soldier|Vitals")
	bool bInCover = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Soldier|AI")
	float BrainDecisionIntervalSeconds = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soldier|AI")
	TObjectPtr<UBehaviorTreeBrainComponent> BehaviorTreeBrain;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soldier|AI")
	TObjectPtr<UHttpAgentBrainComponent> ExternalHttpBrain;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Soldier|Combat")
	TObjectPtr<UWarWeaponComponent> WeaponComponent;

	UFUNCTION(BlueprintCallable, Category = "Soldier|AI")
	FWarWorldStateSnapshot GatherWorldState() const;

	UFUNCTION(BlueprintCallable, Category = "Soldier|Vitals")
	void HealSoldier(float Amount);

	IWarAgentBrain* GetActiveBrain() const;

private:
	float DecisionTimer = 0.f;
	float FireTimer = 0.f;

	void ExecuteCurrentAction(float DeltaTime, const FWarAgentAction& Action);
	void HandleDeath(AController* KillerController, bool bWasHeadshot);
};
