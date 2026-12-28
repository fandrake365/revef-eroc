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

    png_path = os.path.join(SOURCE_ASSETS_DIR, f"{name}.png")
    if not os.path.exists(png_path):
        write_gradient_png(
            png_path,
            tex_cfg["width"],
            tex_cfg["height"],
            tex_cfg["top_rgb"],
            tex_cfg["bottom_rgb"],
        )
        log(f"Generated stub PNG: {png_path}")

    existing = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    if existing and not FORCE_RECREATE:
        # Still re-import if the source PNG is newer than the asset file on disk.
        uasset_rel = asset_path.replace("/Game/", "") + ".uasset"
        uasset_path = os.path.join(PROJECT_DIR, "Content", uasset_rel)
        if os.path.exists(uasset_path) and os.path.getmtime(png_path) <= os.path.getmtime(uasset_path):
            log(f"Texture up to date, skipping: {asset_path}")
            return unreal.EditorAssetLibrary.load_asset(asset_path)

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


def _set_full_canvas_slot(slot) -> None:
    if not slot:
        return
    anchors = unreal.Anchors()
    anchors.minimum = unreal.Vector2D(0.0, 0.0)
    anchors.maximum = unreal.Vector2D(1.0, 1.0)
    slot.set_anchors(anchors)
    slot.set_offsets(unreal.Margin(0.0, 0.0, 0.0, 0.0))


def _set_button_style(btn, normal_rgb, hover_rgb, press_rgb) -> None:
    style = btn.get_editor_property("widget_style")
    for state_name, color in (
        ("normal", normal_rgb),
        ("hovered", hover_rgb),
        ("pressed", press_rgb),
    ):
        brush = style.get_editor_property(state_name)
        brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.ROUNDED_BOX)
        brush.set_editor_property("tint_color", unreal.SlateColor(unreal.LinearColor(*color)))
        outline = unreal.SlateBrushOutlineSettings()
        outline.set_editor_property("corner_radii", unreal.Vector4(6.0, 6.0, 6.0, 6.0))
        outline.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.FIXED_RADIUS)
        outline.set_editor_property("width", 1.5)
        outline.set_editor_property(
            "color", unreal.SlateColor(unreal.LinearColor(0.76, 0.70, 0.94, 0.55))
        )
        brush.set_editor_property("outline_settings", outline)
        style.set_editor_property(state_name, brush)
    btn.set_editor_property("widget_style", style)


