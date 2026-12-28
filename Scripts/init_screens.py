"""
Global screen initialization script for RevefEroc (Unreal Engine 5.9).

Run via UnrealEditor-Cmd:
    UnrealEditor-Cmd.exe RevefEroc.uproject -ExecutePythonScript="Scripts/init_screens.py" -unattended -nop4 -nosplash -NullRHI

Or inside Unreal Editor Output Log (Python):
    py "Scripts/init_screens.py"

Add new screens to SCREENS below and re-run; existing assets are preserved unless FORCE_RECREATE is True.
"""

import os
import struct
import zlib
import unreal

FORCE_RECREATE = False

PROJECT_DIR = os.path.normpath(unreal.Paths.project_dir())
SOURCE_ASSETS_DIR = os.path.join(PROJECT_DIR, "SourceAssets", "UI")

# Global registry of screens to initialize.
# Extend this list to bootstrap additional screens (e.g. gameplay, options, pause, credits).
SCREENS = [
    {
        "id": "title",
        "display_name": "REVEF EROC",
        "subtitle": "Title Screen Stub",
        "map_path": "/Game/Maps/L_TitleScreen",
        "widget_path": "/Game/UI/Screens/WBP_TitleScreen",
        "gamemode_path": "/Game/Core/GM_TitleScreen",
        "is_default_map": True,
        "stub_textures": [
            {
                "name": "T_TitleBackground_Stub",
                "package_path": "/Game/UI/Assets",
                "width": 1280,
                "height": 720,
                "top_rgb": (18, 24, 38),
                "bottom_rgb": (48, 32, 62),
            },
            {
                "name": "T_TitleLogo_Stub",
                "package_path": "/Game/UI/Assets",
                "width": 512,
                "height": 128,
                "top_rgb": (220, 180, 90),
                "bottom_rgb": (160, 100, 40),
            },
        ],
        "buttons": ["Play", "Options", "Quit"],
    }
]


def log(msg: str) -> None:
    unreal.log(f"[InitScreens] {msg}")


def log_warn(msg: str) -> None:
    unreal.log_warning(f"[InitScreens] {msg}")


