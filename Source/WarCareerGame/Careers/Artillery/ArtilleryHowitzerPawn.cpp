#include "ArtilleryHowitzerPawn.h"
#include "../../Core/WarCareerGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

AArtilleryHowitzerPawn::AArtilleryHowitzerPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	BatteryRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BatteryRoot"));
	RootComponent = BatteryRoot;

	CarriageMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarriageMesh"));
	CarriageMesh->SetupAttachment(BatteryRoot);

	HowitzerBarrelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HowitzerBarrelMesh"));
	HowitzerBarrelMesh->SetupAttachment(CarriageMesh);
	HowitzerBarrelMesh->SetRelativeLocation(FVector(0.f, 0.f, 130.f));

	GunnerCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("GunnerCamera"));
	GunnerCamera->SetupAttachment(CarriageMesh);
	GunnerCamera->SetRelativeLocation(FVector(-320.f, 110.f, 210.f));
	GunnerCamera->SetRelativeRotation(FRotator(-10.f, 0.f, 0.f));

	ShellClass = AArtilleryShellActor::StaticClass();
}

void AArtilleryHowitzerPawn::BeginPlay()
{
	Super::BeginPlay();

	if (RelocationPits.Num() == 0)
	{
		const FVector Home = GetActorLocation();
		RelocationPits.Add(Home);
		RelocationPits.Add(Home + FVector(-900.f, 2200.f, 0.f));
		RelocationPits.Add(Home + FVector(-1200.f, -2400.f, 0.f));
	}
	UpdateBarrelTransform();
}

void AArtilleryHowitzerPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Smooth barrel recoil recovery
	if (RecoilOffsetCm > 0.1f)
	{
		RecoilOffsetCm = FMath::FInterpTo(RecoilOffsetCm, 0.f, DeltaTime, 5.5f);
		UpdateBarrelTransform();
	}

	// Reload & Fast-Reload sweet-spot window (55% - 75%)
	if (bIsReloading)
	{
		ReloadElapsed += DeltaTime;
		ReloadProgressNormalized = FMath::Clamp(ReloadElapsed / FMath::Max(0.5f, BaseReloadDurationSec), 0.f, 1.f);
		bFastReloadWindowActive = (!bFastReloadAttempted && ReloadProgressNormalized >= 0.55f && ReloadProgressNormalized <= 0.75f);

		if (ReloadProgressNormalized >= 1.f)
		{
			bIsReloading = false;
			bFastReloadWindowActive = false;
		}
	}

	// Counter-battery radar threat decay or incoming barrage countdown
	if (bCounterBatteryIncoming)
	{
		CounterBatteryCountdown -= DeltaTime;
		if (CounterBatteryCountdown <= 0.f)
		{
			bCounterBatteryIncoming = false;
			CounterBatteryThreatNormalized = 0.f;
			if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
			{
				GM->TriggerArtilleryStrikeAt(GetActorLocation());
			}
		}
	}
	else
	{
		CounterBatteryThreatNormalized = FMath::Max(0.f, CounterBatteryThreatNormalized - 0.03f * DeltaTime);
	}
}

void AArtilleryHowitzerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AArtilleryHowitzerPawn::AdjustAzimuth);
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AArtilleryHowitzerPawn::AdjustElevation);

	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AArtilleryHowitzerPawn::FireHowitzer);
	PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AArtilleryHowitzerPawn::AttemptFastReload);
	PlayerInputComponent->BindAction(TEXT("ToggleCamera"), IE_Pressed, this, &AArtilleryHowitzerPawn::ToggleFollowCamera);
	PlayerInputComponent->BindAction(TEXT("UseC4"), IE_Pressed, this, &AArtilleryHowitzerPawn::RelocateToNextBatteryPosition);

	PlayerInputComponent->BindAction(TEXT("Weapon1"), IE_Pressed, this, &AArtilleryHowitzerPawn::SelectHE);
	PlayerInputComponent->BindAction(TEXT("Weapon2"), IE_Pressed, this, &AArtilleryHowitzerPawn::SelectSmoke);
	PlayerInputComponent->BindAction(TEXT("Weapon3"), IE_Pressed, this, &AArtilleryHowitzerPawn::SelectIllum);
}

void AArtilleryHowitzerPawn::AdjustAzimuth(float AxisVal)
{
	if (FMath::IsNearlyZero(AxisVal)) return;
	AzimuthDegrees = FMath::Fmod(AzimuthDegrees + AxisVal * 26.f * GetWorld()->GetDeltaSeconds(), 360.f);
	UpdateBarrelTransform();
}

void AArtilleryHowitzerPawn::AdjustElevation(float AxisVal)
{
	if (FMath::IsNearlyZero(AxisVal)) return;
	ElevationDegrees = FMath::Clamp(ElevationDegrees + AxisVal * 18.f * GetWorld()->GetDeltaSeconds(), 10.f, 76.f);
	UpdateBarrelTransform();
}

void AArtilleryHowitzerPawn::UpdateBarrelTransform()
{
	CarriageMesh->SetRelativeRotation(FRotator(0.f, AzimuthDegrees, 0.f));
	HowitzerBarrelMesh->SetRelativeRotation(FRotator(ElevationDegrees, 0.f, 0.f));
	HowitzerBarrelMesh->SetRelativeLocation(FVector(-RecoilOffsetCm, 0.f, 130.f));
}

void AArtilleryHowitzerPawn::SelectShellType(EArtilleryShellType NewType)
{
	ActiveShellType = NewType;
}