def populate_title_widget_tree(widget_bp, screen_cfg: dict, textures: dict) -> None:
    """Populate the UMG widget tree using UE 5.9's WidgetBlueprintEditorSubsystem."""
    wb_subsys = unreal.get_editor_subsystem(unreal.WidgetBlueprintEditorSubsystem)
    tree_info = wb_subsys.get_widgets(widget_bp)
    existing_widgets = list(getattr(tree_info, "widgets", []))

    if existing_widgets and not FORCE_RECREATE:
        log(
            f"WidgetBlueprint {widget_bp.get_name()} already has "
            f"{len(existing_widgets)} widget(s), skipping layout."
        )
        return

    # Clear existing widgets if FORCE_RECREATE is enabled
    if existing_widgets and FORCE_RECREATE:
        root = existing_widgets[0].get_editor_property("widget")
        if root:
            wb_subsys.remove_widget(widget_bp, root)

    def add(cls, display_name: str, parent=None):
        info = wb_subsys.create_and_add_widget(widget_bp, cls, display_name, parent, -1)
        widget = info.get_editor_property("widget") if info else None
        if not widget:
            raise RuntimeError(f"Failed to create widget '{display_name}' ({cls.__name__})")
        return widget

    try:
        # Root Canvas
        canvas = add(unreal.CanvasPanel, "RootCanvas", None)

        # Full-bleed background art
        bg_img = add(unreal.Image, "BackgroundImage", canvas)
        bg_tex = textures.get("T_TitleBackground_Stub")
        if bg_tex:
            bg_brush = unreal.SlateBrush()
            bg_brush.set_editor_property("resource_object", bg_tex)
            bg_img.set_editor_property("brush", bg_brush)
        _set_full_canvas_slot(bg_img.get_editor_property("slot"))

        # Subtle dark scrim so logo & buttons stay legible over placeholder art
        scrim = add(unreal.Border, "ScrimOverlay", canvas)
        scrim.set_brush_color(unreal.LinearColor(0.03, 0.03, 0.07, 0.28))
        _set_full_canvas_slot(scrim.get_editor_property("slot"))

        # Centered menu stack
        vbox = add(unreal.VerticalBox, "MainMenuBox", canvas)
        vbox_slot = vbox.get_editor_property("slot")
        if vbox_slot:
            anchors = unreal.Anchors()
            anchors.minimum = unreal.Vector2D(0.5, 0.48)
            anchors.maximum = unreal.Vector2D(0.5, 0.48)
            vbox_slot.set_anchors(anchors)
            vbox_slot.set_alignment(unreal.Vector2D(0.5, 0.5))
            vbox_slot.set_auto_size(True)

        # Logo image (or fallback title text)
        logo_tex = textures.get("T_TitleLogo_Stub")
        if logo_tex:
            logo_img = add(unreal.Image, "LogoImage", vbox)
            logo_brush = unreal.SlateBrush()
            logo_brush.set_editor_property("resource_object", logo_tex)
            logo_brush.set_editor_property("image_size", unreal.Vector2D(768.0, 165.0))
            logo_img.set_editor_property("brush", logo_brush)
            logo_slot = logo_img.get_editor_property("slot")
            if logo_slot:
                logo_slot.set_padding(unreal.Margin(0.0, 0.0, 0.0, 36.0))
                logo_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)
        else:
            title_text = add(unreal.TextBlock, "TitleText", vbox)
            title_text.set_text(unreal.Text(screen_cfg["display_name"]))
            title_slot = title_text.get_editor_property("slot")
            if title_slot:
                title_slot.set_padding(unreal.Margin(0.0, 0.0, 0.0, 24.0))
                title_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

        # Menu buttons container
        btn_box = add(unreal.VerticalBox, "ButtonList", vbox)
        btn_box_slot = btn_box.get_editor_property("slot")
        if btn_box_slot:
            btn_box_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

        for label in screen_cfg.get("buttons", []):
            size_box = add(unreal.SizeBox, f"SizeBox_{label}", btn_box)
            size_box.set_width_override(280.0)
            size_box.set_height_override(52.0)
            sb_slot = size_box.get_editor_property("slot")
            if sb_slot:
                sb_slot.set_padding(unreal.Margin(0.0, 8.0, 0.0, 8.0))
                sb_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_CENTER)

            btn = add(unreal.Button, f"Btn_{label}", size_box)
            _set_button_style(
                btn,
                normal_rgb=(0.11, 0.10, 0.20, 0.78),
                hover_rgb=(0.24, 0.20, 0.40, 0.90),
                press_rgb=(0.16, 0.13, 0.28, 0.95),
            )
            wb_subsys.toggle_widget_as_variable(widget_bp, btn, True, True)

            btn_text = add(unreal.TextBlock, f"Txt_{label}", btn)
            btn_text.set_text(unreal.Text(label.upper()))
            btn_text.set_color_and_opacity(
                unreal.SlateColor(unreal.LinearColor(0.95, 0.93, 1.0, 1.0))
            )
            font_info = btn_text.get_editor_property("font")
            font_info.set_editor_property("size", 20)
            btn_text.set_editor_property("font", font_info)

        # Bottom-right version / draft watermark
        ver_text = add(unreal.TextBlock, "VersionText", canvas)
        ver_text.set_text(unreal.Text("v0.1.0-draft  |  TEMPORARY ASSETS"))
        ver_text.set_color_and_opacity(
            unreal.SlateColor(unreal.LinearColor(0.80, 0.78, 0.90, 0.55))
        )
        ver_font = ver_text.get_editor_property("font")
        ver_font.set_editor_property("size", 14)
        ver_text.set_editor_property("font", ver_font)
        ver_slot = ver_text.get_editor_property("slot")
        if ver_slot:
            anchors = unreal.Anchors()
            anchors.minimum = unreal.Vector2D(1.0, 1.0)
            anchors.maximum = unreal.Vector2D(1.0, 1.0)
            ver_slot.set_anchors(anchors)
            ver_slot.set_alignment(unreal.Vector2D(1.0, 1.0))
            ver_slot.set_offsets(unreal.Margin(-28.0, -20.0, 0.0, 0.0))
            ver_slot.set_auto_size(True)

        compiled = wb_subsys.compile_widget_blueprint(widget_bp)
        log(f"Populated UMG widget tree for {widget_bp.get_name()} (compiled={compiled})")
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
