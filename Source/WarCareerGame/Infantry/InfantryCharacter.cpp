#include "InfantryCharacter.h"
#include "WarWeaponComponent.h"
#include "WarProjectile.h"
#include "../AI/WarBattleEventSubsystem.h"
#include "../Core/WarCareerGameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AInfantryCharacter::AInfantryCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeed = 520.f;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 290.f;

	// First-Person Camera
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(RootComponent);
	FirstPersonCamera->SetRelativeLocation(FVector(12.f, 0.f, 66.f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	// Third-Person Over-the-Shoulder Camera
	ThirdPersonBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("ThirdPersonBoom"));
	ThirdPersonBoom->SetupAttachment(RootComponent);
	ThirdPersonBoom->TargetArmLength = 260.f;
	ThirdPersonBoom->SocketOffset = FVector(0.f, 58.f, 62.f);
	ThirdPersonBoom->bUsePawnControlRotation = true;
	ThirdPersonBoom->bDoCollisionTest = true;

	ThirdPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ThirdPersonCamera"));
	ThirdPersonCamera->SetupAttachment(ThirdPersonBoom, USpringArmComponent::SocketName);
	ThirdPersonCamera->bUsePawnControlRotation = false;

	WeaponComponent = CreateDefaultSubobject<UWarWeaponComponent>(TEXT("WeaponComponent"));
	ProjectileClass = AWarProjectile::StaticClass();
}

void AInfantryCharacter::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	FirstPersonCamera->SetActive(bFirstPersonMode);
	ThirdPersonCamera->SetActive(!bFirstPersonMode);
}

void AInfantryCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Stamina & sprint speed
	const bool bMoving = GetVelocity().SizeSquared2D() > 100.f;
	if (bSprinting && bMoving && !bIsCrouched && !bIsAiming && Stamina > 5.f)
	{
		Stamina = FMath::Max(0.f, Stamina - 24.f * DeltaTime);
		GetCharacterMovement()->MaxWalkSpeed = 780.f;
	}
	else
	{
		Stamina = FMath::Min(100.f, Stamina + 16.f * DeltaTime);
		GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? 340.f : 520.f;
	}

	// Smooth ADS FOV zoom
	const FWarWeaponRuntime ActiveW = WeaponComponent->GetActiveWeapon();
	const float TargetFov = bIsAiming ? ActiveW.Spec.AdsFieldOfView : (bSprinting ? 82.f : 74.f);
	UCameraComponent* ActiveCam = bFirstPersonMode ? FirstPersonCamera : ThirdPersonCamera;
	if (ActiveCam)
	{
		ActiveCam->SetFieldOfView(FMath::FInterpTo(ActiveCam->FieldOfView, TargetFov, DeltaTime, 12.f));
	}

	// Automatic fire loop
	if (bWantsToFire && ActiveW.Spec.FireMode == EWarWeaponFireMode::Auto && ActiveCam)
	{
		float RecoilPitch = 0.f;
		if (WeaponComponent->TryFire(ActiveCam->GetComponentLocation(), ActiveCam->GetForwardVector(), bIsAiming, RecoilPitch))
		{
			AddControllerPitchInput(-RecoilPitch);
		}
	}

	// Slow cover recovery while crouched
	if (bIsCrouched && Health > 0.f && Health < MaxHealth)
	{
		Health = FMath::Min(MaxHealth, Health + 2.5f * DeltaTime);
	}
}

void AInfantryCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AInfantryCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AInfantryCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);

	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AInfantryCharacter::StartFire);
	PlayerInputComponent->BindAction(TEXT("Fire"), IE_Released, this, &AInfantryCharacter::StopFire);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Pressed, this, &AInfantryCharacter::StartAim);
	PlayerInputComponent->BindAction(TEXT("Aim"), IE_Released, this, &AInfantryCharacter::StopAim);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AInfantryCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AInfantryCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("CrouchToggle"), IE_Pressed, this, &AInfantryCharacter::ToggleCrouchCover);
	PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AInfantryCharacter::HandleReload);
	PlayerInputComponent->BindAction(TEXT("ToggleCamera"), IE_Pressed, this, &AInfantryCharacter::ToggleCameraPerspective);

	PlayerInputComponent->BindAction(TEXT("ThrowFrag"), IE_Pressed, this, &AInfantryCharacter::ThrowFrag);
	PlayerInputComponent->BindAction(TEXT("ThrowSmoke"), IE_Pressed, this, &AInfantryCharacter::ThrowSmoke);
	PlayerInputComponent->BindAction(TEXT("UseC4"), IE_Pressed, this, &AInfantryCharacter::HandleC4Action);
	PlayerInputComponent->BindAction(TEXT("CallMedic"), IE_Pressed, this, &AInfantryCharacter::CallMedicSupport);

	PlayerInputComponent->BindAction(TEXT("Weapon1"), IE_Pressed, this, &AInfantryCharacter::SelectSlot0);
	PlayerInputComponent->BindAction(TEXT("Weapon2"), IE_Pressed, this, &AInfantryCharacter::SelectSlot1);
	PlayerInputComponent->BindAction(TEXT("Weapon3"), IE_Pressed, this, &AInfantryCharacter::SelectSlot2);
	PlayerInputComponent->BindAction(TEXT("Weapon4"), IE_Pressed, this, &AInfantryCharacter::SelectSlot3);
	PlayerInputComponent->BindAction(TEXT("Weapon5"), IE_Pressed, this, &AInfantryCharacter::SelectSlot4);

	PlayerInputComponent->BindAction(TEXT("OrderMove"), IE_Pressed, this, &AInfantryCharacter::OrderMove);
	PlayerInputComponent->BindAction(TEXT("OrderHold"), IE_Pressed, this, &AInfantryCharacter::OrderHold);
	PlayerInputComponent->BindAction(TEXT("OrderSuppress"), IE_Pressed, this, &AInfantryCharacter::OrderSuppress);
	PlayerInputComponent->BindAction(TEXT("OrderFlank"), IE_Pressed, this, &AInfantryCharacter::OrderFlank);
	PlayerInputComponent->BindAction(TEXT("ToggleExternalAI"), IE_Pressed, this, &AInfantryCharacter::ToggleExternalAI);
}

float AInfantryCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (Health <= 0.f) return 0.f;

	Health = FMath::Max(0.f, Health - DamageAmount);
	OnPlayerHitFeedback(Health / FMath::Max(1.f, MaxHealth));

	if (DamageAmount >= 25.f)
	{
		OnShellshockTriggered(FMath::Clamp(DamageAmount / 60.f, 0.35f, 1.0f));
	}

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->EmitBattleEvent(
			EWarBattleEventType::PlayerHit,
			GetActorLocation(),
			DamageCauser ? DamageCauser->GetName() : TEXT("Unknown"),
			TEXT("Player"),
			FString::Printf(TEXT("Player hit for %.0f dmg (HP=%.0f)"), DamageAmount, Health)
		);
	}

	if (Health <= 0.f)
	{
		if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GM->CompleteMission(false);
		}
	}

	return DamageAmount;
}

void AInfantryCharacter::ToggleCameraPerspective()
{
	bFirstPersonMode = !bFirstPersonMode;
	FirstPersonCamera->SetActive(bFirstPersonMode);
	ThirdPersonCamera->SetActive(!bFirstPersonMode);
}

void AInfantryCharacter::MoveForward(float Value)
{
	if (Controller && !FMath::IsNearlyZero(Value))
	{
		const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), Value);
	}
}

void AInfantryCharacter::MoveRight(float Value)
{
	if (Controller && !FMath::IsNearlyZero(Value))
	{
		const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), Value);
	}
}

void AInfantryCharacter::StartFire()
{
	bWantsToFire = true;
	UCameraComponent* ActiveCam = bFirstPersonMode ? FirstPersonCamera : ThirdPersonCamera;
	if (ActiveCam)
	{
		float RecoilPitch = 0.f;
		if (WeaponComponent->TryFire(ActiveCam->GetComponentLocation(), ActiveCam->GetForwardVector(), bIsAiming, RecoilPitch))
		{
			AddControllerPitchInput(-RecoilPitch);
		}
	}
}

