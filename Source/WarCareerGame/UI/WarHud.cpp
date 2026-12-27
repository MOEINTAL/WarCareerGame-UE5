#include "WarHud.h"
#include "../Core/WarCareerGameMode.h"
#include "../Infantry/InfantryCharacter.h"
#include "../Infantry/WarWeaponComponent.h"
#include "../AI/WarSoldierBase.h"
#include "../AI/WarBattleEventSubsystem.h"
#include "../Careers/AntiAircraft/AntiAircraftTurretPawn.h"
#include "../Careers/Artillery/ArtilleryHowitzerPawn.h"
#include "../Careers/Fighter/FighterJetPawn.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

AWarHud::AWarHud()
{
	RadioMessages.Add(TEXT("SGT. VANCE: Welcome to Sector 4. Hostiles ahead — stay in cover and push with Alpha!"));
}

void AWarHud::TriggerHitmarker(bool bKill)
{
	HitmarkerRemaining = 0.18f;
	bHitmarkerKill = bKill;
}

void AWarHud::PushRadioMessage(const FString& Speaker, const FString& Message)
{
	RadioMessages.Insert(FString::Printf(TEXT("%s: %s"), *Speaker, *Message), 0);
	if (RadioMessages.Num() > 4)
	{
		RadioMessages.SetNum(4);
	}
}

void AWarHud::DrawPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border)
{
	DrawRect(Fill, X, Y, W, H);
	DrawLine(X, Y, X + W, Y, Border, 1.5f);
	DrawLine(X, Y + H, X + W, Y + H, Border, 1.0f);
	DrawLine(X, Y, X, Y + H, Border, 1.0f);
	DrawLine(X + W, Y, X + W, Y + H, Border, 1.0f);
}

void AWarHud::DrawCrosshair(float Cx, float Cy, bool bAiming)
{
	const float Gap = bAiming ? 4.f : 9.f;
	const float Len = bAiming ? 6.f : 11.f;
	const FLinearColor Col(1.f, 0.94f, 0.85f, 0.9f);

	DrawLine(Cx - Gap - Len, Cy, Cx - Gap, Cy, Col, 2.f);
	DrawLine(Cx + Gap, Cy, Cx + Gap + Len, Cy, Col, 2.f);
	DrawLine(Cx, Cy - Gap - Len, Cx, Cy - Gap, Col, 2.f);
	DrawLine(Cx, Cy + Gap, Cx, Cy + Gap + Len, Col, 2.f);
	DrawRect(FLinearColor(1.f, 0.55f, 0.18f, 1.f), Cx - 1.5f, Cy - 1.5f, 3.f, 3.f);

	if (HitmarkerRemaining > 0.f)
	{
		const FLinearColor HmCol = bHitmarkerKill ? FLinearColor(1.f, 0.15f, 0.15f, 1.f) : FLinearColor(1.f, 0.45f, 0.15f, 1.f);
		DrawLine(Cx - 12.f, Cy - 12.f, Cx - 5.f, Cy - 5.f, HmCol, 2.2f);
		DrawLine(Cx + 12.f, Cy - 12.f, Cx + 5.f, Cy - 5.f, HmCol, 2.2f);
		DrawLine(Cx - 12.f, Cy + 12.f, Cx - 5.f, Cy + 5.f, HmCol, 2.2f);
		DrawLine(Cx + 12.f, Cy + 12.f, Cx + 5.f, Cy + 5.f, HmCol, 2.2f);
	}
}

void AWarHud::DrawTopBar(float ScreenW)
{
	const FLinearColor Bg(0.05f, 0.04f, 0.03f, 0.78f);
	const FLinearColor Accent(1.0f, 0.48f, 0.16f, 0.85f);
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;

	// Objective Banner (center top)
	FString ObjText = TEXT("OBJECTIVE: CLEAR RUINED AVENUE — ADVANCE WITH ALPHA SQUAD");
	if (AWarCareerGameMode* GM = Cast<AWarCareerGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		ObjText = FString::Printf(TEXT("OBJECTIVE [STAGE %d]: %s"), GM->CurrentMissionStage, *GM->GetActiveObjectiveLabel());
	}

	const float BannerW = 560.f;
	const float BannerX = (ScreenW - BannerW) * 0.5f;
	DrawPanel(BannerX, 16.f, BannerW, 38.f, Bg, Accent);
	DrawText(ObjText, FLinearColor(1.f, 0.93f, 0.84f, 1.f), BannerX + 16.f, 26.f, Font, 1.05f);

	// Compass (top-left)
	float YawDeg = 0.f;
	if (APlayerController* PC = GetOwningPlayerController())
	{
		YawDeg = FMath::Fmod(PC->GetControlRotation().Yaw + 360.f, 360.f);
	}
	DrawPanel(20.f, 16.f, 175.f, 38.f, Bg, Accent);
	DrawText(FString::Printf(TEXT("HDG  %03d DEG"), FMath::RoundToInt(YawDeg)), FLinearColor(1.f, 0.72f, 0.36f, 1.f), 36.f, 26.f, Font, 1.05f);
}

