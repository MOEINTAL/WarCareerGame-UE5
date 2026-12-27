#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "WarHud.generated.h"

/**
 * Pure C++ AAA Tactical HUD (no Blueprint wiring required).
 * Renders dynamic crosshair, hitmarkers, vitals, weapon/ammo, squad roster,
 * objective banner, compass, radio feed, and career-specific overlays for Careers A, B, C & D.
 */
UCLASS()
class WARCAREERGAME_API AWarHud : public AHUD
{
	GENERATED_BODY()

public:
	AWarHud();

	virtual void DrawHUD() override;

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void TriggerHitmarker(bool bKill);

	UFUNCTION(BlueprintCallable, Category = "HUD")
	void PushRadioMessage(const FString& Speaker, const FString& Message);

private:
	float HitmarkerRemaining = 0.f;
	bool bHitmarkerKill = false;
	TArray<FString> RadioMessages;

	void DrawPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border);
	void DrawCrosshair(float Cx, float Cy, bool bAiming);
	void DrawTopBar(float ScreenW);
	void DrawInfantryHud(class AInfantryCharacter* Player, float ScreenW, float ScreenH);
	void DrawAntiAircraftHud(class AAntiAircraftTurretPawn* Turret, float ScreenW, float ScreenH);
	void DrawArtilleryHud(class AArtilleryHowitzerPawn* Gun, float ScreenW, float ScreenH);
	void DrawFighterHud(class AFighterJetPawn* Jet, float ScreenW, float ScreenH);
};