def ensure_directory(content_path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(content_path):
        unreal.EditorAssetLibrary.make_directory(content_path)
        log(f"Created directory: {content_path}")


def write_gradient_png(filepath: str, width: int, height: int, top_rgb, bottom_rgb) -> None:
    """Write a simple vertical gradient PNG using only Python stdlib."""
    os.makedirs(os.path.dirname(filepath), exist_ok=True)

    raw_rows = bytearray()
    for y in range(height):
        t = y / max(1, height - 1)
        r = int(top_rgb[0] + (bottom_rgb[0] - top_rgb[0]) * t)
        g = int(top_rgb[1] + (bottom_rgb[1] - top_rgb[1]) * t)
        b = int(top_rgb[2] + (bottom_rgb[2] - top_rgb[2]) * t)
        raw_rows.append(0)  # filter type 0 (None)
        raw_rows.extend(bytes((r, g, b)) * width)

    def png_chunk(chunk_type: bytes, data: bytes) -> bytes:
        crc = zlib.crc32(chunk_type + data) & 0xFFFFFFFF
        return struct.pack("!I", len(data)) + chunk_type + data + struct.pack("!I", crc)

    ihdr = struct.pack("!IIBBBBB", width, height, 8, 2, 0, 0, 0)
    compressed = zlib.compress(bytes(raw_rows), level=6)

    with open(filepath, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(png_chunk(b"IHDR", ihdr))
        f.write(png_chunk(b"IDAT", compressed))
        f.write(png_chunk(b"IEND", b""))


def ensure_stub_texture(tex_cfg: dict) -> unreal.Object:
    name = tex_cfg["name"]
    pkg_path = tex_cfg["package_path"]
    asset_path = f"{pkg_path}/{name}"

    ensure_directory(pkg_path)

    if unreal.EditorAssetLibrary.does_asset_exist(asset_path) and not FORCE_RECREATE:
        log(f"Texture exists, skipping: {asset_path}")
        return unreal.EditorAssetLibrary.load_asset(asset_path)

    png_path = os.path.join(SOURCE_ASSETS_DIR, f"{name}.png")
    if not os.path.exists(png_path) or FORCE_RECREATE:
        write_gradient_png(
            png_path,
            tex_cfg["width"],
            tex_cfg["height"],
            tex_cfg["top_rgb"],
            tex_cfg["bottom_rgb"],
        )
        log(f"Generated stub PNG: {png_path}")

    task = unreal.AssetImportTask()
    task.filename = png_path
    task.destination_path = pkg_path
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    task.save = True

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    asset = unreal.EditorAssetLibrary.load_asset(asset_path)
    if asset:
        log(f"Imported stub texture: {asset_path}")
    else:
        log_warn(f"Failed to import stub texture: {asset_path}")
    return asset


def populate_title_widget_tree(widget_bp, screen_cfg: dict, textures: dict) -> None:
    """Populate the UMG widget tree with stub layout elements if supported by UE Python API."""
    widget_tree = getattr(widget_bp, "widget_tree", None)
    if widget_tree is None:
        try:
            widget_tree = widget_bp.get_editor_property("widget_tree")
        except Exception:
            widget_tree = None

    if widget_tree is None:
        log_warn(
            f"WidgetTree not directly accessible via Python on {widget_bp.get_name()}; "
            "created empty WidgetBlueprint stub."
        )
        return

    try:
        root_existing = widget_tree.get_editor_property("root_widget")
    except Exception:
        root_existing = None

    if root_existing is not None and not FORCE_RECREATE:
        log(f"WidgetTree already has root widget on {widget_bp.get_name()}, skipping layout.")
        return

    try:
        canvas = unreal.new_object(unreal.CanvasPanel, widget_tree)
        canvas.rename("RootCanvas")
        widget_tree.set_editor_property("root_widget", canvas)

        # Background image
        bg_tex = textures.get("T_TitleBackground_Stub")
        bg_img = unreal.new_object(unreal.Image, widget_tree)
        bg_img.rename("BackgroundImage")
        if bg_tex:
            brush = unreal.SlateBrush()
            brush.set_editor_property("resource_object", bg_tex)
            bg_img.set_editor_property("brush", brush)
        bg_slot = canvas.add_child_to_canvas(bg_img)
        if bg_slot:
            anchors = unreal.Anchors()
            anchors.minimum = unreal.Vector2D(0.0, 0.0)
            anchors.maximum = unreal.Vector2D(1.0, 1.0)
            bg_slot.set_anchors(anchors)
            bg_slot.set_offsets(unreal.Margin(0.0, 0.0, 0.0, 0.0))

        # Centered vertical box for logo / title / buttons
        vbox = unreal.new_object(unreal.VerticalBox, widget_tree)
        vbox.rename("MainMenuBox")
        vbox_slot = canvas.add_child_to_canvas(vbox)
        if vbox_slot:
            anchors = unreal.Anchors()
            anchors.minimum = unreal.Vector2D(0.5, 0.5)
            anchors.maximum = unreal.Vector2D(0.5, 0.5)
            vbox_slot.set_anchors(anchors)
            vbox_slot.set_alignment(unreal.Vector2D(0.5, 0.5))
            vbox_slot.set_auto_size(True)

        # Stub logo image
        logo_tex = textures.get("T_TitleLogo_Stub")
        if logo_tex:
            logo_img = unreal.new_object(unreal.Image, widget_tree)
            logo_img.rename("LogoImage")
            logo_brush = unreal.SlateBrush()
            logo_brush.set_editor_property("resource_object", logo_tex)
            logo_brush.set_editor_property("image_size", unreal.Vector2D(384.0, 96.0))
            logo_img.set_editor_property("brush", logo_brush)
            logo_slot = vbox.add_child_to_vertical_box(logo_img)
            if logo_slot:
                logo_slot.set_padding(unreal.Margin(0.0, 0.0, 0.0, 16.0))
                logo_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

        # Title text
        title_text = unreal.new_object(unreal.TextBlock, widget_tree)
        title_text.rename("TitleText")
        title_text.set_text(unreal.Text(screen_cfg["display_name"]))
        title_slot = vbox.add_child_to_vertical_box(title_text)
        if title_slot:
            title_slot.set_padding(unreal.Margin(0.0, 0.0, 0.0, 8.0))
            title_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

        # Subtitle text
        subtitle_text = unreal.new_object(unreal.TextBlock, widget_tree)
        subtitle_text.rename("SubtitleText")
        subtitle_text.set_text(unreal.Text(screen_cfg.get("subtitle", "")))
        sub_slot = vbox.add_child_to_vertical_box(subtitle_text)
        if sub_slot:
            sub_slot.set_padding(unreal.Margin(0.0, 0.0, 0.0, 24.0))
            sub_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

        # Stub menu buttons
        for label in screen_cfg.get("buttons", []):
            btn = unreal.new_object(unreal.Button, widget_tree)
            btn.rename(f"Btn_{label}")
            btn_text = unreal.new_object(unreal.TextBlock, widget_tree)
            btn_text.rename(f"Txt_{label}")
            btn_text.set_text(unreal.Text(label))
            btn.add_child(btn_text)
            btn_slot = vbox.add_child_to_vertical_box(btn)
            if btn_slot:
                btn_slot.set_padding(unreal.Margin(0.0, 6.0, 0.0, 6.0))
                btn_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

        log(f"Populated UMG widget tree for {widget_bp.get_name()}")
    except Exception as exc:
        log_warn(f"Could not fully populate widget tree on {widget_bp.get_name()}: {exc}")


def ensure_widget_blueprint(screen_cfg: dict, textures: dict):
    widget_path = screen_cfg["widget_path"]
    pkg_path, asset_name = widget_path.rsplit("/", 1)
    ensure_directory(pkg_path)

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    if unreal.EditorAssetLibrary.does_asset_exist(widget_path) and not FORCE_RECREATE:
        log(f"WidgetBlueprint exists, skipping create: {widget_path}")
        widget_bp = unreal.EditorAssetLibrary.load_asset(widget_path)
    else:
        factory = unreal.WidgetBlueprintFactory()
        factory.set_editor_property("parent_class", unreal.UserWidget)
        widget_bp = asset_tools.create_asset(
            asset_name, pkg_path, unreal.WidgetBlueprint, factory
        )
        if not widget_bp:
            log_warn(f"Failed to create WidgetBlueprint: {widget_path}")
            return None
        log(f"Created WidgetBlueprint: {widget_path}")

    populate_title_widget_tree(widget_bp, screen_cfg, textures)
    unreal.EditorAssetLibrary.save_loaded_asset(widget_bp, only_if_is_dirty=False)
    return widget_bp


def ensure_gamemode_blueprint(screen_cfg: dict):
    gm_path = screen_cfg.get("gamemode_path")
    if not gm_path:
        return None

    pkg_path, asset_name = gm_path.rsplit("/", 1)
    ensure_directory(pkg_path)

    if unreal.EditorAssetLibrary.does_asset_exist(gm_path) and not FORCE_RECREATE:
        log(f"GameMode exists, skipping: {gm_path}")
        return unreal.EditorAssetLibrary.load_asset(gm_path)

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.GameModeBase)
    gm_bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        asset_name, pkg_path, unreal.Blueprint, factory
    )
    if gm_bp:
        unreal.EditorAssetLibrary.save_loaded_asset(gm_bp, only_if_is_dirty=False)
        log(f"Created GameMode Blueprint: {gm_path}")
    else:
        log_warn(f"Failed to create GameMode Blueprint: {gm_path}")
    return gm_bp


