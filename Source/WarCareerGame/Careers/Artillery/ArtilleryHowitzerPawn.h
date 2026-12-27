#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ArtilleryShellActor.h"
#include "ArtilleryHowitzerPawn.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UNiagaraSystem;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpotterRadioCallout, const FString&, RadioText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCounterBatteryWarning, float, SecondsUntilImpact);

/**
 * Career C: Artillery Gunner Playable Howitzer / Mortar Pawn (Part 3 & Part 6 Step 4).
 * Dial azimuth/elevation, pick HE/Smoke/Illumination shells, watch impacts via Follow-Shell camera,
 * hit Fast-Reload timing windows, receive Spotter radio corrections, and relocate under Counter-Battery fire.
 */
UCLASS()
class WARCAREERGAME_API AArtilleryHowitzerPawn : public APawn
{
	GENERATED_BODY()

public:
	AArtilleryHowitzerPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> BatteryRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CarriageMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HowitzerBarrelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> GunnerCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Artillery")
	TSubclassOf<AArtilleryShellActor> ShellClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery|Ballistics")
	float AzimuthDegrees = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery|Ballistics")
	float ElevationDegrees = 42.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery|Ballistics")
	float MuzzleVelocityCmPerSec = 14500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery|Ballistics")
	float BaseReloadDurationSec = 4.2f;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|State")
	EArtilleryShellType ActiveShellType = EArtilleryShellType::HighExplosive;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|State")
	bool bFollowShellCameraEnabled = true;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|State")
	bool bIsReloading = false;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|State")
	float ReloadProgressNormalized = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|State")
	bool bFastReloadWindowActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|CounterBattery")
	float CounterBatteryThreatNormalized = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Artillery|CounterBattery")
	bool bCounterBatteryIncoming = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery|Mission")
	FVector SpotterTargetGridLocation = FVector(16000.f, 1200.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Artillery|Mission")
	TArray<FVector> RelocationPits;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "VFX")
	TObjectPtr<UNiagaraSystem> MuzzleBlastNiagara;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> HowitzerFireSound;

	UPROPERTY(BlueprintAssignable, Category = "Artillery|Radio")
	FOnSpotterRadioCallout OnSpotterRadioCallout;

	UPROPERTY(BlueprintAssignable, Category = "Artillery|CounterBattery")
	FOnCounterBatteryWarning OnCounterBatteryWarning;

	UFUNCTION(BlueprintCallable, Category = "Artillery")
	void FireHowitzer();

	UFUNCTION(BlueprintCallable, Category = "Artillery")
	void AttemptFastReload();

	UFUNCTION(BlueprintCallable, Category = "Artillery")
	void SelectShellType(EArtilleryShellType NewType);

	UFUNCTION(BlueprintCallable, Category = "Artillery")
	void RelocateToNextBatteryPosition();

	UFUNCTION(BlueprintPure, Category = "Artillery|Ballistics")
	FVector PredictImpactPoint() const;

	UFUNCTION(BlueprintCallable, Category = "Artillery|Radio")
	void NotifyShellImpact(const FVector& ImpactLocation, EArtilleryShellType FiredType);

private:
	float ReloadElapsed = 0.f;
	float RecoilOffsetCm = 0.f;
	float CounterBatteryCountdown = 0.f;
	int32 CurrentPitIndex = 0;
	bool bFastReloadAttempted = false;

	void AdjustAzimuth(float AxisVal);
	void AdjustElevation(float AxisVal);
	void ToggleFollowCamera() { bFollowShellCameraEnabled = !bFollowShellCameraEnabled; }
	void SelectHE() { SelectShellType(EArtilleryShellType::HighExplosive); }
	void SelectSmoke() { SelectShellType(EArtilleryShellType::SmokeScreen); }
	void SelectIllum() { SelectShellType(EArtilleryShellType::IlluminationFlare); }
	void UpdateBarrelTransform();
};
