#!/usr/bin/env python3
"""
make_azathoth_skin.py — Builds the bespoke High-Contrast Obsidian & Bone Mastering Console
MPC Plugin Skin under plugins/Azathoth/skins/ (TUI.json, Q-Links.json, artwork, meters, kit PNGs).

Workflow whenever ui.json or parameter definitions change:
  1. python tools/build.py plugins/Azathoth --target native
  2. python plugins/Azathoth/bin/make_azathoth_skin.py
  3. python tools/build.py plugins/Azathoth
"""

import os
import shutil
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PLUGIN_DIR = os.path.dirname(SCRIPT_DIR)
REPO_DIR   = os.path.dirname(os.path.dirname(PLUGIN_DIR))
TOOLS_DIR  = os.path.join(REPO_DIR, "tools")

sys.path.insert(0, TOOLS_DIR)
import gen_ui  # noqa: E402

PARAMS_JSON = os.path.join(PLUGIN_DIR, "build", "params.json")
UI_JSON     = os.path.join(PLUGIN_DIR, "ui.json")
ASSETS_DIR  = os.path.join(PLUGIN_DIR, "assets")
SKINS_DIR   = os.path.join(PLUGIN_DIR, "skins")
KIT_CACHE   = os.path.join(PLUGIN_DIR, "build")

# High-Contrast Obsidian & Bone Mastering Palette
AZ_STYLE = {
    "background": "ff101217",  # Deep Anodized Obsidian
    "accent":     "ffff9a1f",  # Permalloy Iron Amber
    "text":       "fff4f1ea",  # High-Contrast Bone White (values)
    "muted":      "ffd0d5df",  # Cold Silver-Bone (labels — readable under studio lights!)
}

# Page 1 (MASTER) Bank 0 Macro Deck geometry (exact 10 px Q-Link padding on all 4 sides)
MACRO_SLOT_W = 286
MACRO_SLOT_H = 318
MACRO_XS     = [32, 342, 652, 962]
MACRO_Y      = 278
MACRO_IMG_SZ = 216
MACRO_FRAMES = 25

# Inset 4x4 grid for Pages 2..3 (SCULPT, UTILITY) — strictly clear of 0..44 & 1236..1280 side rails
AZ_SLOT_W    = 274
AZ_SLOT_H    = 107
AZ_SLOT_X    = [62, 356, 650, 944]
AZ_SLOT_Y    = [46, 192, 338, 484]
AZ_QLINK_PAD = 8

PAGE_BGS = {
    "MASTER":  "bg_master.jpg",
    "SCULPT":  "bg_sculpt.jpg",
    "UTILITY": "bg_utility.jpg",
}

# Direct-tap backlit hardware buttons on Page 1 (all strictly outside Q-Link rect y=268..606!)
VOICING_BUTTONS = [
    (0, "Voicing MASTER", "btn_voic_0_on.png", "btn_voic_0_off.png", "366 40 106 46"),
    (1, "Voicing IRON",   "btn_voic_1_on.png", "btn_voic_1_off.png", "480 40 106 46"),
    (2, "Voicing CLUB",   "btn_voic_2_on.png", "btn_voic_2_off.png", "594 40 106 46"),
]

AUDITION_BUTTONS = [
    (0, "Aud STEREO", "btn_aud_0_on.png", "btn_aud_0_off.png", "726 40 98 46"),
    (1, "Aud MONO",   "btn_aud_1_on.png", "btn_aud_1_off.png", "831 40 98 46"),
    (2, "Aud MID",    "btn_aud_2_on.png", "btn_aud_2_off.png", "936 40 98 46"),
    (3, "Aud SIDE",   "btn_aud_3_on.png", "btn_aud_3_off.png", "1041 40 98 46"),
    (4, "Aud DELTA",  "btn_aud_4_on.png", "btn_aud_4_off.png", "1146 40 98 46"),
]

AUTOGAIN_BUTTONS = [
    (0, "AG OFF",  "btn_ag_0_on.png", "btn_ag_0_off.png", "154 116 82 38"),
    (1, "AG AUTO", "btn_ag_1_on.png", "btn_ag_1_off.png", "242 116 82 38"),
    (2, "AG LOCK", "btn_ag_2_on.png", "btn_ag_2_off.png", "330 116 82 38"),
]

MATCH_BUTTON = ("Match Out", "btn_match_on.png", "btn_match_off.png", "424 116 116 38")

# 4 Live 25-frame Telemetry Filmstrips (non-interactive, hardware-proven Knob FilmStrip pattern)
METERS = [
    ("azMeterAg",   "AG Meter",   "mtr_autogain.png", 25, "34 164 508 78",   508, 78),
    ("azMeterCorr", "Corr Meter", "mtr_corr.png",     25, "574 164 344 78",  344, 78),
    ("azMeterGr",   "Glue GR",    "mtr_gr.png",       25, "950 164 296 78",  296, 78),
    ("azMeterClip", "Clip Meter", "mtr_clip.png",     25, "1084 116 162 38", 162, 38),
]


