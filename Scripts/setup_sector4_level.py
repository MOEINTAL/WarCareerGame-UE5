"""
Operation Ashfall — Sector 4 Gritty Warzone Level Builder for Unreal Engine 5.9
Run inside Unreal Editor Python console:
  exec(open(r"C:\Projects\WarCareerGame-UE5\Scripts\setup_sector4_level.py").read())
"""

import unreal

MAP_PATH = "/Game/Maps/Sector4_Ashfall"
MAT_DIR = "/Game/Materials"


def safe_set(obj, prop, value):
    if obj is None:
        return False
    try:
        obj.set_editor_property(prop, value)
        return True
    except Exception:
        return False


def create_pbr_material(name, base_color, roughness=0.85, metallic=0.05, emissive=None):
    asset_path = f"{MAT_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return unreal.EditorAssetLibrary.load_asset(asset_path)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = asset_tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        return None

    mel = unreal.MaterialEditingLibrary
    col_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -320, -100)
    col_node.set_editor_property("constant", unreal.LinearColor(*base_color, 1.0))
    mel.connect_material_property(col_node, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 80)
    rough_node.set_editor_property("r", roughness)
    mel.connect_material_property(rough_node, "", unreal.MaterialProperty.MP_ROUGHNESS)

    metal_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 180)
    metal_node.set_editor_property("r", metallic)
    mel.connect_material_property(metal_node, "", unreal.MaterialProperty.MP_METALLIC)

    if emissive is not None:
        em_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -320, 300)
        em_node.set_editor_property("constant", unreal.LinearColor(*emissive, 1.0))
        mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(asset_path)
    return mat


def spawn_actor(cls, loc=(0.0, 0.0, 0.0), rot=(0.0, 0.0, 0.0), label=None):
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))
    if actor and label:
        actor.set_actor_label(label)
    return actor


def spawn_mesh(label, location, scale, rotation=(0.0, 0.0, 0.0), material=None, mesh_path="/Engine/BasicShapes/Cube.Cube"):
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    actor = spawn_actor(unreal.StaticMeshActor, location, rotation, label)
    if actor and mesh:
        smc = actor.get_component_by_class(unreal.StaticMeshComponent)
        if smc:
            smc.set_static_mesh(mesh)
            if material:
                smc.set_material(0, material)
            safe_set(smc, "mobility", unreal.ComponentMobility.MOVABLE)
        actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor


def spawn_fire_light(label, location, fire_mat, intensity=22000.0):
    light_actor = spawn_actor(unreal.PointLight, location, (0.0, 0.0, 0.0), label)
    if light_actor:
        comp = light_actor.get_component_by_class(unreal.PointLightComponent)
        if comp:
            safe_set(comp, "mobility", unreal.ComponentMobility.MOVABLE)
            comp.set_intensity(intensity)
            comp.set_light_color(unreal.LinearColor(1.0, 0.44, 0.12, 1.0))
            safe_set(comp, "attenuation_radius", 2200.0)
    # Visible glowing flame core
    spawn_mesh(
        f"FlameCore_{label}",
        (location[0], location[1], location[2] - 75.0),
        (1.3, 1.3, 1.8),
        (0.0, 0.0, 0.0),
        fire_mat,
        "/Engine/BasicShapes/Sphere.Sphere",
    )
    return light_actor


