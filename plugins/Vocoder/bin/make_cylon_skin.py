#!/usr/bin/env python3
"""Build plugins/Vocoder/skins/ with 8 bespoke animated Cylon robot macro tiles.

Runs tools/gen_ui.py on plugins/Vocoder/ui.json to generate the base 4-tab
skin, copies custom backgrounds from plugins/Vocoder/assets/, and upgrades
Tab 1 (MACROS) into a 2x4 grid of 180x180 22-frame themed robot FilmStrip
controls (CYLON, VP CHORUS, CLARITY, MONSTER / ANGEL, WOBBLE, ALIEN, STUTTER)
with clean Q-Link bank mapping.
"""

import json
import os
import shutil
import subprocess
import sys

BIN_DIR    = os.path.dirname(os.path.abspath(__file__))
PLUGIN_DIR = os.path.dirname(BIN_DIR)
SDK_ROOT   = os.path.dirname(os.path.dirname(PLUGIN_DIR))
BUILD_DIR  = os.path.join(PLUGIN_DIR, "build")
ASSETS_DIR = os.path.join(PLUGIN_DIR, "assets")
SKINS_DIR  = os.path.join(PLUGIN_DIR, "skins")
PARAMS_JSON = os.path.join(BUILD_DIR, "params.json")
UI_JSON     = os.path.join(PLUGIN_DIR, "ui.json")
GEN_UI_PY   = os.path.join(SDK_ROOT, "tools", "gen_ui.py")

sys.path.insert(0, os.path.join(SDK_ROOT, "tools"))
import gen_ui  # noqa: E402

MACRO_NAMES = [
    "CYLON", "VP CHORUS", "CLARITY", "MONSTER",
    "ANGEL", "WOBBLE", "ALIEN", "STUTTER",
]

MACRO_ACCENTS = [
    "ffff1e28", "ffff3c5f", "ffff5555", "ffdc121c",
    "ffff96a5", "ffff2d2d", "ffff1e6e", "ffff1e28",
]

SLOT_X = [23, 343, 663, 983]


def to_obj(v):
    if isinstance(v, gen_ui.Obj):
        return v
    if isinstance(v, dict):
        return gen_ui.Obj([(k, to_obj(val)) for k, val in v.items()])
    if isinstance(v, list):
        return [to_obj(x) for x in v]
    return v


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


def make_cylon_macro_def(idx):
    accent = MACRO_ACCENTS[idx]
    return to_obj({
        "key": f"cylonMacro{idx}",
        "value": {
            "version": 2,
            "actions": [
                {
                    "version": 1,
                    "onAction": "Mouse Down",
                    "handler": "Q-Link",
                    "handleName": "Data",
                    "additionalData": "",
                },
                {
                    "version": 1,
                    "onAction": "Double Click",
                    "handler": "Show Overlay",
                    "handleName": "Data",
                    "additionalData": "knob overlay",
                },
                {
                    "version": 1,
                    "onAction": "Enter Pressed",
                    "handler": "Show Overlay",
                    "handleName": "Data",
                    "additionalData": "knob overlay",
                },
            ],
            "backgroundData": {
                "version": 1,
                "focussed":   {"version": 1, "colour": "00000000", "image": ""},
                "unfocussed": {"version": 1, "colour": "00000000", "image": ""},
            },
            "ignoreMousePresses": False,
            "disableCoarseDataWheel": False,
            "componentsData": [
                {
                    "version": 2,
                    "componentData": {
                        "version": 1,
                        "name": "focus",
                        "type": "Focus",
                        "data": {
                            "version": 1,
                            "backgroundColour": "16ffffff",
                            "outlineColour": accent,
                            "backgroundInset": 4.0,
                            "outlineThickness": 1.5,
                        },
                    },
                    "handle remapping": {"version": 1, "map": []},
                    "bounds": {
                        "version": 1,
                        "acceptsHWFocus": "No",
                        "showWhenDataModelInvalid": "Show",
                        "whenVisible": "WhenFocussed",
                        "boundsType": "Absolute",
                        "bounds": "0 0 278 250",
                    },
                },
                {
                    "version": 2,
                    "componentData": {
                        "version": 1,
                        "name": "knob",
                        "type": "Knob",
                        "data": {
                            "version": 2,
                            "knobType": "FilmStrip",
                            "filmStrip": f"robot_strip_{idx}.png",
                            "numFrames": 22,
                            "invert": False,
                            "handleName": "Data",
                        },
                    },
                    "handle remapping": {"version": 1, "map": []},
                    "bounds": {
                        "version": 1,
                        "acceptsHWFocus": "No",
                        "showWhenDataModelInvalid": "Show",
                        "whenVisible": "Always",
                        "boundsType": "Absolute",
                        "bounds": "49 4 180 180",
                    },
                },
                {
                    "version": 2,
                    "componentData": {
                        "version": 1,
                        "name": "name",
                        "type": "Label",
                        "data": {
                            "version": 1,
                            "textStyle": {
                                "version": 1,
                                "font": {
                                    "version": 1,
                                    "name": "Titillium Web",
                                    "style": "Regular",
                                    "height": 24.0,
                                },
                                "colour": "fff0f2f5",
                                "justification": "horizontallyCentred",
                                "case": "Original",
                            },
                            "type": "Name",
                            "handleName": "Data",
                        },
                    },
                    "handle remapping": {"version": 1, "map": []},
                    "bounds": {
                        "version": 1,
                        "acceptsHWFocus": "No",
                        "showWhenDataModelInvalid": "Show",
                        "whenVisible": "Always",
                        "boundsType": "Absolute",
                        "bounds": "10 186 258 30",
                    },
                },
                {
                    "version": 2,
                    "componentData": {
                        "version": 1,
                        "name": "value",
                        "type": "Label",
                        "data": {
                            "version": 1,
                            "textStyle": {
                                "version": 1,
                                "font": {
                                    "version": 1,
                                    "name": "Titillium Web",
                                    "style": "Regular",
                                    "height": 22.0,
                                },
                                "colour": accent,
                                "justification": "horizontallyCentred",
                                "case": "Original",
                            },
                            "type": "Value",
                            "handleName": "Data",
                        },
                    },
                    "handle remapping": {"version": 1, "map": []},
                    "bounds": {
                        "version": 1,
                        "acceptsHWFocus": "No",
                        "showWhenDataModelInvalid": "Show",
                        "whenVisible": "Always",
                        "boundsType": "Absolute",
                        "bounds": "10 214 258 28",
                    },
                },
            ],
        },
    })