void AArtilleryHowitzerPawn::FireHowitzer()
{
	if (bIsReloading || !ShellClass) return;

	const FRotator LaunchRot = HowitzerBarrelMesh->GetComponentRotation();
	const FVector LaunchDir = LaunchRot.Vector();
	const FVector MuzzleLoc = HowitzerBarrelMesh->GetComponentLocation() + LaunchDir * 360.f;

	if (MuzzleBlastNiagara)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, MuzzleBlastNiagara, MuzzleLoc, LaunchRot, FVector(2.2f));
	}
	if (HowitzerFireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HowitzerFireSound, MuzzleLoc);
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	if (AArtilleryShellActor* Shell = GetWorld()->SpawnActor<AArtilleryShellActor>(ShellClass, MuzzleLoc, LaunchRot, Params))
	{
		Shell->ShellType = ActiveShellType;
		Shell->FiringBattery = this;
		Shell->LaunchWithVelocity(LaunchDir * MuzzleVelocityCmPerSec);

		if (bFollowShellCameraEnabled)
		{
			if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
			{
				PC->SetViewTargetWithBlend(Shell, 0.2f);
			}
		}
	}

	// Ground-shaking barrel recoil & reload cycle
	RecoilOffsetCm = 75.f;
	UpdateBarrelTransform();

	bIsReloading = true;
	ReloadElapsed = 0.f;
	ReloadProgressNormalized = 0.f;
	bFastReloadAttempted = false;

	// Build enemy counter-battery radar signature
	CounterBatteryThreatNormalized = FMath::Min(1.f, CounterBatteryThreatNormalized + 0.34f);
	if (CounterBatteryThreatNormalized >= 1.f && !bCounterBatteryIncoming)
	{
		bCounterBatteryIncoming = true;
		CounterBatteryCountdown = 7.5f;
		OnCounterBatteryWarning.Broadcast(CounterBatteryCountdown);
		OnSpotterRadioCallout.Broadcast(TEXT("WARNING: ENEMY COUNTER-BATTERY RADAR LOCK! RELOCATE BATTERY NOW [X]!"));
	}
}

void AArtilleryHowitzerPawn::AttemptFastReload()
{
	if (!bIsReloading || bFastReloadAttempted) return;
	bFastReloadAttempted = true;

	if (bFastReloadWindowActive)
	{
		// Clean breech lock -> instant finish!
		ReloadElapsed = BaseReloadDurationSec;
		ReloadProgressNormalized = 1.f;
		bIsReloading = false;
		bFastReloadWindowActive = false;
	}
	else
	{
		// Mistimed jam adds a brief penalty
		ReloadElapsed = FMath::Max(0.f, ReloadElapsed - 0.55f);
	}
}

void AArtilleryHowitzerPawn::RelocateToNextBatteryPosition()
{
	if (RelocationPits.Num() <= 1) return;
	CurrentPitIndex = (CurrentPitIndex + 1) % RelocationPits.Num();
	SetActorLocation(RelocationPits[CurrentPitIndex]);
	bCounterBatteryIncoming = false;
	CounterBatteryThreatNormalized = 0.1f;
	OnSpotterRadioCallout.Broadcast(FString::Printf(TEXT("Battery displaced to Firing Pit #%d — radar signature cleared."), CurrentPitIndex + 1));
}

FVector AArtilleryHowitzerPawn::PredictImpactPoint() const
{
	const float Gravity = FMath::Abs(GetWorld() ? GetWorld()->GetGravityZ() : 980.f);
	const float ElevRad = FMath::DegreesToRadians(ElevationDegrees);
	const float RangeCm = (MuzzleVelocityCmPerSec * MuzzleVelocityCmPerSec * FMath::Sin(2.f * ElevRad)) / FMath::Max(100.f, Gravity);
	const FVector FlatDir = FRotator(0.f, GetActorRotation().Yaw + AzimuthDegrees, 0.f).Vector();
	return GetActorLocation() + FlatDir * RangeCm;
}

void AArtilleryHowitzerPawn::NotifyShellImpact(const FVector& ImpactLocation, EArtilleryShellType FiredType)
{
	const float ErrorMeters = FVector::Dist2D(ImpactLocation, SpotterTargetGridLocation) / 100.f;
	FString Msg;

	if (FiredType == EArtilleryShellType::IlluminationFlare)
	{
		Msg = TEXT("SPOTTER: Illumination flare overhead — hostile armor column lit up!");
	}
	else if (ErrorMeters < 25.f)
	{
		Msg = FString::Printf(TEXT("SPOTTER: DIRECT HIT (%.0fm)! TARGET ON FIRE — FIRE FOR EFFECT!"), ErrorMeters);
	}
	else
	{
		const FVector Delta = SpotterTargetGridLocation - ImpactLocation;
		const FVector Forward = (SpotterTargetGridLocation - GetActorLocation()).GetSafeNormal2D();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward);

		const float RangeErrM = FVector::DotProduct(Delta, Forward) / 100.f;
		const float LateralErrM = FVector::DotProduct(Delta, Right) / 100.f;

		Msg = FString::Printf(
			TEXT("SPOTTER: Splash %.0fm off grid — %s %.0fm, %s %.0fm. Adjust and repeat!"),
			ErrorMeters,
			RangeErrM >= 0.f ? TEXT("ADD") : TEXT("DROP"),
			FMath::Abs(RangeErrM),
			LateralErrM >= 0.f ? TEXT("RIGHT") : TEXT("LEFT"),
			FMath::Abs(LateralErrM)
		);
	}

	OnSpotterRadioCallout.Broadcast(Msg);
}
