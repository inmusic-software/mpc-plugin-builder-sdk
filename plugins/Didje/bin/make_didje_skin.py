#!/usr/bin/env python3
"""make_didje_skin.py - Build Didje v1.3 8-tab (5 fn-key, 4 pattern sub-pages) Calibrated-Abyss skin.

1. Compiles & runs plugins/Didje/bin/gen_didje_art.cpp (via Zig C++ -O3) to render:
   - 5 x 1280x628 domain-warped FBM + 4x4 Bayer-dithered studio backdrops (bg_*.png)
   - 96 x 295x88 per-pattern rhythm-barcode & amber sniff-dot pad tiles (pat_00..47_{off,on}.png)
   - 18 x 114x40 direct-tap division buttons (div_0..8_{off,on}.png)
   - 32 x 58x40 custom vector-icon segment buttons (btn_{bore,throat,toot,space}_0..3_{off,on}.png)
   - 24-frame 1234x2496 standing-wave waveguide bore strip (viz_breath_strip.png)
   - 24-frame 1234x2496 traveling A-E-I-O-U 3-band formant curve strip (viz_vowel_strip.png)
   - 17-frame 1222x1088 live 16-step pattern playhead strip (viz_step_strip.png)
   - 24-frame 1222x1536 live pattern vowel-cursor rail (viz_pat_vowel_strip.png)
2. Runs tools/gen_ui.py from ui.json + build/params.json into plugins/Didje/skins/.
3. Post-processes TUI.json (preserving duplicate "version" keys via gen_ui.Obj):
   - Indents top-left cell labels (+19 px) for zero yellow Q-badge overlap.
   - Clones radio4 into radioBore, radioThroat, radioToot, radioSpace with custom vector-icon PNGs,
     and fixes all static Text labels to handleName="Invalid" + showWhenDataModelInvalid="Show".
   - Assigns fnKeyIndex=4, fnKeySubIndex=0..3 to PAT TRAD / PAT CLUB / PAT POLY / PAT VOW.
   - Embeds each sub-page's 4x3 Pattern Matrix (12 tiles x 4 sub-pages = 48 patterns),
     9 Direct-Tap Division Buttons, and Live 16-Step Playhead + Vowel Cursor tracker.
   - Embeds the 30 Hz live Breath + Formant FilmStrip visualizers on GROOVE & SPACE tabs.
   - Maps Q-Links.json SubTab 1..4 on Tab 5 and assigns live performance parameters to all 16 knobs.
"""

import copy
import json
import os
import shutil
import struct
import subprocess
import sys
import zlib

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PLUGIN_DIR = os.path.dirname(SCRIPT_DIR)
SDK_ROOT = os.path.dirname(os.path.dirname(PLUGIN_DIR))
BUILD_DIR = os.path.join(PLUGIN_DIR, "build")
RAW_DIR = os.path.join(BUILD_DIR, "art_raw")
ASSETS_DIR = os.path.join(PLUGIN_DIR, "assets")
SKINS_DIR = os.path.join(PLUGIN_DIR, "skins")
PARAMS_PATH = os.path.join(BUILD_DIR, "params.json")
UI_PATH = os.path.join(PLUGIN_DIR, "ui.json")
GEN_UI_PATH = os.path.join(SDK_ROOT, "tools", "gen_ui.py")

sys.path.insert(0, os.path.join(SDK_ROOT, "tools"))
import gen_ui  # noqa: E402