void AWarHud::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	if (HitmarkerRemaining > 0.f && GetWorld())
	{
		HitmarkerRemaining = FMath::Max(0.f, HitmarkerRemaining - GetWorld()->GetDeltaSeconds());
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	DrawTopBar(W);

	APawn* Pawn = GetOwningPawn();
	if (AInfantryCharacter* Inf = Cast<AInfantryCharacter>(Pawn))
	{
		DrawInfantryHud(Inf, W, H);
	}
	else if (AAntiAircraftTurretPawn* AA = Cast<AAntiAircraftTurretPawn>(Pawn))
	{
		DrawAntiAircraftHud(AA, W, H);
	}
	else if (AArtilleryHowitzerPawn* Arty = Cast<AArtilleryHowitzerPawn>(Pawn))
	{
		DrawArtilleryHud(Arty, W, H);
	}
	else if (AFighterJetPawn* Jet = Cast<AFighterJetPawn>(Pawn))
	{
		DrawFighterHud(Jet, W, H);
	}
}

void AWarHud::DrawInfantryHud(AInfantryCharacter* Player, float W, float H)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;
	const FLinearColor Bg(0.05f, 0.04f, 0.03f, 0.80f);
	const FLinearColor Accent(1.0f, 0.48f, 0.16f, 0.75f);

	// Low-HP red injury border flash
	if (Player->Health < 65.f)
	{
		const float Alpha = FMath::Clamp((65.f - Player->Health) / 65.f, 0.f, 0.65f);
		const FLinearColor Red(0.75f, 0.05f, 0.04f, Alpha);
		DrawRect(Red, 0.f, 0.f, W, 18.f);
		DrawRect(Red, 0.f, H - 18.f, W, 18.f);
		DrawRect(Red, 0.f, 0.f, 18.f, H);
		DrawRect(Red, W - 18.f, 0.f, 18.f, H);
	}

	DrawCrosshair(W * 0.5f, H * 0.5f, Player->bIsAiming);

	// Top-Right camera & AI mode badges
	FString AiLabel = TEXT("AI: BEHAVIOR TREE [L]");
	if (UWarBattleEventSubsystem* Bus = GetWorld()->GetSubsystem<UWarBattleEventSubsystem>())
	{
		if (Bus->AreExternalAIAgentsEnabled()) AiLabel = TEXT("AI: EXTERNAL AGENT [L]");
	}
	DrawPanel(W - 340.f, 16.f, 320.f, 38.f, Bg, Accent);
	DrawText(
		FString::Printf(TEXT("%s  |  %s"), Player->bFirstPersonMode ? TEXT("1P [V]") : TEXT("3P [V]"), *AiLabel),
		FLinearColor(0.85f, 0.82f, 0.76f, 1.f), W - 326.f, 26.f, SmallFont, 1.0f
	);

	// Bottom-Right Vitals & Weapon Panel
	const float Rx = W - 320.f;
	const float Ry = H - 178.f;
	DrawPanel(Rx, Ry, 300.f, 158.f, Bg, Accent);

	// Health bar
	const float HpPct = FMath::Clamp(Player->Health / FMath::Max(1.f, Player->MaxHealth), 0.f, 1.f);
	DrawText(FString::Printf(TEXT("HP  %d"), FMath::RoundToInt(Player->Health)), FLinearColor::White, Rx + 14.f, Ry + 12.f, SmallFont, 1.05f);
	DrawRect(FLinearColor(0.2f, 0.2f, 0.2f, 0.7f), Rx + 85.f, Ry + 14.f, 196.f, 12.f);
	DrawRect(FLinearColor(0.95f, 0.42f, 0.14f, 0.95f), Rx + 85.f, Ry + 14.f, 196.f * HpPct, 12.f);

	// Stamina bar
	const float StamPct = FMath::Clamp(Player->Stamina / 100.f, 0.f, 1.f);
	DrawText(Player->bIsCrouched ? TEXT("CROUCH") : TEXT("STAND"), FLinearColor(0.75f, 0.72f, 0.68f, 1.f), Rx + 14.f, Ry + 34.f, SmallFont, 0.95f);
	DrawRect(FLinearColor(0.2f, 0.2f, 0.2f, 0.7f), Rx + 85.f, Ry + 38.f, 196.f, 6.f);
	DrawRect(FLinearColor(0.85f, 0.78f, 0.65f, 0.9f), Rx + 85.f, Ry + 38.f, 196.f * StamPct, 6.f);

	// Weapon & Ammo
	if (Player->WeaponComponent)
	{
		const FWarWeaponRuntime ActiveW = Player->WeaponComponent->GetActiveWeapon();
		const FString WTitle = Player->WeaponComponent->bIsReloading
			? TEXT("RELOADING...")
			: ActiveW.Spec.DisplayName.ToString();
		DrawText(WTitle, FLinearColor(1.f, 0.72f, 0.36f, 1.f), Rx + 14.f, Ry + 58.f, Font, 1.0f);
		DrawText(
			FString::Printf(TEXT("%02d  /  %03d"), ActiveW.CurrentMag, ActiveW.ReserveAmmo),
			FLinearColor::White, Rx + 14.f, Ry + 84.f, Font, 1.55f
		);
	}

	DrawText(TEXT("[1]AR  [2]SMG  [3]SG  [4]DMR  [5]PISTOL"), FLinearColor(0.72f, 0.68f, 0.62f, 1.f), Rx + 14.f, Ry + 116.f, SmallFont, 0.9f);
	DrawText(
		FString::Printf(TEXT("[G] FRAG:%d   [Q] SMOKE:%d   [X] C4:%d"), Player->FragCount, Player->SmokeCount, Player->C4Count),
		FLinearColor(1.f, 0.85f, 0.65f, 1.f), Rx + 14.f, Ry + 135.f, SmallFont, 0.95f
	);

	// Bottom-Left Alpha Squad Roster & Radio
	const float Lx = 20.f;
	const float Ly = H - 178.f;
	DrawPanel(Lx, Ly, 360.f, 158.f, Bg, Accent);
	DrawText(TEXT("ALPHA SQUAD  |  [T]MOVE [Y]HOLD [U]SUPP [I]FLANK [H]MED"), FLinearColor(1.f, 0.72f, 0.36f, 1.f), Lx + 12.f, Ly + 10.f, SmallFont, 0.9f);

	float RowY = Ly + 34.f;
	for (TActorIterator<AWarSoldierBase> It(GetWorld()); It; ++It)
	{
		if (It->Team != EWarTeam::Ally) continue;
		const float SPct = FMath::Clamp(It->Health / FMath::Max(1.f, It->MaxHealth), 0.f, 1.f);
		DrawText(It->Callsign, FLinearColor::White, Lx + 14.f, RowY, SmallFont, 0.95f);
		DrawRect(FLinearColor(0.18f, 0.18f, 0.18f, 0.8f), Lx + 135.f, RowY + 4.f, 130.f, 7.f);
		DrawRect(It->bAlive ? FLinearColor(0.34f, 0.78f, 0.62f, 0.95f) : FLinearColor(0.8f, 0.2f, 0.2f, 0.9f), Lx + 135.f, RowY + 4.f, 130.f * SPct, 7.f);
		DrawText(It->bAlive ? TEXT("ACTIVE") : TEXT("KIA"), FLinearColor(0.76f, 0.76f, 0.76f, 1.f), Lx + 280.f, RowY, SmallFont, 0.9f);
		RowY += 20.f;
		if (RowY > Ly + 115.f) break;
	}

	if (RadioMessages.Num() > 0)
	{
		DrawText(RadioMessages[0], FLinearColor(1.f, 0.88f, 0.70f, 0.95f), Lx + 12.f, Ly + 130.f, SmallFont, 0.9f);
	}
}

