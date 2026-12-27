"""
War Career Game — Automated Level Builder for Careers B, C & D (UE 5.9)
Run inside Unreal Editor Python console:
  exec(open(r"C:\Projects\WarCareerGame-UE5\Scripts\setup_all_careers_maps.py").read())
"""

import unreal


def safe_set(obj, prop, value):
    if obj is None:
        return False
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as exc:
        unreal.log_warning(f"[CareersMaps] Skipped property {prop}: {exc}")
        return False


def spawn_actor(cls, loc=(0.0, 0.0, 0.0), rot=(0.0, 0.0, 0.0), label=None):
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))
    if actor and label:
        actor.set_actor_label(label)
    return actor


def spawn_box(label, loc, scl, rot=(0.0, 0.0, 0.0)):
    cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    actor = spawn_actor(unreal.StaticMeshActor, loc, rot, label)
    if actor and cube:
        smc = actor.get_component_by_class(unreal.StaticMeshComponent)
        if smc:
            smc.set_static_mesh(cube)
        actor.set_actor_scale3d(unreal.Vector(*scl))
    return actor


def setup_atmosphere(sun_pitch, sun_yaw, sun_color, fog_density):
    sun = spawn_actor(unreal.DirectionalLight, (0, 0, 3000), (sun_pitch, sun_yaw, 0.0), "Sun_KeyLight")
    if sun:
        dlc = sun.get_component_by_class(unreal.DirectionalLightComponent)
        if dlc:
            dlc.set_intensity(8.0)
            dlc.set_light_color(unreal.LinearColor(*sun_color))
            safe_set(dlc, "atmosphere_sun_light", True)
            safe_set(dlc, "mobility", unreal.ComponentMobility.MOVABLE)

    spawn_actor(unreal.SkyAtmosphere, (0, 0, 0), (0, 0, 0), "SkyAtmosphere")

    sky = spawn_actor(unreal.SkyLight, (0, 0, 2000), (0, 0, 0), "SkyLight")
    if sky:
        slc = sky.get_component_by_class(unreal.SkyLightComponent)
        if slc:
            safe_set(slc, "real_time_capture", True)
            slc.set_intensity(1.1)
            safe_set(slc, "mobility", unreal.ComponentMobility.MOVABLE)

    fog = spawn_actor(unreal.ExponentialHeightFog, (0, 0, 400), (0, 0, 0), "VolumetricFog")
    if fog:
        fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        safe_set(fc, "fog_density", fog_density)
        safe_set(fc, "volumetric_fog", True)


def build_career_b_map(level_sub):
    path = "/Game/Maps/CareerB_AirDefense"
    level_sub.new_level(path)
    setup_atmosphere(-20.0, -45.0, (1.0, 0.58, 0.28, 1.0), 0.018)

    spawn_box("Airbase_Ground", (0, 0, -50), (260, 260, 1))
    spawn_box("AA_Sandbag_North", (420, 0, 65), (1.2, 7.5, 1.3))
    spawn_box("AA_Sandbag_South", (-420, 0, 65), (1.2, 7.5, 1.3))
    spawn_box("AA_Sandbag_East", (0, 420, 65), (7.5, 1.2, 1.3))
    spawn_box("AA_Sandbag_West", (0, -420, 65), (7.5, 1.2, 1.3))
    spawn_box("Defended_Hangar_01", (-2800, 1800, 400), (18, 14, 8))
    spawn_box("Defended_RadarTower", (2200, -1600, 750), (4, 4, 15))

    turret_cls = unreal.load_class(None, "/Script/WarCareerGame.AntiAircraftTurretPawn")
    if turret_cls:
        turret = spawn_actor(turret_cls, (0, 0, 80), (0, 0, 0), "Player_AATurret")
        safe_set(turret, "auto_possess_player", unreal.AutoReceiveInput.PLAYER0)

    director_cls = unreal.load_class(None, "/Script/WarCareerGame.AirRaidWaveDirector")
    if director_cls:
        spawn_actor(director_cls, (0, 0, 120), (0, 0, 0), "AirRaid_WaveDirector")

    level_sub.save_current_level()
    unreal.log("=== SUCCESS: Saved " + path + " ===")


def build_career_c_map(level_sub):
    path = "/Game/Maps/CareerC_ArtillerySiege"
    level_sub.new_level(path)
    setup_atmosphere(-26.0, 20.0, (1.0, 0.64, 0.34, 1.0), 0.015)

    spawn_box("Valley_Terrain", (8000, 0, -50), (360, 220, 1))
    spawn_box("FiringPit_01_Wall", (350, 0, 70), (1.4, 8, 1.4))
    spawn_box("FiringPit_02_Wall", (-550, 2200, 70), (1.4, 8, 1.4))
    spawn_box("FiringPit_03_Wall", (-850, -2400, 70), (1.4, 8, 1.4))

    spawn_box("Target_EnemyFortress", (16000, 1200, 450), (14, 24, 9))
    spawn_box("Target_ArmorColumn_01", (15200, 600, 110), (5, 3, 2.2))
    spawn_box("Target_ArmorColumn_02", (15600, 1800, 110), (5, 3, 2.2))

    howitzer_cls = unreal.load_class(None, "/Script/WarCareerGame.ArtilleryHowitzerPawn")
    if howitzer_cls:
        gun = spawn_actor(howitzer_cls, (0, 0, 60), (0, 0, 0), "Player_HeavyHowitzer")
        safe_set(gun, "auto_possess_player", unreal.AutoReceiveInput.PLAYER0)

    level_sub.save_current_level()
    unreal.log("=== SUCCESS: Saved " + path + " ===")


def build_career_d_map(level_sub):
    path = "/Game/Maps/CareerD_DogfightSunset"
    level_sub.new_level(path)
    setup_atmosphere(-12.0, -70.0, (1.0, 0.48, 0.20, 1.0), 0.006)

    spawn_box("Horizon_Ground", (0, 0, -200), (1200, 1200, 2))
    spawn_box("Airfield_Runway", (-8000, 0, -40), (120, 14, 1))

    jet_cls = unreal.load_class(None, "/Script/WarCareerGame.FighterJetPawn")
    if jet_cls:
        jet = spawn_actor(jet_cls, (-18000, 0, 6500), (0, 0, 0), "Player_FighterJet")
        safe_set(jet, "auto_possess_player", unreal.AutoReceiveInput.PLAYER0)

    enemy_cls = unreal.load_class(None, "/Script/WarCareerGame.EnemyAircraftActor")
    if enemy_cls:
        for i in range(4):
            e = spawn_actor(
                enemy_cls,
                (6000 + i * 2400, (i - 1.5) * 3200, 6200 + i * 350),
                (0, 180, 0),
                f"Hostile_Ace_{i+1}",
            )
            safe_set(e, "AircraftType", unreal.EnemyAircraftType.ENEMY_FIGHTER)
            safe_set(e, "Callsign", f"RED ACE {i+1}")

    level_sub.save_current_level()
    unreal.log("=== SUCCESS: Saved " + path + " ===")


def build_all():
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    build_career_b_map(level_sub)
    build_career_c_map(level_sub)
    build_career_d_map(level_sub)
    unreal.log("=== ALL CAREER B, C, AND D MAPS BUILT AND SAVED! ===")


if __name__ == "__main__":
    build_all()