def az_macro_label(label_type, colour, height, font_style="Bold", text_case="Original"):
    return gen_ui.obj(
        ("version", 1),
        ("textStyle", gen_ui.obj(
            ("version", 1),
            ("font", gen_ui.obj(("version", 1), ("name", "Titillium Web"), ("style", font_style), ("height", float(height)))),
            ("colour", colour),
            ("justification", "horizontallyCentred verticallyCentred"),
            ("case", text_case),
        )),
        ("type", label_type),
        ("handleName", "Data"),
    )


def az_macro_component(idx, style):
    """Custom 286x318 animated Azathoth Bank 0 mastering dial."""
    strip = "az_macro_%d.png" % idx
    kx = (MACRO_SLOT_W - MACRO_IMG_SZ) // 2  # 35
    ky = 46
    is_bipolar = (idx < 3)
    val_col = "ff28d7f0" if idx in (1, 3) else "ffffb63a"
    overlay = "knob overlay bipolar" if is_bipolar else "knob overlay"
    children = [
        gen_ui.entry("focus", "Focus", gen_ui.focus_data(style["accent"]),
                     "0 0 %d %d" % (MACRO_SLOT_W, MACRO_SLOT_H), "No", "Show", "WhenFocussed"),
        gen_ui.entry("name", "Label",
                     az_macro_label("Name", style["text"], 28.0, "Bold", "Upper Case"),
                     "0 6 %d 34" % MACRO_SLOT_W, "No", "Show", "Always"),
        gen_ui.entry("knob", "Knob",
                     gen_ui.knob_filmstrip_data(strip, MACRO_FRAMES),
                     "%d %d %d %d" % (kx, ky, MACRO_IMG_SZ, MACRO_IMG_SZ), "No", "Show", "Always"),
        gen_ui.entry("value", "Label",
                     az_macro_label("Value", val_col, 28.0, "Bold", "Original"),
                     "0 270 %d 38" % MACRO_SLOT_W, "No", "Show", "Always"),
    ]
    return gen_ui.component_definition(gen_ui.control_actions(overlay), children, "00000000")


def az_meter_component(strip_img, num_frames, w, h):
    """Non-interactive hardware-proven FilmStrip meter wrapper (ignoreMousePresses=True)."""
    child = gen_ui.entry(
        "strip", "Knob",
        gen_ui.knob_filmstrip_data(strip_img, num_frames),
        "0 0 %d %d" % (w, h),
        "No", "Show", "Always"
    )
    return gen_ui.obj(
        ("version", 2),
        ("actions", []),
        ("backgroundData", gen_ui.obj(
            ("version", 1),
            ("focussed",   gen_ui.obj(("version", 1), ("colour", "00000000"), ("image", ""))),
            ("unfocussed", gen_ui.obj(("version", 1), ("colour", "00000000"), ("image", ""))),
        )),
        ("ignoreMousePresses", True),
        ("disableCoarseDataWheel", True),
        ("componentsData", [child]),
    )


def master_tab_component(page, style, table):
    children = []

    # Direct-tap Voicing radio group (3 buttons)
    p_voic = table.lookup("Voicing", UI_JSON)
    for btn_id, bname, on_img, off_img, bbounds in VOICING_BUTTONS:
        children.append(gen_ui.entry(
            bname, "Button",
            gen_ui.button_data(on_img, off_img, btn_id, 3),
            bbounds, "Yes", "Hide", "Always",
            remap=[("Data", p_voic.handle)]
        ))

    # Direct-tap Audition Matrix radio group (5 buttons)
    p_aud = table.lookup("Audition", UI_JSON)
    for btn_id, bname, on_img, off_img, bbounds in AUDITION_BUTTONS:
        children.append(gen_ui.entry(
            bname, "Button",
            gen_ui.button_data(on_img, off_img, btn_id, 5),
            bbounds, "Yes", "Hide", "Always",
            remap=[("Data", p_aud.handle)]
        ))

    # Direct-tap Auto-Gain mode radio group (3 buttons)
    p_ag = table.lookup("Auto-Gain", UI_JSON)
    for btn_id, bname, on_img, off_img, bbounds in AUTOGAIN_BUTTONS:
        children.append(gen_ui.entry(
            bname, "Button",
            gen_ui.button_data(on_img, off_img, btn_id, 3),
            bbounds, "Yes", "Hide", "Always",
            remap=[("Data", p_ag.handle)]
        ))

    # Direct-tap Match Out toggle button
    p_match = table.lookup("Match Out", UI_JSON)
    bname, on_img, off_img, bbounds = MATCH_BUTTON
    children.append(gen_ui.entry(
        bname, "Button",
        gen_ui.button_data(on_img, off_img, 1, 1),
        bbounds, "Yes", "Hide", "Always",
        remap=[("Data", p_match.handle)]
    ))

    # 4 Live FilmStrip Telemetry Meters
    for comp_name, param_name, _strip, _nf, mbounds, _w, _h in METERS:
        pm = table.lookup(param_name, UI_JSON)
        children.append(gen_ui.entry(
            param_name, comp_name,
            gen_ui.obj(("version", 1), ("handleName", "Data")),
            mbounds, "No", "Show", "Always",
            remap=[("Data", pm.handle)]
        ))

    # Bank 0 Mastering Macros (4 giant dials in one clean Q-Link row)
    for i, ctl in enumerate(page.controls[:4]):
        bounds = "%d %d %d %d" % (MACRO_XS[i], MACRO_Y, MACRO_SLOT_W, MACRO_SLOT_H)
        children.append(gen_ui.entry(
            ctl.param.name, "azMacro%d" % i,
            gen_ui.obj(("version", 1), ("handleName", "Data")),
            bounds, "Yes", "Hide", "Always",
            remap=[("Data", ctl.param.handle)]
        ))

    return gen_ui.component_definition([], children, style["background"], bg_image=PAGE_BGS["MASTER"])


