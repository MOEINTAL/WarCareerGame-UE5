# Operation Ashfall — War Career Game (Unreal Engine 5.4+ C++)

A modular, AAA-structured **Unreal Engine 5 C++** War Career game built directly from the **War Career Game Master Prompt** (Parts 1–6).

## What Is Included (Ready to Compile & Play in UE5)

- **Core Career & Save System (`Source/WarCareerGame/Core/`)**
  - `WarCareerTypes.h` — Shared enums & structs for all 4 careers, ranks (`Recruit` → `Major`), weapons, WorldState snapshots, AI actions, battle events, and debrief stats.
  - `WarCareerSaveGame` — Permanent save progression (XP, rank promotion ladder, medals, squad morale, fatigue, branching mission IDs, external AI toggle).
  - `WarCareerGameMode` — 3-stage Sector 4 mission director (Clear Ruined Avenue → Breach Iron Barricade → Eliminate Commandant Krauss & Garrison), ambient whistling artillery strikes, and debrief calculator.
- **Career A: Infantry Soldier (`Source/WarCareerGame/Infantry/`)**
  - `AInfantryCharacter` — Dual **1st-Person / 3rd-Person camera toggle (`V`)**, ADS zoom (`RMB`), sprint/stamina (`Shift`), crouch/cover regen (`C`), 5-weapon switching (`1–5`), Frag/Smoke/C4 (`G`/`Q`/`X`), and Squad Orders (`T`/`Y`/`U`/`I`/`H`).
  - `UWarWeaponComponent` — Complete 5-weapon ballistic loadout (M41 Carbine, MP-9 SMG, M870 Breacher Shotgun, MK-14 Marksman, M9 Pistol) with pellet spread, recoil, headshot multiplier, and Niagara/Audio hooks.
  - `AWarProjectile` — Timed Frag & Smoke grenades plus remote-detonated Sticky C4 with persistent crater decals and barricade breaching.
- **Living Battlefield & Part 5 Pluggable AI Brain Layer (`Source/WarCareerGame/AI/`)**
  - `IWarAgentBrain` — Swappable Brain Slot interface on every soldier.
  - `UBehaviorTreeBrainComponent` — Default tactical Behavior Tree (cover, flanking, suppression, medic heals, autonomous firefights even when the player does nothing).
  - `UHttpAgentBrainComponent` — Async external AI agent adapter running on a `0.5s` timer with automatic timeout/offline fallback to the Behavior Tree and full logging (toggle live with `L`).
  - `UWarBattleEventSubsystem` — Central WorldSubsystem Event Bus (`EnemySpotted`, `AllyDown`, `ObjectiveUpdated`, `PlayerHit`, `Explosion`, `BarricadeBreached`) + Command API.
- **Future Career Base Classes (`Source/WarCareerGame/Careers/FutureCareerPawns.h`)**
  - Ready-to-extend C++ pawns for Steps 3–5: `AAntiAircraftTurretPawn`, `AArtilleryHowitzerPawn`, and `AFighterJetPawn`.
- **Automated UE5 Level Builder (`Scripts/setup_sector4_level.py`)**
  - One-click Unreal Editor Python script that builds `/Game/Maps/Sector4_Ashfall` with Lumen Dusk lighting, Volumetric Fog, AAA PostProcess grading, ruined city blocks, burning wreck fire lights, cover walls, iron barricade, NavMesh, Alpha Squad, and Hostile Vanguard.
- **Production Specs (`Docs/`)**
  - `Docs/UE5_VFX_AND_AUDIO_SPECS.md` — Exact Niagara fire/smoke/explosion emitter recipes & MetaSounds echo/shellshock audio graphs.
  - `Docs/PART4_ASSET_GENERATION_GUIDE.md` — Master Style Line + all 20 character/vehicle/weapon prompts.

---

## Quickstart on Your PC (5 Minutes)

### Prerequisites
- **Unreal Engine 5.4+** (installed via Epic Games Launcher)
- **Visual Studio** (Windows) with **Game development with C++** workload

### Steps
1. **Clone the repository:**
   ```bash
   git clone https://github.com/MOEINTAL/WarCareerGame-UE5.git
   cd WarCareerGame-UE5
   ```
2. **Generate project files & compile:**
   - Right-click `WarCareerGame.uproject` → **Generate Visual Studio project files**.
   - Open `WarCareerGame.sln`, select **Development Editor / Win64**, and click **Build**.
3. **Open in Unreal Editor & auto-build Sector 4:**
   - Double-click `WarCareerGame.uproject` to launch Unreal Engine 5.
   - In the top menu, click **Tools → Execute Python Script...** and select `Scripts/setup_sector4_level.py`.
   - Click **Build → Build Paths** (to bake the NavMesh for Alpha Squad & Enemy AI).
4. **Press Play (Alt+P)!**

---

## Controls

| Key | Action |
|---|---|
| `WASD` / `Shift` / `C` | Move / Sprint / Crouch & Cover |
| `LMB` / `RMB` / `R` | Fire / Aim Down Sights / Reload |
| `1` – `5` | M41 Carbine, MP-9 SMG, M870 Shotgun, MK-14 Marksman, M9 Pistol |
| `G` / `Q` / `X` | Throw Frag / Throw Smoke / Plant & Detonate C4 |
| `T` / `Y` / `U` / `I` / `H` | Squad Orders: Move, Hold, Suppress, Flank, Medic |
| `V` | Toggle 1st-Person / 3rd-Person Camera |
| `L` | Toggle Part 5 External AI Agent Brain Layer |
