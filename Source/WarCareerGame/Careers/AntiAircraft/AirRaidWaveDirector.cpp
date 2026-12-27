#include "AirRaidWaveDirector.h"
#include "../../Core/WarCareerGameMode.h"
#include "Kismet/GameplayStatics.h"

AAirRaidWaveDirector::AAirRaidWaveDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	AircraftClass = AEnemyAircraftActor::StaticClass();
}

void AAirRaidWaveDirector::BeginPlay()
{
	Super::BeginPlay();
	WaveDelayTimer = 3.5f;
}

void AAirRaidWaveDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ActiveRaid.RemoveAll([](const TWeakObjectPtr<AEnemyAircraftActor>& A)
	{
		return !A.IsValid() || !A->IsAlive();
	});

	if (ActiveRaid.Num() == 0)
	{
		if (CurrentWave >= TotalWaves)
		{
			if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
			{
				GM->CompleteMission(true);
			}
			SetActorTickEnabled(false);
			return;
		}

		WaveDelayTimer -= DeltaTime;
		if (WaveDelayTimer <= 0.f)
		{
			LaunchNextWave();
			WaveDelayTimer = 6.f;
		}
	}
}

void AAirRaidWaveDirector::LaunchNextWave()
{
	if (!AircraftClass || CurrentWave >= TotalWaves) return;
	CurrentWave++;

	const int32 Count = 2 + CurrentWave;
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = (UE_TWO_PI / Count) * i + FMath::FRandRange(-0.25f, 0.25f);
		const FVector SpawnPos = GetActorLocation() + FVector(
			FMath::Cos(Angle) * SpawnRadiusCm,
			FMath::Sin(Angle) * SpawnRadiusCm,
			5400.f + i * 350.f
		);

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		if (AEnemyAircraftActor* Air = GetWorld()->SpawnActor<AEnemyAircraftActor>(AircraftClass, SpawnPos, FRotator::ZeroRotator, Params))
		{
			Air->DefendedSiteLocation = GetActorLocation();
			Air->OrbitRadiusCm = FMath::FRandRange(10500.f, 15500.f);
			if (CurrentWave == TotalWaves)
			{
				Air->AircraftType = EEnemyAircraftType::Bomber;
				Air->Callsign = FString::Printf(TEXT("HEAVY BOMBER %d"), i + 1);
			}
			else if (i % 2 == 0)
			{
				Air->AircraftType = EEnemyAircraftType::AttackHelicopter;
				Air->Callsign = FString::Printf(TEXT("GUNSHIP %d"), i + 1);
			}
			else
			{
				Air->AircraftType = EEnemyAircraftType::EnemyFighter;
				Air->Callsign = FString::Printf(TEXT("RAIDER %d"), i + 1);
			}
			ActiveRaid.Add(Air);
		}
	}
}
