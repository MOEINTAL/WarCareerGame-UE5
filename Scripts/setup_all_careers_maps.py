"""
War Career Game — Automated Level Builder for Careers B, C & D (UE 5.4+)
Run inside Unreal Editor via: Tools -> Execute Python Script -> Scripts/setup_all_careers_maps.py

Creates three ready-to-play maps:
  1. /Game/Maps/CareerB_AirDefense   (Anti-Aircraft Turret + Air Raid Wave Director)
  2. /Game/Maps/CareerC_ArtillerySiege (Howitzer Battery + 3 Relocation Pits + Target Fortress)
  3. /Game/Maps/CareerD_DogfightSunset (Fighter Jet Airspace + Enemy Squadron + Runway)
"""

import unreal

def spawn_box(label, loc, scl, rot=(0.0, 0.0, 0.0)):
    cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(*rot)
    )
    actor.set_actor_label(label)
    actor.static_mesh_component.set_static_mesh(cube)
    actor.set_actor_scale3d(unreal.Vector(*scl))
    return actor

def setup_atmosphere(sun_pitch, sun_yaw, sun_color, fog_density):
    sun = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(0, 0, 3000), unreal.Rotator(sun_pitch, sun_yaw, 0.0)
    )
    sun.light_component.set_intensity(6.0)
    sun.light_component.set_light_color(unreal.LinearColor(*sun_color))
    sun.light_component.set_atmosphere_sun_light(True)

    unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    sky = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 2000))
    sky.light_component.set_editor_property("real_time_capture", True)

    fog = unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 400))
    fog.component.set_editor_property("fog_density", fog_density)
    fog.component.set_editor_property("volumetric_fog", True)

def build_career_b_map(level_sub):
    path = "/Game/Maps/CareerB_AirDefense"
    level_sub.new_level(path)
    setup_atmosphere(-18.0, -45.0, (1.0, 0.55, 0.25, 1.0), 0.024)

    # Airbase tarmac & AA sandbag pit
    spawn_box("Airbase_Ground", (0, 0, -50), (260, 260, 1))
    spawn_box("AA_Sandbag_North", (420, 0, 65), (1.2, 7.5, 1.3))
    spawn_box("AA_Sandbag_South", (-420, 0, 65), (1.2, 7.5, 1.3))
    spawn_box("AA_Sandbag_East", (0, 420, 65), (7.5, 1.2, 1.3))
    spawn_box("AA_Sandbag_West", (0, -420, 65), (7.5, 1.2, 1.3))
    spawn_box("Defended_Hangar_01", (-2800, 1800, 400), (18, 14, 8))
    spawn_box("Defended_RadarTower", (2200, -1600, 750), (4, 4, 15))

    turret_cls = unreal.load_class(None, "/Script/WarCareerGame.AntiAircraftTurretPawn")
    if turret_cls:
        turret = unreal.EditorLevelLibrary.spawn_actor_from_class(turret_cls, unreal.Vector(0, 0, 60))
        turret.set_actor_label("Player_AATurret")
        turret.set_editor_property("auto_possess_player", unreal.AutoReceiveInput.PLAYER0)

    director_cls = unreal.load_class(None, "/Script/WarCareerGame.AirRaidWaveDirector")
    if director_cls:
        director = unreal.EditorLevelLibrary.spawn_actor_from_class(director_cls, unreal.Vector(0, 0, 120))
        director.set_actor_label("AirRaid_WaveDirector")

    level_sub.save_current_level()
    unreal.log("Saved " + path)

def build_career_c_map(level_sub):
    path = "/Game/Maps/CareerC_ArtillerySiege"
    level_sub.new_level(path)
    setup_atmosphere(-26.0, 20.0, (1.0, 0.62, 0.32, 1.0), 0.018)

    spawn_box("Valley_Terrain", (8000, 0, -50), (360, 220, 1))
    # 3 Relocation Firing Pits
    spawn_box("FiringPit_01_Wall", (350, 0, 70), (1.4, 8, 1.4))
    spawn_box("FiringPit_02_Wall", (-550, 2200, 70), (1.4, 8, 1.4))
    spawn_box("FiringPit_03_Wall", (-850, -2400, 70), (1.4, 8, 1.4))

    # Distant Enemy Fortress & Armor Column at X=16000
    spawn_box("Target_EnemyFortress", (16000, 1200, 450), (14, 24, 9))
    spawn_box("Target_ArmorColumn_01", (15200, 600, 110), (5, 3, 2.2))
    spawn_box("Target_ArmorColumn_02", (15600, 1800, 110), (5, 3, 2.2))

    howitzer_cls = unreal.load_class(None, "/Script/WarCareerGame.ArtilleryHowitzerPawn")
    if howitzer_cls:
        gun = unreal.EditorLevelLibrary.spawn_actor_from_class(howitzer_cls, unreal.Vector(0, 0, 50))
        gun.set_actor_label("Player_HeavyHowitzer")
        gun.set_editor_property("auto_possess_player", unreal.AutoReceiveInput.PLAYER0)

    level_sub.save_current_level()
    unreal.log("Saved " + path)

def build_career_d_map(level_sub):
    path = "/Game/Maps/CareerD_DogfightSunset"
    level_sub.new_level(path)
    setup_atmosphere(-10.0, -70.0, (1.0, 0.44, 0.16, 1.0), 0.008)

    # Sea / Ground horizon & Airfield Runway
    spawn_box("Horizon_Ground", (0, 0, -200), (1200, 1200, 2))
    spawn_box("Airfield_Runway", (-8000, 0, -40), (120, 14, 1))

    jet_cls = unreal.load_class(None, "/Script/WarCareerGame.FighterJetPawn")
    if jet_cls:
        jet = unreal.EditorLevelLibrary.spawn_actor_from_class(jet_cls, unreal.Vector(-18000, 0, 6500))
        jet.set_actor_label("Player_FighterJet")
        jet.set_editor_property("auto_possess_player", unreal.AutoReceiveInput.PLAYER0)

    enemy_cls = unreal.load_class(None, "/Script/WarCareerGame.EnemyAircraftActor")
    if enemy_cls:
        for i in range(4):
            e = unreal.EditorLevelLibrary.spawn_actor_from_class(
                enemy_cls, unreal.Vector(6000 + i * 2400, (i - 1.5) * 3200, 6200 + i * 350)
            )
            e.set_actor_label(f"Hostile_Ace_{i+1}")
            e.set_editor_property("AircraftType", unreal.EnemyAircraftType.ENEMY_FIGHTER)
            e.set_editor_property("Callsign", f"RED ACE {i+1}")

    level_sub.save_current_level()
    unreal.log("Saved " + path)

def build_all():
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    build_career_b_map(level_sub)
    build_career_c_map(level_sub)
    build_career_d_map(level_sub)
    unreal.log("All Career B, C, and D maps built and saved!")

if __name__ == "__main__":
    build_all()