def ensure_stub_map(screen_cfg: dict, gamemode_bp=None) -> bool:
    map_path = screen_cfg["map_path"]
    pkg_path, _ = map_path.rsplit("/", 1)
    ensure_directory(pkg_path)

    if unreal.EditorAssetLibrary.does_asset_exist(map_path) and not FORCE_RECREATE:
        log(f"Map exists, skipping: {map_path}")
        return True

    level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if not level_subsys.new_level(map_path):
        log_warn(f"Failed to create level: {map_path}")
        return False

    # Add minimal stub actors so the map is inspectable in editor
    player_start = actor_subsys.spawn_actor_from_class(
        unreal.PlayerStart, unreal.Vector(0.0, 0.0, 100.0)
    )
    if player_start:
        player_start.set_actor_label("TitlePlayerStart")

    camera = actor_subsys.spawn_actor_from_class(
        unreal.CameraActor, unreal.Vector(-300.0, 0.0, 120.0), unreal.Rotator(0.0, 0.0, 0.0)
    )
    if camera:
        camera.set_actor_label("TitleStubCamera")

    # Assign GameMode override if created
    if gamemode_bp:
        try:
            world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
            if world:
                world_settings = world.get_world_settings()
                gm_class = gamemode_bp.generated_class()
                world_settings.set_editor_property("default_game_mode", gm_class)
                log(f"Assigned DefaultGameMode on {map_path}")
        except Exception as exc:
            log_warn(f"Could not assign DefaultGameMode on {map_path}: {exc}")

    saved = level_subsys.save_current_level()
    if saved:
        log(f"Saved stub map: {map_path}")
    else:
        log_warn(f"Failed to save stub map: {map_path}")
    return saved


def init_screen(screen_cfg: dict) -> None:
    log(f"--- Initializing screen: {screen_cfg['id']} ---")
    textures = {}
    for tex_cfg in screen_cfg.get("stub_textures", []):
        tex = ensure_stub_texture(tex_cfg)
        if tex:
            textures[tex_cfg["name"]] = tex

    ensure_widget_blueprint(screen_cfg, textures)
    gm_bp = ensure_gamemode_blueprint(screen_cfg)
    ensure_stub_map(screen_cfg, gm_bp)


def main() -> None:
    log(f"Starting global screen initialization ({len(SCREENS)} screen(s) defined)")
    for screen_cfg in SCREENS:
        init_screen(screen_cfg)
    log("Global screen initialization complete.")


if __name__ == "__main__":
    main()
