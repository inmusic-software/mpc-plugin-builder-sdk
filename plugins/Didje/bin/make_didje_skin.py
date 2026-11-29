#!/usr/bin/env python3
"""make_didje_skin.py - Build Didje's 5-tab Calibrated-Abyss skin, icon switches, 24-pad Matrix & visualizers.

1. Compiles & runs plugins/Didje/bin/gen_didje_art.cpp (via Zig C++ -O3) to render:
   - 5 x 1280x628 domain-warped FBM + 4x4 Bayer-dithered studio backdrops (bg_*.png)
   - 48 x 197x98 per-pattern rhythm-barcode & amber sniff-dot pad tiles (pat_00..23_{off,on}.png)
   - 32 x 58x40 custom vector-icon segment buttons (btn_{bore,throat,toot,space}_0..3_{off,on}.png)
   - 24-frame 1234x2496 standing-wave waveguide bore strip (viz_breath_strip.png)
   - 24-frame 1234x2496 traveling A-E-I-O-U 3-band formant curve strip (viz_vowel_strip.png)
2. Runs tools/gen_ui.py from ui.json + build/params.json into plugins/Didje/skins/.
3. Post-processes TUI.json (preserving duplicate "version" keys via gen_ui.Obj):
   - Indents top-left cell labels (+19 px) in pageData.componentDefinitions for zero yellow Q-badge overlap.
   - Clones radio4 into radioBore, radioThroat, radioToot, radioSpace with custom vector-icon PNGs,
     and fixes all segment/static Text labels to handleName="Invalid" + showWhenDataModelInvalid="Show".
   - Embeds the 6x4 instant-touch Pattern Matrix on PATTERNS (Tab 5, F5).
   - Embeds the 30 Hz live Breath + Formant FilmStrip visualizers on GROOVE & SPACE tabs.
   - Maps unassigned "Q-Link 1..16" slots to live performance parameters on every tab.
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
    ("Pulse",         "01 · 1 ST"),
    ("Aether Digiri", "02 · 8 ST"),
    ("Wakata Roll",   "03 · 4 ST"),
    ("Inhale Sniff",  "04 · 4 ST"),
    ("Triplet Whip",  "05 · 3 ST"),
    ("Psy Gallop",    "06 · 4 ST"),
    ("Trip-Hop Sway", "07 · 8 ST"),
    ("3:4 Polyrhythm","08 · 12 ST"),
    ("5:8 Euclidean", "09 · 8 ST"),
    ("7:16 Shaman",   "10 · 16 ST"),
    ("Double Tongue", "11 · 4 ST"),
    ("Cheek Bounce",  "12 · 4 ST"),
    ("Dingo Call",    "13 · 8 ST"),
    ("Kookaburra",    "14 · 8 ST"),
    ("Sub Throb",     "15 · 2 ST"),
    ("Acid Squelch",  "16 · 8 ST"),
    ("Neuro Chop",    "17 · 8 ST"),
    ("Dub Offbeat",   "18 · 4 ST"),
    ("Broken Beat",   "19 · 16 ST"),
    ("Didje Roll 16", "20 · 16 ST"),
    ("Breath Tide",   "21 · 4 ST"),
    ("Reverse Suck",  "22 · 2 ST"),
    ("Step Arp Vow",  "23 · 8 ST"),
    ("Chaos Drift",   "24 · 8 ST"),
]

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
    print("  [art] rendering 5 FBM backdrops, 48 pattern pads, 32 icon switches & 24-frame strips ...")
    subprocess.run([gen_bin, RAW_DIR], check=True)

    backdrops = ["bg_perform", "bg_groove", "bg_bore", "bg_space", "bg_patterns"]
    for name in backdrops:
        png_asset = os.path.join(ASSETS_DIR, name + ".png")
        rgba_file_to_png(os.path.join(RAW_DIR, name + ".rgba"), png_asset)
        shutil.copy2(png_asset, os.path.join(SKINS_DIR, name + ".png"))

    for i in range(24):
        for state in ("off", "on"):
            stem = f"pat_{i:02d}_{state}"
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

    for strip in ["viz_breath_strip", "viz_vowel_strip"]:
        rgba_file_to_png(
            os.path.join(RAW_DIR, strip + ".rgba"),
            os.path.join(SKINS_DIR, strip + ".png"),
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


def make_pattern_pad_button(pat_idx, total_pats, param_idx, x, y, w, h):
    return to_obj({
        "version": 2,
        "componentData": {
            "version": 1,
            "name": f"pat_btn_{pat_idx:02d}",
            "type": "Button",
            "data": {
                "version": 2,
                "onImage": f"pat_{pat_idx:02d}_on.png",
                "offImage": f"pat_{pat_idx:02d}_off.png",
                "buttonId": pat_idx,
                "numButtonsInGroup": total_pats,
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
        "BORE+VOX": ("DIDJE  //  WAVEGUIDE BORE & THROAT",  "F3  TUBE GEOMETRY, KARGYRAA & TOOT"),
        "SPACE":    ("DIDJE  //  ACOUSTIC CANYON & ADSR",   "F4  WOOD / CAVE / AETHER & CONTOUR"),
        "PATTERNS": ("DIDJE  //  24-PAD PHRASE LAUNCHER",   "F5  TAP ANY TILE FOR DIRECT PATTERN SHIFT  (AMBER DOT = SNIFF)"),
    }

    vowels = [("A", 86), ("E", 358), ("I", 631), ("O", 904), ("U", 1176)]
    phrase_param_idx = params_by_name["Phrase Pat"]

    for tab in tabs:
        tname = str(obj_get(tab, "tabName") or "")
        cdef = obj_get(tab, "componentDefinition")
        comps = obj_get(cdef, "componentsData")

        # Upgrade 4-way switches to custom icon defs & fix segment captions to sit cleanly below vector glyphs
        for comp in comps:
            cd = obj_get(comp, "componentData")
            cname = str(obj_get(cd, "name") or "")
            ctype = str(obj_get(cd, "type") or "")

            if cname in SWITCH_CONFIG and ctype == "radio4":
                new_def, _grp, _caps = SWITCH_CONFIG[cname]
                obj_set(cd, "type", new_def)
            elif ctype == "Label" and " seg " in cname:
                base_name, seg_s = cname.rsplit(" seg ", 1)
                if base_name in SWITCH_CONFIG:
                    seg_i = int(seg_s)
                    _def_n, _grp, short_caps = SWITCH_CONFIG[base_name]
                    ldata = obj_get(cd, "data")
                    obj_set(ldata, "handleName", "Invalid")
                    obj_set(ldata, "text", short_caps[seg_i])
                    tstyle = obj_get(ldata, "textStyle")
                    obj_set(tstyle, "colour", "ffdbe8ec")
                    font_obj = obj_get(tstyle, "font")
                    obj_set(font_obj, "style", "Bold")
                    obj_set(font_obj, "height", 11.5)
                    b_obj = obj_get(comp, "bounds")
                    obj_set(b_obj, "showWhenDataModelInvalid", "Show")
                    bx, by, bw, _bh = (int(v) for v in str(obj_get(b_obj, "bounds")).split())
                    obj_set(b_obj, "bounds", f"{bx} {by + 21} {bw} 17")

        if tname in tab_headers:
            left_h, right_h = tab_headers[tname]
            comps.append(make_static_label(f"hdr_l_{tname}", left_h, 24, 5, 580, 22, 15, "ff00e5c8", "left", "Bold"))
            comps.append(make_static_label(f"hdr_r_{tname}", right_h, 610, 6, 646, 20, 13, "ff7c929c", "right", "Regular"))

        if tname in ("GROOVE", "SPACE"):
            comps.append(make_filmstrip_viz(
                f"viz_breath_{tname}", "viz_breath_strip.png", 24,
                params_by_name["Viz Breath"], 23, 496, 1234, 104
            ))
            comps.append(make_filmstrip_viz(
                f"viz_vowel_{tname}", "viz_vowel_strip.png", 24,
                params_by_name["Viz Vowel"], 23, 496, 1234, 104
            ))
            comps.append(make_static_label(
                f"scope_title_{tname}", "AETHER BORE & FORMANT RESONANCE",
                34, 472, 420, 18, 12, "ff69868f", "left", "Bold"
            ))
            for v_lbl, vx in vowels:
                comps.append(make_static_label(
                    f"vow_{tname}_{v_lbl}", v_lbl, vx, 472, 20, 18, 13,
                    "ffd4a55a", "horizontallyCentred verticallyCentred", "Bold"
                ))

        elif tname == "PATTERNS":
            pad_w, pad_h = 197, 98
            for idx, (pat_title, badge_txt) in enumerate(PATTERN_META):
                col = idx % 6
                row = idx // 6
                px = 24 + col * 207
                py = 40 + row * 108
                comps.append(make_pattern_pad_button(idx, 24, phrase_param_idx, px, py, pad_w, pad_h))
                comps.append(make_static_label(
                    f"pat_badge_{idx:02d}", badge_txt,
                    px + 12, py + 7, pad_w - 24, 16, 12, "ff7aa8b2", "left", "Bold"
                ))
                comps.append(make_static_label(
                    f"pat_title_{idx:02d}", pat_title,
                    px + 12, py + 23, pad_w - 24, 26, 18, "fff2f8fa", "left", "Bold"
                ))

    # Belt-and-braces: ensure zero static Text labels anywhere in TUI.json hide on MPC OS
    fix_all_static_text_labels(tui)

    with open(tui_path, "w", encoding="utf-8") as f:
        f.write(gen_ui.dump_json(tui) + "\n")

    # Populate unassigned "Q-Link 1..16" slots (-1) so all 16 physical knobs remain live on every tab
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

    if len(screen_entries) >= 5:
        pat_qmap = screen_entries[4].get("Q-Links", {})
        pat_upper_live = {
            "Q-Link 13": params_by_name["Vowel Morph"],
            "Q-Link 14": params_by_name["Vowel Peak"],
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
        for k_str, p_id in pat_upper_live.items():
            if pat_qmap.get(k_str, -1) == -1:
                pat_qmap[k_str] = p_id

    with open(q_path, "w", encoding="utf-8") as f:
        json.dump(qdata, f, indent=4)
        f.write("\n")

    print("  [skin] Didje 5-tab custom skin, icon switches & 24-pad Matrix written to plugins/Didje/skins/")


if __name__ == "__main__":
    if "--art-only" in sys.argv:
        render_procedural_art()
    else:
        build_skin()
