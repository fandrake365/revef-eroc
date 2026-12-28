"""
Imports Sun (slonce.obj) and Moon (moon.obj) meshes and NASA textures into UE 5.9,
creates M_Sun and M_Moon materials, assigns them to the static meshes,
and places both meshes in /Game/Maps/L_Gameplay.
"""

import os
import unreal

PROJECT_DIR = os.path.normpath(unreal.Paths.project_dir())
MESHES_DIR = os.path.join(PROJECT_DIR, "SourceAssets", "Meshes")
TEXTURES_DIR = os.path.join(PROJECT_DIR, "SourceAssets", "Textures")


def log(msg: str) -> None:
    unreal.log(f"[Celestial] {msg}")


def ensure_dir(content_path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(content_path):
        unreal.EditorAssetLibrary.make_directory(content_path)


def import_asset(src_path: str, dest_pkg: str, dest_name: str, is_mesh: bool = False):
    ensure_dir(dest_pkg)
    asset_path = f"{dest_pkg}/{dest_name}"
    task = unreal.AssetImportTask()
    task.filename = src_path
    task.destination_path = dest_pkg
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True

    if is_mesh:
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_textures = False
        opts.import_materials = False
        opts.import_as_skeletal = False
        task.options = opts

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = unreal.EditorAssetLibrary.load_asset(asset_path)
    if asset:
        log(f"Imported: {asset_path}")
    else:
        unreal.log_warning(f"[Celestial] Failed to import: {asset_path}")
    return asset


def create_textured_material(mat_pkg: str, mat_name: str, texture, emissive_strength: float = 0.0):
    ensure_dir(mat_pkg)
    mat_path = f"{mat_pkg}/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(mat_path):
        mat = unreal.EditorAssetLibrary.load_asset(mat_path)
    else:
        factory = unreal.MaterialFactoryNew()
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            mat_name, mat_pkg, unreal.Material, factory
        )

    if not mat:
        unreal.log_warning(f"[Celestial] Failed to create material: {mat_path}")
        return None

    mel = unreal.MaterialEditingLibrary
    mel.delete_all_material_expressions(mat)

    tex_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -400, 0)
    if texture:
        tex_node.set_editor_property("texture", texture)
    mel.connect_material_property(tex_node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    if emissive_strength > 0.0:
        mul_node = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 150)
        mul_node.set_editor_property("const_b", emissive_strength)
        mel.connect_material_expressions(tex_node, "RGB", mul_node, "A")
        mel.connect_material_property(mul_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created/updated material: {mat_path}")
    return mat


def assign_material_to_mesh(mesh, mat) -> None:
    if not mesh or not mat:
        return
    num_mats = mesh.get_num_sections(0) if hasattr(mesh, "get_num_sections") else 1
    for i in range(max(1, num_mats)):
        mesh.set_material(i, mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
    log(f"Assigned {mat.get_name()} to {mesh.get_name()}")


def place_in_gameplay_map(sun_mesh, moon_mesh) -> None:
    level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    map_path = "/Game/Maps/L_Gameplay"
    level_subsys.load_level(map_path)

    # Remove previous instances if re-running
    for actor in list(actor_subsys.get_all_level_actors()):
        if actor.get_actor_label() in ("SunCelestialMesh", "MoonCelestialMesh"):
            actor_subsys.destroy_actor(actor)

    for label, mesh, loc, scale in (
        ("SunCelestialMesh", sun_mesh, (2600.0, -1200.0, 1200.0), (5.0, 5.0, 5.0)),
        ("MoonCelestialMesh", moon_mesh, (-2200.0, 1500.0, 1100.0), (3.5, 3.5, 3.5)),
    ):
        if not mesh:
            continue
        actor = actor_subsys.spawn_actor_from_class(
            unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(0.0, 0.0, 0.0)
        )
        if actor:
            actor.set_actor_label(label)
            smc = actor.get_component_by_class(unreal.StaticMeshComponent)
            if smc:
                smc.set_static_mesh(mesh)
                smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            actor.set_actor_scale3d(unreal.Vector(*scale))
            log(f"Placed {label} at {loc} scale={scale}")

    level_subsys.save_current_level()
    log(f"Saved map: {map_path}")


def main() -> None:
    sun_tex = import_asset(os.path.join(TEXTURES_DIR, "T_Sun_NASA.jpg"), "/Game/Textures", "T_Sun_NASA")
    moon_tex = import_asset(os.path.join(TEXTURES_DIR, "T_Moon_NASA.jpg"), "/Game/Textures", "T_Moon_NASA")

    sun_mesh = import_asset(os.path.join(MESHES_DIR, "slonce.obj"), "/Game/Meshes", "SM_Sun", is_mesh=True)
    moon_mesh = import_asset(os.path.join(MESHES_DIR, "moon.obj"), "/Game/Meshes", "SM_Moon", is_mesh=True)

    sun_mat = create_textured_material("/Game/Materials", "M_Sun", sun_tex, emissive_strength=2.5)
    moon_mat = create_textured_material("/Game/Materials", "M_Moon", moon_tex, emissive_strength=0.25)

    assign_material_to_mesh(sun_mesh, sun_mat)
    assign_material_to_mesh(moon_mesh, moon_mat)

    place_in_gameplay_map(sun_mesh, moon_mesh)
    log("Celestial mesh import and placement complete.")


if __name__ == "__main__":
    main()