def master_qlink_rects():
    pad = 10
    x0 = MACRO_XS[0] - pad                             # 22
    w  = (MACRO_XS[-1] + MACRO_SLOT_W + pad) - x0      # 1236
    y0 = MACRO_Y - pad                                 # 268
    h  = MACRO_SLOT_H + 2 * pad                        # 338
    return ["%d %d %d %d" % (x0, y0, w, h)]


def main():
    if not os.path.isfile(PARAMS_JSON):
        print("ERROR: %s not found. Run: python tools/build.py plugins/Azathoth --target native" % PARAMS_JSON)
        return 1

    # Override gen_ui grid geometry so SCULPT & UTILITY sit strictly inside the anodized side rails
    gen_ui.SLOT_W    = AZ_SLOT_W
    gen_ui.SLOT_H    = AZ_SLOT_H
    gen_ui.SLOT_X    = list(AZ_SLOT_X)
    gen_ui.SLOT_Y    = list(AZ_SLOT_Y)
    gen_ui.QLINK_PAD = AZ_QLINK_PAD

    params = gen_ui.load_params(PARAMS_JSON)
    # Strip false "choice" classification from continuous 61-step float params (Trans Width, Side Glue, Dynamic Air, Glue GR)
    for p in params:
        if p.kind == "choice" and p.choices and len(p.choices) > 12:
            p.kind = "float"
            p.choices = None

    table = gen_ui.ParamTable(params)
    pages, _style, _knob_image, _frames, kit, groups = gen_ui.load_ui(UI_JSON, table)
    style = dict(AZ_STYLE)

    for pg in pages:
        pg.background = PAGE_BGS.get(pg.name, "")

    os.makedirs(SKINS_DIR, exist_ok=True)
    kit_dir, kit_assets = gen_ui.kit_dir_for(kit, KIT_CACHE, SKINS_DIR)

    # Collect standard widget definitions used on Pages 2..3
    used = ["sliderWithFocus"]
    for pg in pages[1:]:
        for ctl in pg.controls:
            if ctl.param is not None and ctl.definition not in used:
                used.append(ctl.definition)

    def kit_get(name):
        return kit_assets[name]

    defs = []
    for name in used:
        menu = name.endswith("Menu")
        overlay = "menu overlay" if menu else ("knob overlay bipolar" if "Bi" in name else "knob overlay")
        base = name[:-4] if menu else name
        if base == "sliderWithFocus":
            comp = gen_ui.slider_component(style, overlay)
        elif base in ("knobUni", "knobBi"):
            f, n, sz = kit_get("knob_uni" if base == "knobUni" else "knob_bi")
            comp = gen_ui.knob_component(style, overlay, (f, n, sz[0]), n, bipolar=(base == "knobBi"))
        elif base in ("faderUni", "faderBi"):
            f, n, _ = kit_get("fader_h_uni" if base == "faderUni" else "fader_h_bi")
            children = [
                gen_ui.focus_child(style),
                gen_ui.entry("name", "Label", gen_ui.label_data("Name", style["muted"], 24.0), "13 8 135 34", "No", "Show", "Always"),
                gen_ui.entry("value", "Label", gen_ui.label_data("Value", style["text"], 26.0, "right"), "148 8 113 34", "No", "Show", "Always"),
                gen_ui.entry("fader", "Knob", gen_ui.knob_filmstrip_data(f, n, "Horizontal"), "13 54 248 36", "No", "Show", "Always"),
            ]
            comp = gen_ui.component_definition(gen_ui.control_actions(overlay), children, "00000000")
        elif base == "toggle":
            kit_get("toggle_on"); kit_get("toggle_off")
            children = [
                gen_ui.focus_child(style),
                gen_ui.entry("name", "Label", gen_ui.label_data("Name", style["muted"], 24.0), "14 12 164 36", "No", "Show", "Always"),
                gen_ui.entry("value", "Label", gen_ui.label_data("Value", style["text"], 28.0), "14 52 164 42", "No", "Show", "Always"),
                gen_ui.entry("toggle", "Button", gen_ui.button_data("toggle_on.png", "toggle_off.png", 1, 1), "182 20 84 68", "No", "Show", "Always"),
            ]
            comp = gen_ui.component_definition(gen_ui.control_actions(overlay, double_click=False), children, "00000000")
        else:
            raise RuntimeError("Unexpected component: %s" % name)
        defs.append((name, comp))

    # Add 4 bespoke animated Bank 0 Macro dials
    for idx in range(4):
        defs.append(("azMacro%d" % idx, az_macro_component(idx, style)))

    # Add 4 bespoke live telemetry FilmStrip meters (AG, Corr, Glue GR, Output Clip LED)
    for comp_name, _pname, strip_img, nfr, _mb, mw, mh in METERS:
        defs.append((comp_name, az_meter_component(strip_img, nfr, mw, mh)))

    # Standard overlays
    defs.append(("knob overlay", gen_ui.overlay_component("KnobOverlay", gen_ui.knob_overlay_data(False), style["background"])))
    defs.append(("knob overlay bipolar", gen_ui.overlay_component("KnobOverlay", gen_ui.knob_overlay_data(True), style["background"])))
    defs.append(("menu overlay", gen_ui.overlay_component("MenuOverlay", gen_ui.menu_overlay_data(), style["background"])))

    # Replacement strings for ALL true discrete parameters (includes Page 1 direct-tap radio/toggle buttons!)
    replacements = [
        gen_ui.obj(("key", p.handle), ("value", list(p.choices)))
        for p in params if p.is_discrete
    ]

    # Tabs
    tabs = []
    for ti, pg in enumerate(pages):
        if pg.name == "MASTER":
            comp_def = master_tab_component(pg, style, table)
            qrects = master_qlink_rects()
        else:
            comp_def = gen_ui.tab_component(pg, style)
            qrects = gen_ui.qlink_rects(pg, groups)
        tabs.append(gen_ui.obj(
            ("version", 1),
            ("tabName", pg.name),
            ("fnKeyIndex", ti),
            ("fnKeySubIndex", 0),
            ("componentDefinition", comp_def),
            ("qlinkBoundsData", qrects),
        ))

    page_data = gen_ui.obj(
        ("version", 1),
        ("componentDefinitions", gen_ui.obj(
            ("version", 2),
            ("importFiles", []),
            ("localComponentDefinitions", [gen_ui.obj(("key", k), ("value", v)) for k, v in defs]),
        )),
        ("replacementStrings", replacements),
        ("info", gen_ui.obj(("version", 1), ("type", "CompleteDescription"))),
        ("tabs", tabs),
    )
    tui = gen_ui.obj(("pageData", page_data))

    # Build Q-Links (RowTopDown), and customize Program Mode Q-Links to expose Bank 0 + core sculpting controls
    qlinks = gen_ui.build_qlinks(pages, params, groups)

    # Copy all referenced images cleanly into skins/
    needed_imgs = set()
    gen_ui.referenced_images(tui, needed_imgs)
    for old in os.listdir(SKINS_DIR):
        if old.lower().endswith((".png", ".jpg", ".jpeg")):
            os.remove(os.path.join(SKINS_DIR, old))

    for img in sorted(needed_imgs):
        src_asset = os.path.join(ASSETS_DIR, img)
        src_kit   = os.path.join(kit_dir, img)
        dst       = os.path.join(SKINS_DIR, img)
        if os.path.isfile(src_asset):
            shutil.copy2(src_asset, dst)
        elif os.path.isfile(src_kit):
            shutil.copy2(src_kit, dst)
        else:
            raise FileNotFoundError("Missing referenced skin asset: %s" % img)

    tui_path = os.path.join(SKINS_DIR, "TUI.json")
    ql_path  = os.path.join(SKINS_DIR, "Q-Links.json")
    with open(tui_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(gen_ui.dump_json(tui) + "\n")
    with open(ql_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(gen_ui.dump_json(qlinks) + "\n")

    print("Generated Azathoth Mastering Console skin in %s (%d images, %d tabs, %d discrete replacementStrings)" % (
        SKINS_DIR, len(needed_imgs), len(tabs), len(replacements)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