void AInfantryCharacter::StopFire() { bWantsToFire = false; }
void AInfantryCharacter::StartAim() { bIsAiming = true; }
void AInfantryCharacter::StopAim() { bIsAiming = false; }
void AInfantryCharacter::StartSprint() { bSprinting = true; }
void AInfantryCharacter::StopSprint() { bSprinting = false; }

void AInfantryCharacter::ToggleCrouchCover()
{
	if (bIsCrouched) UnCrouch();
	else Crouch();
}

void AInfantryCharacter::HandleReload()
{
	WeaponComponent->StartReload();
}

void AInfantryCharacter::ThrowFrag()
{
	if (FragCount <= 0) return;
	FragCount--;
	SpawnOrdnance(static_cast<uint8>(EWarOrdnanceType::FragGrenade));
}

void AInfantryCharacter::ThrowSmoke()
{
	if (SmokeCount <= 0) return;
	SmokeCount--;
	SpawnOrdnance(static_cast<uint8>(EWarOrdnanceType::SmokeGrenade));
}

void AInfantryCharacter::HandleC4Action()
{
	if (IsValid(PlantedC4))
	{
		PlantedC4->Detonate();
		PlantedC4 = nullptr;
		return;
	}
	if (C4Count <= 0) return;
	C4Count--;
	SpawnOrdnance(static_cast<uint8>(EWarOrdnanceType::C4BreachCharge));
}

void AInfantryCharacter::SpawnOrdnance(uint8 OrdnanceEnumVal)
{
	if (!ProjectileClass) return;
	UCameraComponent* ActiveCam = bFirstPersonMode ? FirstPersonCamera : ThirdPersonCamera;
	const FVector SpawnLoc = ActiveCam->GetComponentLocation() + ActiveCam->GetForwardVector() * 90.f;
	const FRotator SpawnRot = ActiveCam->GetComponentRotation() + FRotator(10.f, 0.f, 0.f);

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;

	if (AWarProjectile* Proj = GetWorld()->SpawnActor<AWarProjectile>(ProjectileClass, SpawnLoc, SpawnRot, Params))
	{
		Proj->OrdnanceType = static_cast<EWarOrdnanceType>(OrdnanceEnumVal);
		if (Proj->OrdnanceType == EWarOrdnanceType::C4BreachCharge)
		{
			PlantedC4 = Proj;
		}
	}
}

void AInfantryCharacter::IssueSquadOrder(ESquadOrderType OrderType)
{
	const FVector Forward = GetActorForwardVector();
	const FVector TargetLoc = (OrderType == ESquadOrderType::Hold)
		? GetActorLocation()
		: GetActorLocation() + Forward * 1800.f;

	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->IssueSquadOrder(OrderType, TargetLoc);
	}
	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->NotifyOrderIssued();
	}
}

void AInfantryCharacter::CallMedicSupport()
{
	Health = FMath::Min(MaxHealth, Health + 38.f);
	WeaponComponent->ResupplyActiveWeapon(1);
	IssueSquadOrder(ESquadOrderType::Medic);
}

void AInfantryCharacter::ToggleExternalAI()
{
	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		Bus->SetExternalAIAgentsEnabled(!Bus->AreExternalAIAgentsEnabled());
	}
}

void AInfantryCharacter::SelectSlot0() { if (WeaponComponent) WeaponComponent->SwitchToSlot(0); }
void AInfantryCharacter::SelectSlot1() { if (WeaponComponent) WeaponComponent->SwitchToSlot(1); }
void AInfantryCharacter::SelectSlot2() { if (WeaponComponent) WeaponComponent->SwitchToSlot(2); }
void AInfantryCharacter::SelectSlot3() { if (WeaponComponent) WeaponComponent->SwitchToSlot(3); }
void AInfantryCharacter::SelectSlot4() { if (WeaponComponent) WeaponComponent->SwitchToSlot(4); }
