# Operation Ashfall — War Career Game (Unreal Engine 5.4+ C++)

A modular, AAA-structured **Unreal Engine 5 C++** War Career game implementing **all 4 soldier careers** plus the **Part 5 Future-Ready AI Agent Brain Layer**.

## Included Careers & Systems (Steps 1–5 Complete)

### Core Career & Save System (`Source/WarCareerGame/Core/`)
- `WarCareerTypes.h` — Shared enums & structs for all 4 careers, ranks (`Recruit` → `Major`), weapons, WorldState snapshots, AI actions, battle events, and debrief stats.
- `WarCareerSaveGame` — Permanent save progression (XP, rank promotion ladder, medals, squad morale, fatigue, branching mission IDs, external AI toggle).
- `WarCareerGameMode` — Unified campaign GameMode supporting all 4 career pawns, linked objectives, ambient whistling artillery strikes, and debrief calculator.

### Career A — Infantry Soldier (`Source/WarCareerGame/Infantry/`)
- `AInfantryCharacter` — Dual **1st-Person / 3rd-Person camera (`V`)**, ADS zoom (`RMB`), sprint/stamina (`Shift`), crouch/cover regen (`C`), 5-weapon loadout (`1–5`), Frag/Smoke/C4 (`G`/`Q`/`X`), and Squad Orders (`T`/`Y`/`U`/`I`/`H`).
- `UWarWeaponComponent` — M41 Carbine, MP-9 SMG, M870 Breacher Shotgun, MK-14 Marksman, M9 Pistol with spread, recoil, headshot multipliers, and Niagara/Audio hooks.
- `AWarProjectile` — Frag grenades, smoke screens, and remote-detonated Sticky C4 with persistent crater decals and barricade breaching.

### Career B — Anti-Aircraft Gunner (`Source/WarCareerGame/Careers/AntiAircraft/`)
- `AAntiAircraftTurretPawn` — Rotating/elevating emplacement with 3 weapon systems (`1` Twin 35mm Autocannons with barrel heat, `2` 88mm Proximity Flak, `3` Lock-On SAM Missiles), target lead calculation, radar scanner (`V`), and career upgrade scaling.
- `AEnemyAircraftActor` & `AAirRaidWaveDirector` — Heavy bombers, attack helicopters, and enemy fighters flying attack orbits, dropping bombs, trailing smoke when damaged, and spiraling into fiery ground crashes across escalating waves.

### Career C — Artillery Gunner (`Source/WarCareerGame/Careers/Artillery/`)
- `AArtilleryHowitzerPawn` & `AArtilleryShellActor` — Dial azimuth (`A`/`D`) and elevation (`W`/`S`), choose `1` High Explosive / `2` Tactical Smoke / `3` Night Illumination Flare (with descending parachute flare light), watch impacts via **Follow-Shell Camera (`V`)**, nail the **Fast-Reload minigame (`R`)**, receive **Spotter Radio corrections**, and relocate firing pits (`X`) when **Counter-Battery Radar** locks onto you.

### Career D — Fighter Pilot (`Source/WarCareerGame/Careers/Fighter/`)
- `AFighterJetPawn` & `AFighterMissileActor` — Arcade-sim 6-DOF flight model with throttle (`W`/`S`), afterburner (`Shift`), pitch/roll/yaw, **Cockpit & Chase Camera (`V`)**, 20mm rotary cannon (`LMB`), lock-on homing missiles (`RMB`/`2`), ground-attack bombs (`3`), countermeasure flares (`G`), landing gear (`C`), wingman commands (`T`/`Y`/`U`), engine fire damage state, and bail-out ejection (`X`).

### Living Battlefield & Part 5 Pluggable AI Brain Layer (`Source/WarCareerGame/AI/`)
- `IWarAgentBrain` — Swappable Brain Slot interface on every AI soldier.
- `UBehaviorTreeBrainComponent` — Autonomous tactical Behavior Tree (cover, flanking, suppression, medic heals, grenades).
- `UHttpAgentBrainComponent` — Async external AI agent adapter (`0.5s` timer, JSON WorldState → AgentAction, automatic timeout/offline fallback to Behavior Tree, live toggle via `L`).
- `UWarBattleEventSubsystem` — WorldSubsystem Event Bus & Command API for future AI agents.

### One-Click UE5 Level Builders (`Scripts/`) & Production Guides (`Docs/`)
- `Scripts/setup_sector4_level.py` — Builds `/Game/Maps/Sector4_Ashfall` (Infantry Career A).
- `Scripts/setup_all_careers_maps.py` — Builds `/Game/Maps/CareerB_AirDefense`, `/Game/Maps/CareerC_ArtillerySiege`, and `/Game/Maps/CareerD_DogfightSunset`.
- `Docs/UE5_VFX_AND_AUDIO_SPECS.md` — Exact Niagara fire/smoke/explosion recipes & MetaSounds echo/shellshock audio graphs.
- `Docs/PART4_ASSET_GENERATION_GUIDE.md` — Master Style Line + all 20 character/vehicle/weapon prompts.

---

## Quickstart on Your PC (5 Minutes)

1. **Clone the repository:**
   ```bash
   git clone https://github.com/MOEINTAL/WarCareerGame-UE5.git
   cd WarCareerGame-UE5
   ```
2. **Generate project files & compile:**
   - Right-click `WarCareerGame.uproject` → **Generate Visual Studio project files**.
   - Open `WarCareerGame.sln`, select **Development Editor / Win64**, and click **Build**.
3. **Open in Unreal Editor & auto-build all 4 career maps:**
   - Double-click `WarCareerGame.uproject` in Unreal Engine 5.4+.
   - Run **Tools → Execute Python Script...** → `Scripts/setup_sector4_level.py` (Infantry map).
   - Run **Tools → Execute Python Script...** → `Scripts/setup_all_careers_maps.py` (Anti-Aircraft, Artillery, and Fighter Pilot maps).
   - On `Sector4_Ashfall`, click **Build → Build Paths** for squad NavMesh.
4. **Open any map in `/Game/Maps/` and press Play (`Alt+P`)!**

---

## Controls Summary

| Career | Move / Aim | Weapons / Ordnance | Special / Camera |
|---|---|---|---|
| **A: Infantry** | `WASD`, `Shift` Sprint, `C` Crouch, `Mouse` | `1–5` Weapons, `LMB`/`RMB`, `R` Reload, `G` Frag, `Q` Smoke, `X` C4 | `T/Y/U/I/H` Squad Orders, `V` 1P/3P, `L` External AI |
| **B: Anti-Aircraft** | `Mouse` Turret Yaw & Elevation | `1` Twin Autocannon, `2` Proximity Flak, `3` Lock-On SAM, `LMB`, `RMB` Zoom, `R` Reload | `V` Radar View |
| **C: Artillery** | `A/D` Azimuth, `W/S` Elevation | `1` HE, `2` Smoke, `3` Night Flare, `LMB` Fire, `R` Fast-Reload Window | `V` Follow-Shell Cam, `X` Counter-Battery Relocate |
| **D: Fighter Pilot** | `W/S` Throttle, `A/D` Roll, `Mouse` Pitch/Yaw, `Shift` Afterburner | `LMB` 20mm Cannon, `RMB`/`2` Lock-On Missile, `3` Ground Bomb, `G` Flares | `V` Cockpit/Chase, `C` Gear, `T/Y/U` Wingman, `X` Eject |
