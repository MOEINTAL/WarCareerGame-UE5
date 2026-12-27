"""
Operation Ashfall — Sector 4 Automated Level Builder for Unreal Engine 5.9
Run inside Unreal Editor Python console:
  exec(open(r"C:\Projects\WarCareerGame-UE5\Scripts\setup_sector4_level.py").read())
"""

import unreal

MAP_PATH = "/Game/Maps/Sector4_Ashfall"


def safe_set(obj, prop, value):
    if obj is None:
        return False
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception as exc:
        unreal.log_warning(f"[Sector4] Skipped property {prop} on {obj.get_name()}: {exc}")
        return False


def spawn_actor(cls, loc=(0.0, 0.0, 0.0), rot=(0.0, 0.0, 0.0), label=None):
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))
    if actor and label:
        actor.set_actor_label(label)
    return actor


def spawn_mesh_box(label, location, scale, rotation=(0.0, 0.0, 0.0), mesh_path="/Engine/BasicShapes/Cube.Cube"):
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    actor = spawn_actor(unreal.StaticMeshActor, location, rotation, label)
    if actor and mesh:
        smc = actor.get_component_by_class(unreal.StaticMeshComponent)
        if smc:
            smc.set_static_mesh(mesh)
        actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor


def spawn_fire_light(label, location, intensity=65000.0):
    light_actor = spawn_actor(unreal.PointLight, location, (0.0, 0.0, 0.0), label)
    if light_actor:
        comp = light_actor.get_component_by_class(unreal.PointLightComponent)
        if comp:
            comp.set_intensity(intensity)
            comp.set_light_color(unreal.LinearColor(1.0, 0.42, 0.11, 1.0))
            safe_set(comp, "attenuation_radius", 2800.0)
            safe_set(comp, "use_temperature", True)
            safe_set(comp, "temperature", 2400.0)
    return light_actor