PATTERN_META = [
    # 0..23: Core v1.2 (frozen indices)
    ("Pulse",          "01 · 1 ST"),
    ("Aether Digiri",  "02 · 8 ST"),
    ("Wakata Roll",    "03 · 4 ST"),
    ("Inhale Sniff",   "04 · 4 ST"),
    ("Triplet Whip",   "05 · 3 ST"),
    ("Psy Gallop",     "06 · 4 ST"),
    ("Trip-Hop Sway",  "07 · 8 ST"),
    ("3:4 Polyrhythm", "08 · 12 ST"),
    ("5:8 Euclidean",  "09 · 8 ST"),
    ("7:16 Shaman",    "10 · 16 ST"),
    ("Double Tongue",  "11 · 4 ST"),
    ("Cheek Bounce",   "12 · 4 ST"),
    ("Dingo Call",     "13 · 8 ST"),
    ("Kookaburra",     "14 · 8 ST"),
    ("Sub Throb",      "15 · 2 ST"),
    ("Acid Squelch",   "16 · 8 ST"),
    ("Neuro Chop",     "17 · 8 ST"),
    ("Dub Offbeat",    "18 · 4 ST"),
    ("Broken Beat",    "19 · 16 ST"),
    ("Didje Roll 16",  "20 · 16 ST"),
    ("Breath Tide",    "21 · 4 ST"),
    ("Reverse Suck",   "22 · 2 ST"),
    ("Step Arp Vow",   "23 · 8 ST"),
    ("Chaos Drift",    "24 · 8 ST"),
    # 24..47: v1.3 Expanded Sub-Banks
    ("Yidaki Dhirrl",  "25 · 8 ST"),
    ("Double Sniff",   "26 · 8 ST"),
    ("Offbeat Pump",   "27 · 4 ST"),
    ("Rolling 16T",    "28 · 6 ST"),
    ("Goa 3-3-2",      "29 · 8 ST"),
    ("Techno Rumble",  "30 · 8 ST"),
    ("Hardgroove",     "31 · 16 ST"),
    ("303 Accent 16",  "32 · 16 ST"),
    ("Trip-16 Fill",   "33 · 16 ST"),
    ("5:16 Afro",      "34 · 16 ST"),
    ("7:8 Balkan",     "35 · 7 ST"),
    ("9:16 Ritual",    "36 · 16 ST"),
    ("DnB 2-Step",     "37 · 16 ST"),
    ("Halftime Stomp", "38 · 8 ST"),
    ("AEIOU Sweep",    "39 · 8 ST"),
    ("Talking Wah",    "40 · 8 ST"),
    ("Formant Ladder", "41 · 8 ST"),
    ("Stutter Gate",   "42 · 16 ST"),
    ("Swell-Drop 8",   "43 · 8 ST"),
    ("Sniff Stutter",  "44 · 8 ST"),
    ("Ping-Pong Vow",  "45 · 8 ST"),
    ("Sub-to-Scream",  "46 · 4 ST"),
    ("Throat Mantra",  "47 · 12 ST"),
    ("Laser Cascade",  "48 · 8 ST"),
]

# 4 curated 12-pattern sub-pages covering all 48 patterns (0..47) without overlap
PATTERN_SUBPAGES = {
    "PAT TRAD": (0, "1/4 TRADITIONAL & ROLLS", [0, 1, 2, 3, 4, 10, 11, 12, 13, 19, 24, 25]),
    "PAT CLUB": (1, "2/4 CLUB, PSY & TECHNO",  [5, 14, 15, 16, 21, 26, 27, 28, 29, 30, 31, 32]),
    "PAT POLY": (2, "3/4 EUCLIDEAN & DUB",     [6, 7, 8, 9, 17, 18, 23, 33, 34, 35, 36, 37]),
    "PAT VOW":  (3, "4/4 VOWEL SEQ & GATES",   [20, 22, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47]),
}

DIVISION_LABELS = ["1/2", "1/4", "1/4D", "1/8", "1/8D", "1/8T", "1/16", "1/16T", "1/16D"]

SWITCH_CONFIG = {
    "Bore Model":  ("radioBore",   "bore",   ["EUCA", "CYL", "HORN", "LOG"]),
    "Throat Tune": ("radioThroat", "throat", ["0.5x", "UNI", "5TH",  "BARK"]),
    "Toot Harm":   ("radioToot",   "toot",   ["10TH", "11TH","12TH", "HOOT"]),
    "Space Type":  ("radioSpace",  "space",  ["DRY",  "WOOD","CAVE", "AETH"]),
}


def find_zig():
    zig_env = os.environ.get("ZIG")
    if zig_env and os.path.isfile(zig_env):
        return zig_env
    zig_dir = os.path.join(SDK_ROOT, ".sdk-tools", "zigenv")
    if os.path.isdir(zig_dir):
        for root, _dirs, files in os.walk(zig_dir):
            for f in files:
                if f in ("zig.exe", "zig"):
                    return os.path.join(root, f)
    found = shutil.which("zig")
    if found:
        return found
    raise RuntimeError("Zig compiler not found in .sdk-tools/zigenv or PATH")


def rgba_file_to_png(rgba_path, png_path):
    with open(rgba_path, "rb") as f:
        w, h = struct.unpack("<II", f.read(8))
        raw = f.read()
    expected = w * h * 4
    if len(raw) != expected:
        raise RuntimeError(f"{rgba_path}: expected {expected} bytes, got {len(raw)}")

    stride = w * 4
    scanlines = bytearray((stride + 1) * h)
    pos = 0
    for y in range(h):
        scanlines[pos] = 0
        pos += 1
        row_start = y * stride
        scanlines[pos : pos + stride] = raw[row_start : row_start + stride]
        pos += stride

    def chunk(tag, payload):
        crc = zlib.crc32(tag)
        crc = zlib.crc32(payload, crc) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(scanlines), level=6)
    png_bytes = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(png_path), exist_ok=True)
    with open(png_path, "wb") as out:
        out.write(png_bytes)