def main():
    os.makedirs(SKINS_DIR, exist_ok=True)

    # 1. Generate base TUI.json, Q-Links.json, and kit PNGs into plugins/Vocoder/skins/
    subprocess.run(
        [
            sys.executable, GEN_UI_PY,
            "--params", PARAMS_JSON,
            "--ui", UI_JSON,
            "--out", SKINS_DIR,
            "--kit-cache", BUILD_DIR,
        ],
        check=True,
    )

    # 2. Copy page backgrounds from assets/ into skins/
    for fname in ("bg_macros.png", "bg_vocoder.png", "bg_carrier.png", "bg_fx.png"):
        src = os.path.join(ASSETS_DIR, fname)
        if os.path.isfile(src):
            shutil.copy2(src, os.path.join(SKINS_DIR, fname))

    # Verify all 8 robot filmstrips exist in skins/
    for idx in range(8):
        p = os.path.join(SKINS_DIR, f"robot_strip_{idx}.png")
        if not os.path.isfile(p):
            raise FileNotFoundError(f"Missing {p}; run plugins/Vocoder/bin/gen_robot_strips.ps1 first.")

    # 3. Load params.json to look up parameter indices by name
    with open(PARAMS_JSON, "r", encoding="utf-8") as f:
        params_data = json.load(f)
    param_idx = {p["name"]: p["index"] for p in params_data["params"]}

    # 4. Patch TUI.json (preserving exact key ordering via gen_ui.Obj)
    tui_path = os.path.join(SKINS_DIR, "TUI.json")
    with open(tui_path, "r", encoding="utf-8") as f:
        tui = json.load(f, object_pairs_hook=gen_ui.Obj)

    page_data = obj_get(tui, "pageData")
    comp_defs = obj_get(page_data, "componentDefinitions")
    local_defs = obj_get(comp_defs, "localComponentDefinitions")
    for idx in range(8):
        local_defs.append(make_cylon_macro_def(idx))

    tabs = obj_get(page_data, "tabs")
    for tab in tabs:
        if obj_get(tab, "tabName") == "MACROS":
            cdef = obj_get(tab, "componentDefinition")
            comps = obj_get(cdef, "componentsData")
            for c in comps:
                cd = obj_get(c, "componentData")
                cname = obj_get(cd, "name") or ""
                if cname in MACRO_NAMES:
                    idx = MACRO_NAMES.index(cname)
                    obj_set(cd, "type", f"cylonMacro{idx}")
                    y = 44 if idx < 4 else 344
                    bounds_obj = obj_get(c, "bounds")
                    obj_set(bounds_obj, "bounds", f"{SLOT_X[idx % 4]} {y} 278 250")
            # 2 clean horizontal Q-Link bank rectangles wrapping Row 1 and Row 2
            obj_set(tab, "qlinkBoundsData", ["13 38 1258 262", "13 338 1258 262"])

    with open(tui_path, "w", encoding="utf-8") as f:
        f.write(gen_ui.dump_json(tui) + "\n")

    # 5. Patch Q-Links.json so Tab 1 (MACROS) maps cleanly to 2 RowTopDown banks (Row 1 = Q13..16, Row 2 = Q9..12)
    qlinks_path = os.path.join(SKINS_DIR, "Q-Links.json")
    with open(qlinks_path, "r", encoding="utf-8") as f:
        ql = json.load(f)

    row1 = [param_idx[n] for n in MACRO_NAMES[:4]]
    row2 = [param_idx[n] for n in MACRO_NAMES[4:]]
    slot_vals = [-1] * 8 + row2 + row1  # Q-Link 1..8 = -1, 9..12 = Row 2, 13..16 = Row 1
    for entry in ql.get("Screen Mode Q-Links", {}).get("map", []):
        if entry.get("Tab") == 1 and entry.get("SubTab") == 1:
            entry["Bank Direction"] = "RowTopDown"
            qdict = entry.get("Q-Links", {})
            for q in range(16):
                qdict[f"Q-Link {q + 1}"] = slot_vals[q]

    with open(qlinks_path, "w", encoding="utf-8") as f:
        json.dump(ql, f, indent=4)
        f.write("\n")

    print("Built Cylon custom skin in", SKINS_DIR)


if __name__ == "__main__":
    main()