void AWarHud::DrawAntiAircraftHud(AAntiAircraftTurretPawn* Turret, float W, float H)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	DrawCrosshair(W * 0.5f, H * 0.5f, false);
	DrawPanel(W - 330.f, H - 140.f, 310.f, 120.f, FLinearColor(0.05f, 0.04f, 0.03f, 0.8f), FLinearColor(1.f, 0.48f, 0.16f, 0.8f));
	DrawText(FString::Printf(TEXT("AA HEAT: %d%% %s"), FMath::RoundToInt(Turret->BarrelHeatNormalized * 100.f), Turret->bOverheated ? TEXT("[OVERHEAT]") : TEXT("")), FLinearColor::White, W - 314.f, H - 126.f, Font, 1.0f);
	DrawText(FString::Printf(TEXT("[1] 35MM: %d  |  [2] FLAK: %d  |  [3] SAM: %d"), Turret->AutocannonBeltAmmo, Turret->FlakShells, Turret->SamMissiles), FLinearColor(1.f, 0.78f, 0.42f, 1.f), W - 314.f, H - 96.f, Font, 0.9f);
	DrawText(FString::Printf(TEXT("SAM LOCK: %d%%  |  [V] RADAR"), FMath::RoundToInt(Turret->MissileLockProgress * 100.f)), FLinearColor(0.4f, 0.95f, 0.65f, 1.f), W - 314.f, H - 66.f, Font, 0.95f);
}

