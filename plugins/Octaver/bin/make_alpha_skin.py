#!/usr/bin/env python3
"""
make_alpha_skin.py — Builds the bespoke 1975 Space: 1999 (Cosmos 1999 / Moonbase Alpha)
MPC Plugin Skin under plugins/Octaver/skins/ (TUI.json, Q-Links.json, artwork, kit PNGs).

Workflow whenever ui.json or parameter definitions change:
  1. python tools/build.py plugins/Octaver --target native
  2. python plugins/Octaver/bin/make_alpha_skin.py
  3. python tools/build.py plugins/Octaver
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

# 1975 Space: 1999 Moonbase Alpha Palette
ALPHA_STYLE = {
    "background": "ff141518",   # Space Obsidian
    "accent":     "ffff6a1a",   # International Aerospace Orange
    "text":       "fff5ecd8",   # Warm Apollo Cream (values)
    "muted":      "ffe5be5c",   # 1970s Ochre Gold (labels)
}

MACRO_SLOT_W = 236
MACRO_SLOT_H = 208
MACRO_XS     = [132, 392, 652, 912]
MACRO_YS     = [170, 392]
MACRO_IMG_SZ = 156
MACRO_FRAMES = 23

# Inset 4x4 grid for Tabs 2..4 so every control & Q-Link box sits cleanly
# inside the molded Apollo cream side bezels (Q-Link x=54..1226, y=38..599).
ALPHA_SLOT_W    = 274
ALPHA_SLOT_H    = 107
ALPHA_SLOT_X    = [62, 356, 650, 944]
ALPHA_SLOT_Y    = [46, 192, 338, 484]
ALPHA_QLINK_PAD = 8

PAGE_BGS = {
    "MACROS":   "bg_macros.jpg",
    "OCTAVER":  "bg_octaver.jpg",
    "SHAPER":   "bg_shaper.jpg",
    "MOD & FX": "bg_modfx.jpg",
}


def alpha_macro_component(idx, style):
    """Custom 236x208 Space: 1999 animated instrument macro control."""
    strip = "alpha_strip_%d.png" % idx
    kx = (MACRO_SLOT_W - MACRO_IMG_SZ) // 2  # 40
    ky = 26
    children = [
        gen_ui.entry("focus", "Focus", gen_ui.focus_data(style["accent"]),
                     "0 0 %d %d" % (MACRO_SLOT_W, MACRO_SLOT_H), "No", "Show", "WhenFocussed"),
        gen_ui.entry("name", "Label",
                     gen_ui.label_data("Name", style["text"], 22.0, "horizontallyCentred verticallyCentred"),
                     "0 2 %d 24" % MACRO_SLOT_W, "No", "Show", "Always"),
        gen_ui.entry("knob", "Knob",
                     gen_ui.knob_filmstrip_data(strip, MACRO_FRAMES),
                     "%d %d %d %d" % (kx, ky, MACRO_IMG_SZ, MACRO_IMG_SZ), "No", "Show", "Always"),
        gen_ui.entry("value", "Label",
                     gen_ui.label_data("Value", "fff5c52b", 22.0, "horizontallyCentred verticallyCentred"),
                     "0 182 %d 24" % MACRO_SLOT_W, "No", "Show", "Always"),
    ]
    return gen_ui.component_definition(gen_ui.control_actions("knob overlay bipolar"), children, "00000000")


def engine_badge_component(style):
    """Live top-right ENGINE readout on MACROS tab: single-tap opens the MPC Engine menu."""
    acts = [
        gen_ui.action("Mouse Down",    "Show Overlay", "Data", "menu overlay"),
        gen_ui.action("Double Click",  "Show Overlay", "Data", "menu overlay"),
        gen_ui.action("Enter Pressed", "Show Overlay", "Data", "menu overlay"),
    ]
    children = [
        gen_ui.entry("value", "Label",
                     gen_ui.label_data("Value", "ffff9438", 32.0, "horizontallyCentred verticallyCentred"),
                     "0 0 182 54", "No", "Show", "Always"),
    ]
    return gen_ui.component_definition(acts, children, "00000000")


def macros_tab_component(page, style, engine_param):
    children = [
        # Live interactive ENGINE readout inside top-right Space: 1999 header CRT bay (outside Q-Link rects)
        gen_ui.entry(
            "Active Engine", "engineBadge",
            gen_ui.obj(("version", 1), ("handleName", "Data")),
            "1070 54 182 54", "No", "Hide", "Always",
            remap=[("Data", engine_param.handle)]
        )
    ]
    for i, ctl in enumerate(page.controls[:8]):
        row, col = divmod(i, 4)
        bounds = "%d %d %d %d" % (MACRO_XS[col], MACRO_YS[row], MACRO_SLOT_W, MACRO_SLOT_H)
        children.append(gen_ui.entry(
            ctl.param.name, "alphaMacro%d" % i,
            gen_ui.obj(("version", 1), ("handleName", "Data")),
            bounds, "Yes", "Hide", "Always",
            remap=[("Data", ctl.param.handle)]
        ))
    return gen_ui.component_definition([], children, style["background"], bg_image=PAGE_BGS["MACROS"])


def macros_qlink_rects():
    pad = 6
    x0 = MACRO_XS[0] - pad
    w  = (MACRO_XS[-1] + MACRO_SLOT_W + pad) - x0
    h  = MACRO_SLOT_H + 2 * pad
    return [
        "%d %d %d %d" % (x0, MACRO_YS[0] - pad, w, h),
        "%d %d %d %d" % (x0, MACRO_YS[1] - pad, w, h),
    ]


def main():
    if not os.path.isfile(PARAMS_JSON):
        print("ERROR: %s not found. Run: python tools/build.py plugins/Octaver --target native" % PARAMS_JSON)
        return 1

    # Override gen_ui grid geometry so Tabs 2..4 stay strictly inside the Space: 1999 cream bezels
    gen_ui.SLOT_W    = ALPHA_SLOT_W
    gen_ui.SLOT_H    = ALPHA_SLOT_H
    gen_ui.SLOT_X    = list(ALPHA_SLOT_X)
    gen_ui.SLOT_Y    = list(ALPHA_SLOT_Y)
    gen_ui.QLINK_PAD = ALPHA_QLINK_PAD

    params = gen_ui.load_params(PARAMS_JSON)
    table  = gen_ui.ParamTable(params)
    pages, _style, knob_image, frames, kit, groups = gen_ui.load_ui(UI_JSON, table)
    style = dict(ALPHA_STYLE)

    # Assign Moonbase Alpha backgrounds to every page
    for pg in pages:
        pg.background = PAGE_BGS.get(pg.name, "")

    os.makedirs(SKINS_DIR, exist_ok=True)
    # Render/reuse Aerospace Orange UI kit
    kit_dir, kit_assets = gen_ui.kit_dir_for(kit, KIT_CACHE, SKINS_DIR)

    # Collect standard widget definitions used on pages 2..4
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
            # Center 248x36 fader symmetrically inside ALPHA_SLOT_W (274px)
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
                gen_ui.entry("name", "Label", gen_ui.label_data("Name", style["muted"], 26.0), "14 12 164 36", "No", "Show", "Always"),
                gen_ui.entry("value", "Label", gen_ui.label_data("Value", style["text"], 30.0), "14 52 164 42", "No", "Show", "Always"),
                gen_ui.entry("toggle", "Button", gen_ui.button_data("toggle_on.png", "toggle_off.png", 1, 1), "182 20 84 68", "No", "Show", "Always"),
            ]
            comp = gen_ui.component_definition(gen_ui.control_actions(overlay, double_click=False), children, "00000000")
        else:
            raise RuntimeError("Unexpected component: %s" % name)
        defs.append((name, comp))

    # Add the 8 bespoke animated Space: 1999 macro gauges + live ENGINE selector badge
    for idx in range(8):
        defs.append(("alphaMacro%d" % idx, alpha_macro_component(idx, style)))
    defs.append(("engineBadge", engine_badge_component(style)))

    # Standard overlays
    defs.append(("knob overlay", gen_ui.overlay_component("KnobOverlay", gen_ui.knob_overlay_data(False), style["background"])))
    defs.append(("knob overlay bipolar", gen_ui.overlay_component("KnobOverlay", gen_ui.knob_overlay_data(True), style["background"])))
    defs.append(("menu overlay", gen_ui.overlay_component("MenuOverlay", gen_ui.menu_overlay_data(), style["background"])))

    # Replacement strings for discrete params
    referenced = {}
    for pg in pages:
        for ctl in pg.controls:
            if ctl.param is not None:
                referenced[ctl.param.index] = ctl.param
    replacements = [
        gen_ui.obj(("key", p.handle), ("value", list(p.choices)))
        for _, p in sorted(referenced.items()) if p.is_discrete
    ]

    # Tabs
    engine_param = table.lookup("Engine", UI_JSON)
    tabs = []
    for ti, pg in enumerate(pages):
        if pg.name == "MACROS":
            comp_def = macros_tab_component(pg, style, engine_param)
            qrects = macros_qlink_rects()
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

    # Q-Links: screen-mode RowTopDown + Program Mode puts 8 Macros first!
    qlinks = gen_ui.build_qlinks(pages, params, groups)

    # Copy all referenced images (kit PNGs + Space: 1999 backgrounds + 8 animated strips)
    needed_imgs = set()
    gen_ui.referenced_images(tui, needed_imgs)
    # Remove stale PNG/JPG files in skins/ first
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

    print("Generated Space: 1999 Moonbase Alpha skin in %s (%d images, %d tabs)" % (
        SKINS_DIR, len(needed_imgs), len(tabs)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
