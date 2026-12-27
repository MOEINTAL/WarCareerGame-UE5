"""
Operation Ashfall — Sector 4 Automated Level Builder for Unreal Engine 5.4+
Run inside Unreal Editor via: Tools -> Execute Python Script -> Scripts/setup_sector4_level.py

Creates /Game/Maps/Sector4_Ashfall with:
- Desaturated warm/orange Dusk lighting (DirectionalLight + SkyLight + SkyAtmosphere)
- Volumetric ExponentialHeightFog + AAA PostProcessVolume color grading
- Ruined city street, flanking buildings, tactical cover walls, and iron barricade
- Dynamic burning wreck fire lights (warm orange rim illumination)
- NavMeshBoundsVolume + PlayerStart + Alpha Squad & Hostile Vanguard spawns
"""

import unreal

MAP_PATH = "/Game/Maps/Sector4_Ashfall"

def spawn_mesh_box(label, location, scale, rotation=(0.0, 0.0, 0.0)):
    cube_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(*location),
        unreal.Rotator(*rotation),
    )
    actor.set_actor_label(label)
    actor.static_mesh_component.set_static_mesh(cube_mesh)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

def spawn_fire_light(label, location, intensity=45000.0):
    light_actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PointLight,
        unreal.Vector(*location),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    light_actor.set_actor_label(label)
    comp = light_actor.point_light_component
    comp.set_intensity(intensity)
    comp.set_light_color(unreal.LinearColor(1.0, 0.42, 0.11, 1.0))
    comp.set_attenuation_radius(2600.0)
    comp.set_use_temperature(True)
    comp.set_temperature(2400.0)
    return light_actor