void AWarHud::DrawArtilleryHud(AArtilleryHowitzerPawn* Gun, float W, float H)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	DrawCrosshair(W * 0.5f, H * 0.5f, true);
	DrawPanel(W - 360.f, H - 150.f, 340.f, 130.f, FLinearColor(0.05f, 0.04f, 0.03f, 0.82f), FLinearColor(1.f, 0.48f, 0.16f, 0.8f));
	DrawText(FString::Printf(TEXT("AZIMUTH: %.1f DEG  |  ELEV: %.1f DEG"), Gun->AzimuthDegrees, Gun->ElevationDegrees), FLinearColor::White, W - 344.f, H - 136.f, Font, 0.95f);
	DrawText(FString::Printf(TEXT("RELOAD: %d%% %s"), FMath::RoundToInt(Gun->ReloadProgressNormalized * 100.f), Gun->bFastReloadWindowActive ? TEXT("[PRESS R NOW!]") : TEXT("")), FLinearColor(1.f, 0.75f, 0.35f, 1.f), W - 344.f, H - 106.f, Font, 0.95f);
	DrawText(FString::Printf(TEXT("COUNTER-BATTERY THREAT: %d%% [X RELOCATE]"), FMath::RoundToInt(Gun->CounterBatteryThreatNormalized * 100.f)), FLinearColor(1.f, 0.35f, 0.25f, 1.f), W - 344.f, H - 74.f, Font, 0.9f);
}

void AWarHud::DrawFighterHud(AFighterJetPawn* Jet, float W, float H)
{
	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	DrawCrosshair(W * 0.5f, H * 0.5f, false);
	DrawPanel(W - 350.f, H - 150.f, 330.f, 130.f, FLinearColor(0.03f, 0.06f, 0.05f, 0.78f), FLinearColor(0.3f, 0.95f, 0.6f, 0.8f));
	DrawText(FString::Printf(TEXT("SPEED: %d KTS  |  HULL: %d%%"), FMath::RoundToInt(Jet->CurrentSpeedCmPerSec * 0.02f), FMath::RoundToInt(Jet->HullIntegrity)), FLinearColor(0.45f, 1.f, 0.65f, 1.f), W - 334.f, H - 136.f, Font, 1.0f);
	DrawText(FString::Printf(TEXT("20MM: %d  |  A2A: %d  |  BOMBS: %d  |  FLARES: %d"), Jet->CannonRounds, Jet->AirToAirMissiles, Jet->GroundBombs, Jet->FlareCharges), FLinearColor::White, W - 334.f, H - 104.f, Font, 0.9f);
	DrawText(FString::Printf(TEXT("MISSILE LOCK: %d%%  |  AFTERBURNER: %d%%"), FMath::RoundToInt(Jet->MissileLockProgress * 100.f), FMath::RoundToInt(Jet->AfterburnerFuelNormalized * 100.f)), FLinearColor(1.f, 0.75f, 0.35f, 1.f), W - 334.f, H - 74.f, Font, 0.9f);
}