def render_procedural_art():
    os.makedirs(RAW_DIR, exist_ok=True)
    os.makedirs(ASSETS_DIR, exist_ok=True)
    os.makedirs(SKINS_DIR, exist_ok=True)

    zig = find_zig()
    exe_ext = ".exe" if os.name == "nt" else ""
    gen_bin = os.path.join(RAW_DIR, "gen_didje_art" + exe_ext)
    cpp_src = os.path.join(SCRIPT_DIR, "gen_didje_art.cpp")

    print("  [art] compiling gen_didje_art.cpp ...")
    subprocess.run([zig, "c++", "-O3", "-std=c++17", cpp_src, "-o", gen_bin], check=True)
    print("  [art] rendering 5 FBM backdrops, 96 pattern pads, 18 division buttons, 32 icon switches & 4 scope strips ...")
    subprocess.run([gen_bin, RAW_DIR], check=True)

    backdrops = ["bg_perform", "bg_groove", "bg_bore", "bg_space", "bg_sample", "bg_patterns"]
    for name in backdrops:
        png_asset = os.path.join(ASSETS_DIR, name + ".png")
        rgba_file_to_png(os.path.join(RAW_DIR, name + ".rgba"), png_asset)
        shutil.copy2(png_asset, os.path.join(SKINS_DIR, name + ".png"))

    for i in range(48):
        for state in ("off", "on"):
            stem = f"pat_{i:02d}_{state}"
            rgba_file_to_png(
                os.path.join(RAW_DIR, stem + ".rgba"),
                os.path.join(SKINS_DIR, stem + ".png"),
            )

    for d in range(9):
        for state in ("off", "on"):
            stem = f"div_{d}_{state}"
            rgba_file_to_png(
                os.path.join(RAW_DIR, stem + ".rgba"),
                os.path.join(SKINS_DIR, stem + ".png"),
            )

    for grp in ("bore", "throat", "toot", "space"):
        for s in range(4):
            for state in ("off", "on"):
                stem = f"btn_{grp}_{s}_{state}"
                rgba_file_to_png(
                    os.path.join(RAW_DIR, stem + ".rgba"),
                    os.path.join(SKINS_DIR, stem + ".png"),
                )

    for strip in ["viz_breath_strip", "viz_vowel_strip", "viz_step_strip", "viz_pat_vowel_strip"]:
        rgba_file_to_png(
            os.path.join(RAW_DIR, strip + ".rgba"),
            os.path.join(SKINS_DIR, strip + ".png"),
        )

    for s in range(17):
        for state in ("off", "on"):
            stem = f"smp_slot_{s:02d}_{state}"
            rgba_file_to_png(
                os.path.join(RAW_DIR, stem + ".rgba"),
                os.path.join(SKINS_DIR, stem + ".png"),
            )

    for grp, count in (("route", 2), ("mode", 3), ("pitch", 2)):
        for idx in range(count):
            for state in ("off", "on"):
                stem = f"smp_{grp}_{idx}_{state}"
                rgba_file_to_png(
                    os.path.join(RAW_DIR, stem + ".rgba"),
                    os.path.join(SKINS_DIR, stem + ".png"),
                )


def to_obj(v):
    if isinstance(v, gen_ui.Obj):
        return v
    if isinstance(v, dict):
        return gen_ui.Obj([(k, to_obj(val)) for k, val in v.items()])
    if isinstance(v, list):
        return [to_obj(x) for x in v]
    return v


def clone_obj(v):
    if isinstance(v, gen_ui.Obj):
        return gen_ui.Obj([(k, clone_obj(val)) for k, val in v])
    if isinstance(v, list):
        return [clone_obj(x) for x in v]
    return copy.deepcopy(v)


def obj_get(o, key, default=None):
    for k, v in o:
        if k == key:
            return v
    return default


def obj_set(o, key, val):
    for i, (k, _) in enumerate(o):
        if k == key:
            o[i] = (key, val)
            return
    o.append((key, val))


def indent_top_left_labels(local_defs):
    """Shift top-left labels/knobs slightly right so the MPC's yellow Q badge never overlaps text."""
    for entry in local_defs:
        key = str(obj_get(entry, "key") or "")
        is_knob = key.startswith("knob") and "overlay" not in key
        if not (is_knob or key in ("faderUni", "faderBi", "toggle") or key.startswith("radio")):
            continue
        val = obj_get(entry, "value")
        if val is None:
            continue
        for c in obj_get(val, "componentsData") or []:
            cd = obj_get(c, "componentData")
            ctype = obj_get(cd, "type")
            cname = obj_get(cd, "name")
            bounds_obj = obj_get(c, "bounds")
            parts = str(obj_get(bounds_obj, "bounds") or "").split()
            if len(parts) != 4:
                continue
            x, y, w, h = (int(p) for p in parts)
            if is_knob:
                if ctype == "Knob" and x < 30:
                    obj_set(bounds_obj, "bounds", f"{x + 19} {y} {w} {h}")
                elif ctype == "Label" and x >= 90:
                    obj_set(bounds_obj, "bounds", f"{x + 16} {y} {max(40, w - 16)} {h}")
            elif ctype == "Label" and cname == "name" and x == 15:
                obj_set(bounds_obj, "bounds", f"{x + 19} {y} {max(40, w - 19)} {h}")