def build_sector4():
    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    level_subsystem.new_level(MAP_PATH)

    # 1. Atmospheric & Dusk Inferno Lighting
    sun = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight, unreal.Vector(0, 0, 2000), unreal.Rotator(-24.0, -38.0, 0.0)
    )
    sun.set_actor_label("Sun_DuskInferno")
    sun.light_component.set_intensity(6.5)
    sun.light_component.set_light_color(unreal.LinearColor(1.0, 0.58, 0.28, 1.0))
    sun.light_component.set_atmosphere_sun_light(True)

    sky_atm = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)
    )
    sky_atm.set_actor_label("SkyAtmosphere_Ashfall")

    sky_light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.SkyLight, unreal.Vector(0, 0, 1500)
    )
    sky_light.set_actor_label("SkyLight_RealTime")
    sky_light.light_component.set_editor_property("real_time_capture", True)
    sky_light.light_component.set_intensity(0.75)

    fog = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.ExponentialHeightFog, unreal.Vector(0, 0, 300)
    )
    fog.set_actor_label("VolumetricFog_Smoke")
    fog.component.set_editor_property("fog_density", 0.032)
    fog.component.set_editor_property("volumetric_fog", True)
    fog.component.set_editor_property("volumetric_fog_scattering_distribution", 0.65)
    fog.component.set_editor_property(
        "fog_inscattering_color", unreal.LinearColor(0.28, 0.14, 0.08, 1.0)
    )

    # 2. AAA PostProcess Volume (High contrast warm/orange desaturated look + film grain)
    ppv = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PostProcessVolume, unreal.Vector(0, 0, 500)
    )
    ppv.set_actor_label("PostProcess_AAA_WarGrade")
    ppv.set_editor_property("unbound", True)
    settings = ppv.get_editor_property("settings")
    settings.set_editor_property("override_color_saturation", True)
    settings.set_editor_property("color_saturation", unreal.Vector4(0.82, 0.78, 0.72, 1.0))
    settings.set_editor_property("override_color_contrast", True)
    settings.set_editor_property("color_contrast", unreal.Vector4(1.14, 1.12, 1.08, 1.0))
    settings.set_editor_property("override_vignette_intensity", True)
    settings.set_editor_property("vignette_intensity", 0.55)
    settings.set_editor_property("override_film_grain_intensity", True)
    settings.set_editor_property("film_grain_intensity", 0.22)
    ppv.set_editor_property("settings", settings)

    # 3. Ground Boulevard (150m x 120m)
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

    # 7. Burning Vehicle Wrecks & Fire Rim Lights
    wrecks = [
        ("Wreck_Truck_South", (-800, -1100, 90), (5.2, 2.5, 1.8), (0, 24, 0)),
        ("Wreck_Tank_Mid", (1600, 950, 95), (6.0, 3.4, 1.9), (0, -32, 0)),
        ("Wreck_Tank_Plaza", (4400, -1150, 95), (6.0, 3.4, 1.9), (0, 40, 0)),
    ]
    for name, loc, scl, rot in wrecks:
        spawn_mesh_box(name, loc, scl, rot)
        spawn_fire_light(f"FireLight_{name}", (loc[0], loc[1], loc[2] + 150.0))

    # 8. PlayerStart & NavMeshBoundsVolume
    pstart = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(-2200.0, 0.0, 110.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    pstart.set_actor_label("PlayerStart_Infantry")

    nav = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.NavMeshBoundsVolume, unreal.Vector(2200.0, 0.0, 150.0)
    )
    nav.set_actor_label("NavMesh_Sector4")
    nav.set_actor_scale3d(unreal.Vector(75.0, 50.0, 8.0))

    # 9. Spawn Alpha Squad (Allies) & Enemy Vanguard using our C++ AWarSoldierBase class
    soldier_class = unreal.load_class(None, "/Script/WarCareerGame.WarSoldierBase")
    if soldier_class:
        allies = [
            ("SGT. VANCE", unreal.WarSoldierRole.SERGEANT, (-1800, -350, 110)),
            ("DOC MILLER", unreal.WarSoldierRole.MEDIC, (-1850, 350, 110)),
            ("CPL. REYES", unreal.WarSoldierRole.RIFLEMAN, (-1500, -700, 110)),
            ("PFC. KOWALSKI", unreal.WarSoldierRole.SUPPORT_GUNNER, (-1500, 700, 110)),
        ]
        for callsign, role, loc in allies:
            s = unreal.EditorLevelLibrary.spawn_actor_from_class(soldier_class, unreal.Vector(*loc))
            s.set_actor_label(f"Ally_{callsign}")
            s.set_editor_property("Callsign", callsign)
            s.set_editor_property("Team", unreal.WarTeam.ALLY)
            s.set_editor_property("SoldierRole", role)

        enemies = [
            ("HOSTILE RIFLEMAN 1", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (400, -800, 110)),
            ("HOSTILE RIFLEMAN 2", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (700, 550, 110)),
            ("HOSTILE RIFLEMAN 3", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (1400, -250, 110)),
            ("HOSTILE HEAVY 1", unreal.WarSoldierRole.ENEMY_HEAVY_GUNNER, (1900, 750, 110)),
            ("HOSTILE RIFLEMAN 4", unreal.WarSoldierRole.ENEMY_RIFLEMAN, (2150, -900, 110)),
            ("COMMANDANT KRAUSS", unreal.WarSoldierRole.ENEMY_OFFICER, (6000, 0, 110)),
        ]
        for callsign, role, loc in enemies:
            s = unreal.EditorLevelLibrary.spawn_actor_from_class(
                soldier_class, unreal.Vector(*loc), unreal.Rotator(0.0, 180.0, 0.0)
            )
            s.set_actor_label(f"Enemy_{callsign}")
            s.set_editor_property("Callsign", callsign)
            s.set_editor_property("Team", unreal.WarTeam.ENEMY)
            s.set_editor_property("SoldierRole", role)

    level_subsystem.save_current_level()
    unreal.log("Sector 4 (Operation Ashfall) generated and saved to " + MAP_PATH)

if __name__ == "__main__":
    build_sector4()