def build_sector4():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    level_sub.new_level(MAP_PATH)

    # 1. Atmospheric Dusk Inferno Lighting
    sun = spawn_actor(unreal.DirectionalLight, (0, 0, 2000), (-26.0, -35.0, 0.0), "Sun_DuskInferno")
    if sun:
        dlc = sun.get_component_by_class(unreal.DirectionalLightComponent)
        if dlc:
            dlc.set_intensity(8.5)
            dlc.set_light_color(unreal.LinearColor(1.0, 0.62, 0.34, 1.0))
            safe_set(dlc, "atmosphere_sun_light", True)
            safe_set(dlc, "mobility", unreal.ComponentMobility.MOVABLE)

    spawn_actor(unreal.SkyAtmosphere, (0, 0, 0), (0, 0, 0), "SkyAtmosphere_Ashfall")

    sky_light = spawn_actor(unreal.SkyLight, (0, 0, 1500), (0, 0, 0), "SkyLight_RealTime")
    if sky_light:
        slc = sky_light.get_component_by_class(unreal.SkyLightComponent)
        if slc:
            safe_set(slc, "real_time_capture", True)
            slc.set_intensity(1.1)
            safe_set(slc, "mobility", unreal.ComponentMobility.MOVABLE)

    fog = spawn_actor(unreal.ExponentialHeightFog, (0, 0, 300), (0, 0, 0), "VolumetricFog_Smoke")
    if fog:
        fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        safe_set(fc, "fog_density", 0.024)
        safe_set(fc, "volumetric_fog", True)
        safe_set(fc, "fog_inscattering_color", unreal.LinearColor(0.32, 0.16, 0.09, 1.0))

    # 2. AAA PostProcess Volume
    ppv = spawn_actor(unreal.PostProcessVolume, (0, 0, 500), (0, 0, 0), "PostProcess_AAA_WarGrade")
    if ppv:
        safe_set(ppv, "unbound", True)
        try:
            settings = ppv.get_editor_property("settings")
            safe_set(settings, "override_color_saturation", True)
            safe_set(settings, "color_saturation", unreal.Vector4(0.84, 0.80, 0.75, 1.0))
            safe_set(settings, "override_color_contrast", True)
            safe_set(settings, "color_contrast", unreal.Vector4(1.12, 1.10, 1.06, 1.0))
            safe_set(settings, "override_vignette_intensity", True)
            safe_set(settings, "vignette_intensity", 0.45)
            ppv.set_editor_property("settings", settings)
        except Exception as exc:
            unreal.log_warning(f"[Sector4] PostProcess settings note: {exc}")

    # 3. Ground Boulevard (160m x 120m)
    spawn_mesh_box("Ground_Sector4_Boulevard", (2200.0, 0.0, -50.0), (160.0, 120.0, 1.0))

    # 4. Flanking Ruined Multi-Story Buildings
    buildings = [
        ("Building_West_01", (-1200, -2800, 650), (18, 16, 13)),
        ("Building_West_02", (1000, -2900, 850), (20, 16, 17)),
        ("Building_West_03", (3400, -2800, 600), (18, 16, 12)),
        ("Building_West_04", (5800, -2900, 950), (20, 16, 19)),
        ("Building_East_01", (-1000, 2800, 750), (18, 16, 15)),
        ("Building_East_02", (1200, 2900, 550), (20, 16, 11)),
        ("Building_East_03", (3600, 2800, 900), (18, 16, 18)),
        ("Building_East_04", (5800, 2900, 700), (20, 16, 14)),
        ("Citadel_North_Stronghold", (7800, 0, 800), (10, 42, 16)),
    ]
    for name, loc, scl in buildings:
        spawn_mesh_box(name, loc, scl)

    # 5. Tactical Cover Walls & Sandbag Bunkers
    covers = [
        ("Cover_South_Left", (-1600, -650, 68), (1.4, 6.0, 1.35)),
        ("Cover_South_Right", (-1400, 650, 68), (1.4, 6.0, 1.35)),
        ("Cover_Mid_01", (-300, -900, 68), (1.2, 5.2, 1.35)),
        ("Cover_Mid_02", (100, 500, 68), (1.2, 5.0, 1.35)),
        ("Cover_Mid_03", (1200, -350, 70), (1.5, 5.5, 1.4)),
        ("Cover_Mid_04", (1800, 1000, 80), (2.6, 3.6, 1.6)),
        ("Cover_Plaza_Left", (3800, -1000, 70), (1.4, 5.5, 1.4)),
        ("Cover_Plaza_Right", (3900, 1000, 70), (1.4, 5.5, 1.4)),
        ("Cover_Citadel_Center", (5200, 0, 70), (1.5, 6.4, 1.4)),
    ]
    for name, loc, scl in covers:
        spawn_mesh_box(name, loc, scl)

    # 6. Objective 2 Destructible Iron Barricade at X=2600
    spawn_mesh_box("Objective2_IronBarricade", (2600.0, 0.0, 125.0), (2.2, 11.0, 2.5))

    # 7. Burning Vehicle Wrecks & Dynamic Orange Fire Rim Lights
    wrecks = [
        ("Wreck_Truck_South", (-800, -1100, 90), (5.2, 2.5, 1.8), (0, 24, 0)),
        ("Wreck_Tank_Mid", (1600, 950, 95), (6.0, 3.4, 1.9), (0, -32, 0)),
        ("Wreck_Tank_Plaza", (4400, -1150, 95), (6.0, 3.4, 1.9), (0, 40, 0)),
    ]
    for name, loc, scl, rot in wrecks:
        spawn_mesh_box(name, loc, scl, rot)
        spawn_fire_light(f"FireLight_{name}", (loc[0], loc[1], loc[2] + 180.0))

    # 8. PlayerStart & NavMeshBoundsVolume
    spawn_actor(unreal.PlayerStart, (-2200.0, 0.0, 120.0), (0.0, 0.0, 0.0), "PlayerStart_Infantry")

    nav = spawn_actor(unreal.NavMeshBoundsVolume, (2200.0, 0.0, 150.0), (0.0, 0.0, 0.0), "NavMesh_Sector4")
    if nav:
        nav.set_actor_scale3d(unreal.Vector(75.0, 50.0, 8.0))

    # 9. Spawn Alpha Squad (Allies) & Enemy Vanguard
    soldier_class = unreal.load_class(None, "/Script/WarCareerGame.WarSoldierBase")
    if soldier_class:
        allies = [
            ("SGT. VANCE", unreal.WarSoldierRole.SERGEANT, (-1800, -350, 120)),
            ("DOC MILLER", unreal.WarSoldierRole.MEDIC, (-1850, 350, 120)),
            ("CPL. REYES", unreal.WarSoldierRole.RIFLEMAN, (-1500, -700, 120)),
            ("PFC. KOWALSKI", unreal.WarSoldierRole.SUPPORT_GUNNER, (-1500, 700, 120)),
        ]
        for callsign, role, loc in allies:
            s = spawn_actor(soldier_class, loc, (0.0, 0.0, 0.0), f"Ally_{callsign}")
            safe_set(s, "Callsign", callsign)
            safe_set(s, "Team", unreal.WarTeam.ALLY)
            safe_set(s, "SoldierRole", role)

        enemies = [
            ("HOSTILE RIFLEMAN 1", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (400, -800, 120)),
            ("HOSTILE RIFLEMAN 2", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (700, 550, 120)),
            ("HOSTILE RIFLEMAN 3", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (1400, -250, 120)),
            ("HOSTILE HEAVY 1", unreal.WarSoldierRole.ENEMY_HEAVY_GUNNER, (1900, 750, 120)),
            ("HOSTILE RIFLEMAN 4", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (2150, -900, 120)),
            ("COMMANDANT KRAUSS", unreal.WarSoldierRole.ENEMY_OFFICER, (6000, 0, 120)),
        ]
        for callsign, role, loc in enemies:
            s = spawn_actor(soldier_class, loc, (0.0, 180.0, 0.0), f"Enemy_{callsign}")
            safe_set(s, "Callsign", callsign)
            safe_set(s, "Team", unreal.WarTeam.ENEMY)
            safe_set(s, "SoldierRole", role)
    else:
        unreal.log_warning("[Sector4] Could not load /Script/WarCareerGame.WarSoldierBase")

    # Frame the editor viewport right down the burning avenue!
    try:
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
            unreal.Vector(-2800.0, -350.0, 650.0),
            unreal.Rotator(-12.0, 6.0, 0.0),
        )
    except Exception:
        pass

    level_sub.save_current_level()
    unreal.log("=== SUCCESS: Sector 4 (Operation Ashfall) generated and saved to " + MAP_PATH + " ===")


if __name__ == "__main__":
    build_sector4()