def clone_icon_radio_def(local_defs, new_key, group_prefix):
    base_val = None
    for entry in local_defs:
        if obj_get(entry, "key") == "radio4":
            base_val = obj_get(entry, "value")
            break
    if base_val is None:
        raise RuntimeError("radio4 definition not found in localComponentDefinitions")

    cloned = clone_obj(base_val)
    for c in obj_get(cloned, "componentsData") or []:
        cd = obj_get(c, "componentData")
        if obj_get(cd, "type") == "Button":
            cname = str(obj_get(cd, "name") or "")
            if cname.startswith("seg "):
                seg_idx = int(cname.split()[1])
                bdata = obj_get(cd, "data")
                obj_set(bdata, "onImage", f"btn_{group_prefix}_{seg_idx}_on.png")
                obj_set(bdata, "offImage", f"btn_{group_prefix}_{seg_idx}_off.png")
    return gen_ui.Obj([("key", new_key), ("value", cloned)])


def fix_all_static_text_labels(node):
    """Ensure every Label of data.type == 'Text' uses handleName='Invalid' and showWhenDataModelInvalid='Show'."""
    if isinstance(node, gen_ui.Obj):
        cd = obj_get(node, "componentData")
        bounds = obj_get(node, "bounds")
        if isinstance(cd, gen_ui.Obj) and obj_get(cd, "type") == "Label":
            data = obj_get(cd, "data")
            if isinstance(data, gen_ui.Obj) and obj_get(data, "type") == "Text":
                obj_set(data, "handleName", "Invalid")
                if isinstance(bounds, gen_ui.Obj):
                    obj_set(bounds, "showWhenDataModelInvalid", "Show")
        for _k, v in node:
            fix_all_static_text_labels(v)
    elif isinstance(node, list):
        for item in node:
            fix_all_static_text_labels(item)


def make_static_label(name, text, x, y, w, h, font_h=15, colour="ff7ea6ad", justify="left", style="Bold"):
    return to_obj({
        "version": 2,
        "componentData": {
            "version": 1,
            "name": name,
            "type": "Label",
            "data": {
                "version": 1,
                "textStyle": {
                    "version": 1,
                    "font": {
                        "version": 1,
                        "name": "Titillium Web",
                        "style": style,
                        "height": float(font_h),
                    },
                    "colour": colour,
                    "justification": justify,
                    "case": "Original",
                },
                "type": "Text",
                "handleName": "Invalid",
                "text": text,
            },
        },
        "handle remapping": {
            "version": 1,
            "map": [],
        },
        "bounds": {
            "version": 1,
            "acceptsHWFocus": "No",
            "showWhenDataModelInvalid": "Show",
            "whenVisible": "Always",
            "boundsType": "Absolute",
            "bounds": f"{x} {y} {w} {h}",
        },
    })


def make_group_button(name, on_img, off_img, btn_id, total_btns, param_idx, x, y, w, h):
    return to_obj({
        "version": 2,
        "componentData": {
            "version": 1,
            "name": name,
            "type": "Button",
            "data": {
                "version": 2,
                "onImage": on_img,
                "offImage": off_img,
                "buttonId": btn_id,
                "numButtonsInGroup": total_btns,
                "handleName": "Data",
                "gestureBehaviour": "Instant",
            },
        },
        "handle remapping": {
            "version": 1,
            "map": [
                {"key": "Data", "value": f"Parameter {param_idx}"},
            ],
        },
        "bounds": {
            "version": 1,
            "acceptsHWFocus": "No",
            "showWhenDataModelInvalid": "Show",
            "whenVisible": "Always",
            "boundsType": "Absolute",
            "bounds": f"{x} {y} {w} {h}",
        },
    })