def build_sector4():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    unreal.EditorAssetLibrary.make_directory(MAT_DIR)
    level_sub.new_level(MAP_PATH)

    # Create dark gritty warzone PBR materials (replaces bright white Engine default)
    m_asphalt = create_pbr_material("M_WarAsphalt", (0.07, 0.065, 0.06), roughness=0.72, metallic=0.12)
    m_concrete = create_pbr_material("M_WarConcrete", (0.18, 0.16, 0.14), roughness=0.92, metallic=0.04)
    m_brick = create_pbr_material("M_WarBrick", (0.20, 0.11, 0.09), roughness=0.94, metallic=0.03)
    m_sandbag = create_pbr_material("M_WarSandbag", (0.28, 0.23, 0.16), roughness=0.96, metallic=0.01)
    m_tank = create_pbr_material("M_CharredMetal", (0.09, 0.085, 0.08), roughness=0.58, metallic=0.65)
    m_hazard = create_pbr_material("M_ExplosiveBarrel", (0.52, 0.09, 0.06), roughness=0.45, metallic=0.35)
    m_fire = create_pbr_material("M_FireCore", (1.0, 0.35, 0.05), roughness=0.2, metallic=0.0, emissive=(18.0, 5.2, 0.8))

    # 1. Crisp Moody Dusk Lighting (ALL Movable -> zero 'LIGHTING NEEDS TO BE REBUILT' warning!)
    sun = spawn_actor(unreal.DirectionalLight, (0, 0, 2000), (-32.0, -35.0, 0.0), "Sun_DuskKey")
    if sun:
        dlc = sun.get_component_by_class(unreal.DirectionalLightComponent)
        if dlc:
            safe_set(dlc, "mobility", unreal.ComponentMobility.MOVABLE)
            dlc.set_intensity(3.8)
            dlc.set_light_color(unreal.LinearColor(1.0, 0.68, 0.42, 1.0))
            safe_set(dlc, "atmosphere_sun_light", True)

    spawn_actor(unreal.SkyAtmosphere, (0, 0, 0), (0, 0, 0), "SkyAtmosphere_Ashfall")

    sky_light = spawn_actor(unreal.SkyLight, (0, 0, 1500), (0, 0, 0), "SkyLight_RealTime")
    if sky_light:
        slc = sky_light.get_component_by_class(unreal.SkyLightComponent)
        if slc:
            safe_set(slc, "mobility", unreal.ComponentMobility.MOVABLE)
            safe_set(slc, "real_time_capture", True)
            slc.set_intensity(0.65)

    fog = spawn_actor(unreal.ExponentialHeightFog, (0, 0, 300), (0, 0, 0), "AtmosphericHaze")
    if fog:
        fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
        safe_set(fc, "fog_density", 0.0045)
        safe_set(fc, "volumetric_fog", False)
        safe_set(fc, "fog_inscattering_color", unreal.LinearColor(0.18, 0.10, 0.06, 1.0))

    # 2. Ground Asphalt Boulevard
    spawn_mesh("Ground_Sector4_Boulevard", (2200.0, 0.0, -50.0), (160.0, 120.0, 1.0), (0, 0, 0), m_asphalt)

    # 3. Flanking Ruined Multi-Story Buildings
    buildings = [
        ("Building_West_01", (-1200, -2800, 650), (18, 16, 13), m_concrete),
        ("Building_West_02", (1000, -2900, 850), (20, 16, 17), m_brick),
        ("Building_West_03", (3400, -2800, 600), (18, 16, 12), m_concrete),
        ("Building_West_04", (5800, -2900, 950), (20, 16, 19), m_brick),
        ("Building_East_01", (-1000, 2800, 750), (18, 16, 15), m_brick),
        ("Building_East_02", (1200, 2900, 550), (20, 16, 11), m_concrete),
        ("Building_East_03", (3600, 2800, 900), (18, 16, 18), m_brick),
        ("Building_East_04", (5800, 2900, 700), (20, 16, 14), m_concrete),
        ("Citadel_North_Stronghold", (7800, 0, 800), (10, 42, 16), m_concrete),
    ]
    for name, loc, scl, mat in buildings:
        spawn_mesh(name, loc, scl, (0, 0, 0), mat)

    # 4. Tactical Sandbag & Jersey Cover Walls
    covers = [
        ("Cover_South_Left", (-1600, -650, 68), (1.4, 6.0, 1.35), m_sandbag),
        ("Cover_South_Right", (-1400, 650, 68), (1.4, 6.0, 1.35), m_sandbag),
        ("Cover_Mid_01", (-300, -900, 68), (1.2, 5.2, 1.35), m_concrete),
        ("Cover_Mid_02", (100, 500, 68), (1.2, 5.0, 1.35), m_concrete),
        ("Cover_Mid_03", (1200, -350, 70), (1.5, 5.5, 1.4), m_sandbag),
        ("Cover_Mid_04", (1800, 1000, 80), (2.6, 3.6, 1.6), m_sandbag),
        ("Cover_Plaza_Left", (3800, -1000, 70), (1.4, 5.5, 1.4), m_sandbag),
        ("Cover_Plaza_Right", (3900, 1000, 70), (1.4, 5.5, 1.4), m_sandbag),
        ("Cover_Citadel_Center", (5200, 0, 70), (1.5, 6.4, 1.4), m_concrete),
    ]
    for name, loc, scl, mat in covers:
        spawn_mesh(name, loc, scl, (0, 0, 0), mat)

    # 5. Objective 2 Iron Barricade + Red Explosive Fuel Barrels
    spawn_mesh("Objective2_IronBarricade", (2600.0, 0.0, 125.0), (2.2, 11.0, 2.5), (0, 0, 0), m_tank)
    for idx, by in enumerate([-320.0, 40.0, 340.0]):
        spawn_mesh(
            f"ExplosiveBarrel_{idx}",
            (2430.0, by, 70.0),
            (0.9, 0.9, 1.35),
            (0, 0, 0),
            m_hazard,
            "/Engine/BasicShapes/Cylinder.Cylinder",
        )

    # 6. Multi-Part Burning Tank Wrecks (Hull + Turret + Cannon Barrel + Fire Core)
    tanks = [
        ("TankWreck_South", (-800, -1100, 75), 24.0),
        ("TankWreck_Mid", (1600, 950, 75), -32.0),
        ("TankWreck_Plaza", (4400, -1150, 75), 40.0),
    ]
    for name, loc, yaw in tanks:
        spawn_mesh(f"{name}_Hull", loc, (6.0, 3.4, 1.5), (0, yaw, 0), m_tank)
        spawn_mesh(f"{name}_Turret", (loc[0], loc[1], loc[2] + 115), (2.8, 2.4, 1.0), (0, yaw + 22, 0), m_tank)
        spawn_mesh(
            f"{name}_Barrel",
            (loc[0] + 180, loc[1], loc[2] + 135),
            (0.28, 0.28, 4.2),
            (84, yaw + 22, 0),
            m_tank,
            "/Engine/BasicShapes/Cylinder.Cylinder",
        )
        spawn_fire_light(f"Fire_{name}", (loc[0], loc[1], loc[2] + 220.0), m_fire)

    # 7. PlayerStart & NavMeshBoundsVolume
    spawn_actor(unreal.PlayerStart, (-2200.0, 0.0, 120.0), (0.0, 0.0, 0.0), "PlayerStart_Infantry")
    nav = spawn_actor(unreal.NavMeshBoundsVolume, (2200.0, 0.0, 150.0), (0.0, 0.0, 0.0), "NavMesh_Sector4")
    if nav:
        nav.set_actor_scale3d(unreal.Vector(75.0, 50.0, 8.0))

    # 8. Spawn Alpha Squad (Allies) & Enemy Vanguard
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

    try:
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
            unreal.Vector(-2600.0, -250.0, 420.0),
            unreal.Rotator(-10.0, 5.0, 0.0),
        )
    except Exception:
        pass

    level_sub.save_current_level()
    unreal.log("=== SUCCESS: Gritty Sector 4 Warzone built & saved! ===")


if __name__ == "__main__":
    build_sector4()
