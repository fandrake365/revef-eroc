"""
Global screen initialization script for RevefEroc (Unreal Engine 5.9, C++).

Run via UnrealEditor-Cmd:
    UnrealEditor-Cmd.exe RevefEroc.uproject -ExecutePythonScript="Scripts/init_screens.py" -unattended -nop4 -nosplash -NullRHI

Or inside Unreal Editor Output Log (Python):
    py "Scripts/init_screens.py"

All screen logic lives in C++ under Source/RevefEroc/:
  - TitleGameMode / TitleScreenWidget  (/Script/RevefEroc.TitleGameMode)
  - RevefErocSaveGame                  (/Script/RevefEroc.RevefErocSaveGame)
  - GameplayGameMode / SpherePlayerPawn (/Script/RevefEroc.GameplayGameMode)
"""

import os
import unreal

FORCE_RECREATE = False

PROJECT_DIR = os.path.normpath(unreal.Paths.project_dir())
SOURCE_ASSETS_DIR = os.path.join(PROJECT_DIR, "SourceAssets", "UI")

SCREENS = [
    {
        "id": "title",
        "map_path": "/Game/Maps/L_TitleScreen",
        "gamemode_class_path": "/Script/RevefEroc.TitleGameMode",
        "map_kind": "title",
        "stub_textures": [
            {
                "name": "T_TitleBackground_Stub",
                "package_path": "/Game/UI/Assets",
            },
            {
                "name": "T_TitleLogo_Stub",
                "package_path": "/Game/UI/Assets",
            },
        ],
    },
    {
        "id": "gameplay",
        "map_path": "/Game/Maps/L_Gameplay",
        "gamemode_class_path": "/Script/RevefEroc.GameplayGameMode",
        "map_kind": "gameplay_plane",
    },
]


def log(msg: str) -> None:
    unreal.log(f"[InitScreens] {msg}")


def log_warn(msg: str) -> None:
    unreal.log_warning(f"[InitScreens] {msg}")


def ensure_directory(content_path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(content_path):
        unreal.EditorAssetLibrary.make_directory(content_path)
        log(f"Created directory: {content_path}")


def ensure_stub_texture(tex_cfg: dict) -> None:
    name = tex_cfg["name"]
    pkg_path = tex_cfg["package_path"]
    asset_path = f"{pkg_path}/{name}"

    ensure_directory(pkg_path)
    png_path = os.path.join(SOURCE_ASSETS_DIR, f"{name}.png")
    if not os.path.exists(png_path):
        log_warn(f"Source PNG missing, skipping import: {png_path}")
        return

    if unreal.EditorAssetLibrary.does_asset_exist(asset_path) and not FORCE_RECREATE:
        uasset_rel = asset_path.replace("/Game/", "") + ".uasset"
        uasset_path = os.path.join(PROJECT_DIR, "Content", uasset_rel)
        if os.path.exists(uasset_path) and os.path.getmtime(png_path) <= os.path.getmtime(uasset_path):
            log(f"Texture up to date, skipping: {asset_path}")
            return

    task = unreal.AssetImportTask()
    task.filename = png_path
    task.destination_path = pkg_path
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    task.save = True

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    log(f"Imported texture: {asset_path}")


def spawn_static_mesh_actor(actor_subsys, mesh_path: str, label: str, loc, scale, rot=None):
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    actor = actor_subsys.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(*loc),
        unreal.Rotator(*(rot or (0.0, 0.0, 0.0))),
    )
    if actor:
        actor.set_actor_label(label)
        smc = actor.get_component_by_class(unreal.StaticMeshComponent)
        if smc and mesh:
            smc.set_static_mesh(mesh)
            smc.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
            smc.set_collision_profile_name("BlockAll")
        actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor


def ensure_map(screen_cfg: dict) -> bool:
    map_path = screen_cfg["map_path"]
    pkg_path, _ = map_path.rsplit("/", 1)
    ensure_directory(pkg_path)

    level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    editor_subsys = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

    exists = unreal.EditorAssetLibrary.does_asset_exist(map_path)
    if exists and not FORCE_RECREATE:
        level_subsys.load_level(map_path)
    else:
        if not level_subsys.new_level(map_path):
            log_warn(f"Failed to create level: {map_path}")
            return False

        map_kind = screen_cfg.get("map_kind", "title")
        if map_kind == "title":
            ps = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0.0, 0.0, 100.0))
            if ps:
                ps.set_actor_label("TitlePlayerStart")
            cam = actor_subsys.spawn_actor_from_class(
                unreal.CameraActor, unreal.Vector(-300.0, 0.0, 120.0), unreal.Rotator(0.0, 0.0, 0.0)
            )
            if cam:
                cam.set_actor_label("TitleStubCamera")
        elif map_kind == "gameplay_plane":
            # Basic 3D lighting
            sun = actor_subsys.spawn_actor_from_class(
                unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 500.0), unreal.Rotator(-45.0, -30.0, 0.0)
            )
            if sun:
                sun.set_actor_label("SunLight")
            sky_light = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 400.0))
            if sky_light:
                sky_light.set_actor_label("SkyLight")
            actor_subsys.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0))

            # Ground plane with collision (3000 x 3000 units)
            spawn_static_mesh_actor(
                actor_subsys,
                "/Engine/BasicShapes/Plane.Plane",
                "GroundPlane",
                (0.0, 0.0, 0.0),
                (30.0, 30.0, 1.0),
            )

            # Four boundary walls with collision so linear sphere movement clearly stops at edges
            spawn_static_mesh_actor(actor_subsys, "/Engine/BasicShapes/Cube.Cube", "Wall_North", (1500.0, 0.0, 75.0), (1.0, 31.0, 1.5))
            spawn_static_mesh_actor(actor_subsys, "/Engine/BasicShapes/Cube.Cube", "Wall_South", (-1500.0, 0.0, 75.0), (1.0, 31.0, 1.5))
            spawn_static_mesh_actor(actor_subsys, "/Engine/BasicShapes/Cube.Cube", "Wall_East", (0.0, 1500.0, 75.0), (31.0, 1.0, 1.5))
            spawn_static_mesh_actor(actor_subsys, "/Engine/BasicShapes/Cube.Cube", "Wall_West", (0.0, -1500.0, 75.0), (31.0, 1.0, 1.5))

            # Center obstacle cube for testing collision immediately
            spawn_static_mesh_actor(actor_subsys, "/Engine/BasicShapes/Cube.Cube", "TestObstacle", (400.0, 0.0, 50.0), (1.5, 1.5, 1.0))

            # Player start just above ground plane
            ps = actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0.0, 0.0, 52.0))
            if ps:
                ps.set_actor_label("GameplayPlayerStart")

    # Always ensure DefaultGameMode points to the C++ GameMode class
    gm_class_path = screen_cfg.get("gamemode_class_path")
    if gm_class_path:
        gm_class = unreal.load_class(None, gm_class_path)
        world = editor_subsys.get_editor_world()
        if world and gm_class:
            world_settings = world.get_world_settings()
            world_settings.set_editor_property("default_game_mode", gm_class)
            log(f"Assigned DefaultGameMode={gm_class_path} on {map_path}")
        else:
            log_warn(f"Could not resolve GameMode class '{gm_class_path}' for {map_path}")

    saved = level_subsys.save_current_level()
    if saved:
        log(f"Saved map: {map_path}")
    else:
        log_warn(f"Failed to save map: {map_path}")
    return saved


def init_screen(screen_cfg: dict) -> None:
    log(f"--- Initializing screen: {screen_cfg['id']} ---")
    for tex_cfg in screen_cfg.get("stub_textures", []):
        ensure_stub_texture(tex_cfg)
    ensure_map(screen_cfg)


def main() -> None:
    log(f"Starting global screen initialization ({len(SCREENS)} screen(s) defined)")
    for screen_cfg in SCREENS:
        init_screen(screen_cfg)
    log("Global screen initialization complete.")


if __name__ == "__main__":
    main()