def make_filmstrip_viz(name, image_file, num_frames, param_idx, x, y, w, h):
    return to_obj({
        "version": 2,
        "componentData": {
            "version": 1,
            "name": name,
            "type": "Image",
            "data": {
                "version": 2,
                "imageType": "FilmStrip",
                "colour": "0",
                "image": image_file,
                "numFrames": num_frames,
                "handleName": "Data",
            },
        },
        "handle remapping": {
            "version": 1,
            "map": [
                {"key": "Data", "value": f"Parameter {param_idx}"},
            ],
        },
        "bounds": {
            "version": 1,
            "acceptsHWFocus": "No",
            "showWhenDataModelInvalid": "Show",
            "whenVisible": "Always",
            "boundsType": "Absolute",
            "bounds": f"{x} {y} {w} {h}",
        },
    })


def build_skin():
    render_procedural_art()

    if not os.path.isfile(PARAMS_PATH):
        raise RuntimeError(f"{PARAMS_PATH} missing — run 'build.py plugins/Didje --target native' first.")

    for fn in os.listdir(SKINS_DIR):
        if fn.endswith(".json") or fn.startswith(("knob", "fader", "seg", "toggle")):
            os.remove(os.path.join(SKINS_DIR, fn))

    print("  [skin] running tools/gen_ui.py -> skins/ ...")
    subprocess.run([
        sys.executable, GEN_UI_PATH,
        "--params", PARAMS_PATH,
        "--ui", UI_PATH,
        "--out", SKINS_DIR,
        "--kit-cache", BUILD_DIR,
        "--assets-dir", ASSETS_DIR,
    ], check=True)

    with open(PARAMS_PATH, "r", encoding="utf-8") as f:
        params_info = json.load(f)
    params_by_name = {p["name"]: p["index"] for p in params_info["params"]}

    tui_path = os.path.join(SKINS_DIR, "TUI.json")
    with open(tui_path, "r", encoding="utf-8") as f:
        tui = json.loads(f.read(), object_pairs_hook=gen_ui.Obj)

    page_data = obj_get(tui, "pageData")
    comp_defs = obj_get(page_data, "componentDefinitions")
    local_defs = obj_get(comp_defs, "localComponentDefinitions")
    indent_top_left_labels(local_defs)

    # Add custom vector-icon radio4 definitions and drop unused plain seg4 references
    for _param_name, (def_name, grp_prefix, _short_caps) in SWITCH_CONFIG.items():
        local_defs.append(clone_icon_radio_def(local_defs, def_name, grp_prefix))
    local_defs[:] = [e for e in local_defs if obj_get(e, "key") != "radio4"]
    for unused_seg in ("seg4_on.png", "seg4_off.png"):
        p_unused = os.path.join(SKINS_DIR, unused_seg)
        if os.path.isfile(p_unused):
            os.remove(p_unused)

    tabs = obj_get(page_data, "tabs")

    tab_headers = {
        "PERFORM":  ("DIDJE  //  AETHER PERFORMANCE RIG",   "F1  LIVE VOWELS, PHRASE, BORE & SUB"),
        "GROOVE":   ("DIDJE  //  CIRCULAR BREATHING LAB",   "F2  PHRASING, TONGUE SNAP & SNIFF"),
        "BORE+VOX": ("DIDJE  //  WAVEGUIDE BORE & THROAT",  "F3  TUBE GEOMETRY, KARGYRAA, TOOT & POCKET"),
        "SPACE":    ("DIDJE  //  ACOUSTIC CANYON & ADSR",   "PRESS F4 FOR SAMPLE LAYER  ·  WOOD / CAVE / AETHER"),
    }

    fn_key_map = {
        "PERFORM":  (0, 0),
        "GROOVE":   (1, 0),
        "BORE+VOX": (2, 0),
        "SPACE":    (3, 0),
        "SAMPLE":   (3, 1),
        "PAT TRAD": (4, 0),
        "PAT CLUB": (4, 1),
        "PAT POLY": (4, 2),
        "PAT VOW":  (4, 3),
    }

    vowels_scope = [("A", 86), ("E", 358), ("I", 631), ("O", 904), ("U", 1176)]
    vowels_pat   = [("A", 75), ("E", 352), ("I", 630), ("O", 908), ("U", 1185)]
    phrase_param_idx = params_by_name["Phrase Pat"]
    wobble_rate_idx = params_by_name["Wobble Rate"]
    viz_step_idx = params_by_name["Viz Step"]
    viz_vowel_idx = params_by_name["Viz Vowel"]
    sample_slot_idx = params_by_name["Sample Slot"]
    sample_route_idx = params_by_name["Sample Route"]
    sample_mode_idx = params_by_name["Sample Mode"]
    sample_pitch_idx = params_by_name["Sample Pitch"]

    for tab in tabs:
        tname = str(obj_get(tab, "tabName") or "")
        if tname in fn_key_map:
            fk, sub = fn_key_map[tname]
            obj_set(tab, "fnKeyIndex", fk)
            obj_set(tab, "fnKeySubIndex", sub)

        cdef = obj_get(tab, "componentDefinition")
        comps = obj_get(cdef, "componentsData")

        # Upgrade 4-way switches to custom icon defs & drop overlapping segment Label widgets
        # (segment captions are baked directly into btn_*_{off,on}.png so 100% of each button takes touches!)
        filtered_comps = []
        for comp in comps:
            cd = obj_get(comp, "componentData")
            cname = str(obj_get(cd, "name") or "")
            ctype = str(obj_get(cd, "type") or "")

            if cname in SWITCH_CONFIG and ctype == "radio4":
                new_def, _grp, _caps = SWITCH_CONFIG[cname]
                obj_set(cd, "type", new_def)
                filtered_comps.append(comp)
            elif ctype == "Label" and " seg " in cname and cname.rsplit(" seg ", 1)[0] in SWITCH_CONFIG:
                continue
            else:
                filtered_comps.append(comp)
        comps[:] = filtered_comps

        if tname in tab_headers:
            left_h, right_h = tab_headers[tname]
            comps.append(make_static_label(f"hdr_l_{tname}", left_h, 24, 5, 620, 22, 15, "ff00e5c8", "left", "Bold"))
            comps.append(make_static_label(f"hdr_r_{tname}", right_h, 640, 6, 616, 20, 13, "ff7c929c", "right", "Regular"))

        if tname in ("GROOVE", "SPACE"):
            comps.append(make_filmstrip_viz(
                f"viz_breath_{tname}", "viz_breath_strip.png", 24,
                params_by_name["Viz Breath"], 23, 496, 1234, 104
            ))
            comps.append(make_filmstrip_viz(
                f"viz_vowel_{tname}", "viz_vowel_strip.png", 24,
                viz_vowel_idx, 23, 496, 1234, 104
            ))
            comps.append(make_static_label(
                f"scope_title_{tname}", "AETHER BORE & FORMANT RESONANCE",
                34, 472, 420, 18, 12, "ff69868f", "left", "Bold"
            ))
            for v_lbl, vx in vowels_scope:
                comps.append(make_static_label(
                    f"vow_{tname}_{v_lbl}", v_lbl, vx, 472, 20, 18, 13,
                    "ffd4a55a", "horizontallyCentred verticallyCentred", "Bold"
                ))

        elif tname == "SAMPLE":
            comps.append(make_static_label(
                "hdr_l_sample", "DIDJE  //  OPx4 SAMPLE LAYER  ·  16 WAV SLOTS",
                24, 5, 640, 22, 15, "ff00e5c8", "left", "Bold"
            ))
            comps.append(make_static_label(
                "hdr_r_sample", "PRESS F4 FOR SPACE  ·  DROP WAVS IN Content/Samples/",
                660, 6, 596, 20, 12.5, "ff7c929c", "right", "Regular"
            ))

            # Left full-height OFF / BYPASS bar (buttonId = 0 of 17)
            comps.append(make_group_button(
                "smp_slot_btn_00",
                "smp_slot_00_on.png",
                "smp_slot_00_off.png",
                0, 17, sample_slot_idx,
                29, 30, 114, 314
            ))

            # 4x4 Direct-Tap Sample Slot Matrix (Slot 1..16, each 266 x 74 px, zero Label overlap)
            for s_idx in range(1, 17):
                col = (s_idx - 1) % 4
                row = (s_idx - 1) // 4
                sx = 155 + col * 276
                sy = 30 + row * 80
                comps.append(make_group_button(
                    f"smp_slot_btn_{s_idx:02d}",
                    f"smp_slot_{s_idx:02d}_on.png",
                    f"smp_slot_{s_idx:02d}_off.png",
                    s_idx, 17, sample_slot_idx,
                    sx, sy, 266, 74
                ))

            # Direct-Tap Route / Playback Mode / Pitch Track Strip (y = 382..454, height 72 px >= 68 px)
            comps.append(make_static_label("smp_lbl_route", "SIGNAL ROUTE", 32, 362, 320, 16, 11.5, "ff82a8b2", "left", "Bold"))
            comps.append(make_static_label("smp_lbl_mode",  "PLAYBACK MODE", 418, 362, 380, 16, 11.5, "ff82a8b2", "left", "Bold"))
            comps.append(make_static_label("smp_lbl_pitch", "PITCH TRACKING", 898, 362, 320, 16, 11.5, "ff82a8b2", "left", "Bold"))

            for r_i, rx in enumerate((29, 213)):
                comps.append(make_group_button(
                    f"smp_route_btn_{r_i}",
                    f"smp_route_{r_i}_on.png",
                    f"smp_route_{r_i}_off.png",
                    r_i, 2, sample_route_idx,
                    rx, 382, 178, 72
                ))

            for m_i, mx in enumerate((415, 569, 723)):
                comps.append(make_group_button(
                    f"smp_mode_btn_{m_i}",
                    f"smp_mode_{m_i}_on.png",
                    f"smp_mode_{m_i}_off.png",
                    m_i, 3, sample_mode_idx,
                    mx, 382, 148, 72
                ))

            for p_i, px in enumerate((895, 1075)):
                comps.append(make_group_button(
                    f"smp_pitch_btn_{p_i}",
                    f"smp_pitch_{p_i}_on.png",
                    f"smp_pitch_{p_i}_off.png",
                    p_i, 2, sample_pitch_idx,
                    px, 382, 174, 72
                ))

        elif tname in PATTERN_SUBPAGES:
            sub_idx, sub_title, pat_indices = PATTERN_SUBPAGES[tname]
            tag = f"p{sub_idx}"

            # Header with Sub-Page Bank indicator
            comps.append(make_static_label(
                f"hdr_l_{tag}", f"DIDJE  //  PHRASE LAUNCHER  ·  {sub_title}",
                24, 5, 660, 22, 15, "ff00e5c8", "left", "Bold"
            ))
            comps.append(make_static_label(
                f"hdr_r_{tag}", "PRESS F5 FOR NEXT BANK (48 PATS)  ·  AMBER DOT = SNIFF",
                680, 6, 576, 20, 12.5, "ff7c929c", "right", "Regular"
            ))

            # 4x3 = 12 Direct-Tap Pattern Pads (295 x 82) in y = 30..288
            # Badges & titles are baked directly into pat_00..47_{off,on}.png -> zero Label touch occlusion!
            pad_w, pad_h = 295, 82
            for slot_i, pat_idx in enumerate(pat_indices):
                col = slot_i % 4
                row = slot_i // 4
                px = 29 + col * 309
                py = 30 + row * 88
                comps.append(make_group_button(
                    f"pat_btn_{tag}_{pat_idx:02d}",
                    f"pat_{pat_idx:02d}_on.png",
                    f"pat_{pat_idx:02d}_off.png",
                    pat_idx, 48, phrase_param_idx,
                    px, py, pad_w, pad_h
                ))

            # 9 Full-Width Extra-Tall Direct-Tap Wobble Division Buttons (128 x 68 at y = 311..379)
            # Typography ("1/2" .. "1/32") is baked directly into div_0..8_{off,on}.png -> zero Label overlap!
            comps.append(make_static_label(
                f"div_hdr_l_{tag}", "RATE DIVISION  ·  DIRECT TEMPO SYNC",
                32, 294, 520, 15, 11.5, "ff82a8b2", "left", "Bold"
            ))
            comps.append(make_static_label(
                f"div_hdr_r_{tag}", "CYAN = STRAIGHT   ·   ICE = TRIPLET   ·   AMBER = DOTTED",
                720, 294, 528, 15, 11.0, "ff69868f", "right", "Regular"
            ))
            div_w, div_h = 128, 68
            # Visual slow -> fast order (1/2, 1/4D, 1/4, 1/8D, 1/8, 1/16D, 1/8T, 1/16, 1/16T)
            # while keeping each buttonId mapped to Didje.cpp's Wobble Rate choice index.
            div_visual_order = (0, 2, 1, 4, 3, 8, 5, 6, 7)
            for slot_x, d_idx in enumerate(div_visual_order):
                dx = 28 + slot_x * 137
                dy = 311
                comps.append(make_group_button(
                    f"div_btn_{tag}_{d_idx}",
                    f"div_{d_idx}_on.png",
                    f"div_{d_idx}_off.png",
                    d_idx, 9, wobble_rate_idx,
                    dx, dy, div_w, div_h
                ))

            # Live 16-Step Sequencer Playhead + Formant Vowel Cursor Bay (y = 390..471 < 487 Q-Link rect!)
            for beat_i, beat_lbl in enumerate(("1", "5", "9", "13")):
                bx = 42 + int(beat_i * 4 * (1194.0 / 16.0))
                comps.append(make_static_label(
                    f"beat_lbl_{tag}_{beat_i}", beat_lbl,
                    bx, 390, 28, 15, 11.0, "ff7ea6ad", "left", "Bold"
                ))
            comps.append(make_static_label(
                f"step_hdr_{tag}", "16-STEP PLAYHEAD & FORMANT",
                985, 390, 262, 15, 11.0, "ff69868f", "right", "Bold"
            ))
            for v_lbl, vx in vowels_pat:
                comps.append(make_static_label(
                    f"pat_vow_{tag}_{v_lbl}", v_lbl,
                    vx, 453, 20, 16, 11.5, "ffd4a55a",
                    "horizontallyCentred verticallyCentred", "Bold"
                ))

            comps.append(make_filmstrip_viz(
                f"viz_step_{tag}", "viz_step_strip.png", 17,
                viz_step_idx, 29, 407, 1222, 64
            ))
            comps.append(make_filmstrip_viz(
                f"viz_pat_vowel_{tag}", "viz_pat_vowel_strip.png", 24,
                viz_vowel_idx, 29, 407, 1222, 64
            ))

    # Belt-and-braces: ensure zero static Text labels anywhere in TUI.json hide on MPC OS
    fix_all_static_text_labels(tui)

    with open(tui_path, "w", encoding="utf-8") as f:
        f.write(gen_ui.dump_json(tui) + "\n")

    # Configure Q-Links.json: remap entries 4..7 -> Tab 5, SubTab 1..4 and populate all 16 physical knobs
    q_path = os.path.join(SKINS_DIR, "Q-Links.json")
    with open(q_path, "r", encoding="utf-8") as f:
        qdata = json.load(f)

    screen_entries = qdata.get("Screen Mode Q-Links", {}).get("map", [])
    bottom_live = [
        params_by_name["Sub Weight"],
        params_by_name["Toot / Overb"],
        params_by_name["Body Width"],
        params_by_name["Out Gain"],
    ]
    for idx in (1, 3):  # Tab 2 (GROOVE) and Tab 4 (SPACE) -> Q-Link 1..4
        if idx < len(screen_entries):
            qmap = screen_entries[idx].get("Q-Links", {})
            for q_i in range(4):
                key_name = f"Q-Link {q_i + 1}"
                if qmap.get(key_name, -1) == -1:
                    qmap[key_name] = bottom_live[q_i]

    # Entry 4 is SAMPLE -> Tab 4, SubTab 2 (paired with SPACE on F4)
    sample_upper_live = {
        "Q-Link 5":  params_by_name["Sample Route"],
        "Q-Link 6":  params_by_name["Sample Mode"],
        "Q-Link 7":  params_by_name["Sample Pitch"],
        "Q-Link 8":  params_by_name["Vowel Morph"],
        "Q-Link 9":  params_by_name["Vowel Peak"],
        "Q-Link 10": params_by_name["Wobble Depth"],
        "Q-Link 11": params_by_name["Tongue Snap"],
        "Q-Link 12": params_by_name["Space Mix"],
        "Q-Link 13": params_by_name["Phrase Pat"],
        "Q-Link 14": params_by_name["Wobble Rate"],
        "Q-Link 15": params_by_name["Lip Drive"],
        "Q-Link 16": params_by_name["Sub Weight"],
    }
    if len(screen_entries) > 4:
        smp_entry = screen_entries[4]
        smp_entry["Tab"] = 4
        smp_entry["SubTab"] = 2
        smp_qmap = smp_entry.get("Q-Links", {})
        for k_str, p_id in sample_upper_live.items():
            if smp_qmap.get(k_str, -1) == -1:
                smp_qmap[k_str] = p_id

    pat_upper_live = {
        "Q-Link 13": params_by_name["Wobble Rate"],
        "Q-Link 14": params_by_name["Phrase Pat"],
        "Q-Link 15": params_by_name["Breath Growl"],
        "Q-Link 16": params_by_name["Lip Drive"],
        "Q-Link 9":  params_by_name["Sniff Chuff"],
        "Q-Link 10": params_by_name["Sub Weight"],
        "Q-Link 11": params_by_name["Toot / Overb"],
        "Q-Link 12": params_by_name["Throat Growl"],
        "Q-Link 5":  params_by_name["Bore Damp"],
        "Q-Link 6":  params_by_name["Space Mix"],
        "Q-Link 7":  params_by_name["Body Width"],
        "Q-Link 8":  params_by_name["Out Gain"],
    }
    for sub_i in range(4):
        entry_idx = 5 + sub_i
        if entry_idx < len(screen_entries):
            entry = screen_entries[entry_idx]
            entry["Tab"] = 5
            entry["SubTab"] = sub_i + 1
            pat_qmap = entry.get("Q-Links", {})
            for k_str, p_id in pat_upper_live.items():
                if pat_qmap.get(k_str, -1) == -1:
                    pat_qmap[k_str] = p_id

    with open(q_path, "w", encoding="utf-8") as f:
        json.dump(qdata, f, indent=4)
        f.write("\n")

    print("  [skin] Didje v1.4 9-tab skin (SAMPLE sub-page on F4 + 4 pattern sub-pages on F5) written to plugins/Didje/skins/")


if __name__ == "__main__":
    if "--art-only" in sys.argv:
        render_procedural_art()
    else:
        build_skin()
