#!/usr/bin/env python3
"""Render an interactive local HTML5 preview of the Didje MPC Plugin Skins UI.

Usage:
    python plugins/Didje/bin/preview_ui.py [--no-open] [--out PATH]

Reads:
    - plugins/Didje/build/PhilippeBack - VST - Didje/Plugin Skins/TUI.json
    - plugins/Didje/build/PhilippeBack - VST - Didje/Plugin Skins/Q-Links.json
    - plugins/Didje/build/params.json
    - plugins/Didje/build/native/didje.(dll|dylib|so) (optional: extracts all 96 preset vectors)
    - PNG filmstrips, FBM backdrops, vector-icon switches & 24 pattern pads in Plugin Skins/

Generates a self-contained HTML5 Canvas previewer (1280x628 MPC touch screen)
with all 5 tabs (PERFORM, GROOVE, BORE+VOX, SPACE, PATTERNS), 96 factory presets,
24-pad direct phrase launcher, live 30 Hz Aether Bore & Formant visualizer,
Q-Link row focus rectangles + Q-badges, and a "Save PNG" export button.
Standard library only.
"""

import argparse
import base64
import ctypes
import json
import os
import sys
import webbrowser

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PLUGIN_DIR = os.path.dirname(SCRIPT_DIR)
BUILD_DIR = os.path.join(PLUGIN_DIR, "build")
SKIN_DIR = os.path.join(BUILD_DIR, "PhilippeBack - VST - Didje", "Plugin Skins")
TUI_PATH = os.path.join(SKIN_DIR, "TUI.json")
QLINKS_PATH = os.path.join(SKIN_DIR, "Q-Links.json")
PARAMS_PATH = os.path.join(BUILD_DIR, "params.json")
DEFAULT_OUT = os.path.join(BUILD_DIR, "ui_preview.html")


def load_json(path):
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def encode_pngs(skin_dir):
    images = {}
    for name in sorted(os.listdir(skin_dir)):
        if name.lower().endswith(".png"):
            p = os.path.join(skin_dir, name)
            with open(p, "rb") as f:
                b64 = base64.b64encode(f.read()).decode("ascii")
            images[name] = "data:image/png;base64," + b64
    return images


def extract_presets_from_native_binary(num_programs, num_params):
    """Load native didje.(dll|dylib|so) if present to read normalized values for all 96 presets."""
    ext = ".dll" if os.name == "nt" else (".dylib" if sys.platform == "darwin" else ".so")
    lib_path = os.path.join(BUILD_DIR, "native", "didje" + ext)
    if not os.path.isfile(lib_path):
        return None

    try:
        VstIntPtr = ctypes.c_int64 if ctypes.sizeof(ctypes.c_void_p) == 8 else ctypes.c_int32
        VstInt32 = ctypes.c_int32

        class AEffect(ctypes.Structure):
            pass

        AudioMasterProc = ctypes.CFUNCTYPE(
            VstIntPtr, ctypes.POINTER(AEffect), VstInt32, VstInt32, VstIntPtr, ctypes.c_void_p, ctypes.c_float
        )
        DispatcherProc = ctypes.CFUNCTYPE(
            VstIntPtr, ctypes.POINTER(AEffect), VstInt32, VstInt32, VstIntPtr, ctypes.c_void_p, ctypes.c_float
        )
        SetParamProc = ctypes.CFUNCTYPE(None, ctypes.POINTER(AEffect), VstInt32, ctypes.c_float)
        GetParamProc = ctypes.CFUNCTYPE(ctypes.c_float, ctypes.POINTER(AEffect), VstInt32)

        AEffect._fields_ = [
            ("magic", VstInt32),
            ("dispatcher", DispatcherProc),
            ("process", ctypes.c_void_p),
            ("setParameter", SetParamProc),
            ("getParameter", GetParamProc),
            ("numPrograms", VstInt32),
            ("numParams", VstInt32),
            ("numInputs", VstInt32),
            ("numOutputs", VstInt32),
            ("flags", VstInt32),
            ("resvd1", VstIntPtr),
            ("resvd2", VstIntPtr),
            ("initialDelay", VstInt32),
            ("realQualities", VstInt32),
            ("offQualities", VstInt32),
            ("ioRatio", ctypes.c_float),
            ("object", ctypes.c_void_p),
            ("user", ctypes.c_void_p),
            ("uniqueID", VstInt32),
            ("version", VstInt32),
            ("processReplacing", ctypes.c_void_p),
            ("processDoubleReplacing", ctypes.c_void_p),
            ("future", ctypes.c_char * 56),
        ]

        @AudioMasterProc
        def host_cb(_eff, opcode, _idx, _val, _ptr, _opt):
            return 2400 if opcode == 1 else 0

        dll = ctypes.CDLL(lib_path)
        dll.VSTPluginMain.argtypes = [AudioMasterProc]
        dll.VSTPluginMain.restype = ctypes.POINTER(AEffect)

        eff_p = dll.VSTPluginMain(host_cb)
        eff = eff_p.contents
        eff.dispatcher(eff_p, 0, 0, 0, None, 0.0)  # effOpen

        presets = []
        for prog_idx in range(num_programs):
            eff.dispatcher(eff_p, 2, 0, prog_idx, None, 0.0)  # effSetProgram
            vals = [round(float(eff.getParameter(eff_p, p_i)), 5) for p_i in range(num_params)]
            presets.append(vals)

        eff.dispatcher(eff_p, 1, 0, 0, None, 0.0)  # effClose
        return presets
    except Exception as exc:
        print(f"WARNING: Could not extract preset vectors from native binary ({exc})", file=sys.stderr)
        return None


HTML_TEMPLATE = r"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Didje v1.3.0 — MPC Standalone UI Preview</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    background: #06090c;
    color: #eaf4f7;
    font-family: "Titillium Web", "Segoe UI", system-ui, sans-serif;
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 18px;
    gap: 12px;
    user-select: none;
  }
  .toolbar {
    width: 1304px;
    max-width: 100%;
    display: flex;
    flex-wrap: wrap;
    justify-content: space-between;
    align-items: center;
    gap: 10px;
    background: #0d1419;
    border: 1px solid #1e333c;
    border-radius: 6px;
    padding: 9px 14px;
    font-size: 13px;
  }
  .toolbar-left {
    display: flex;
    align-items: center;
    gap: 10px;
    flex-wrap: wrap;
  }
  .toolbar .title {
    font-weight: 700;
    letter-spacing: 0.6px;
    color: #00e5c8;
  }
  .toolbar .hint {
    color: #7c98a2;
    font-size: 12px;
  }
  .toolbar-controls {
    display: flex;
    align-items: center;
    gap: 8px;
    flex-wrap: wrap;
  }
  .toolbar select {
    background: #121c22;
    color: #eaf4f7;
    border: 1px solid #294652;
    border-radius: 4px;
    padding: 5px 8px;
    font-size: 12.5px;
    font-weight: 600;
    cursor: pointer;
    min-width: 220px;
  }
  .toolbar select:focus {
    outline: none;
    border-color: #00e5c8;
  }
  .toolbar button {
    background: #121c22;
    color: #eaf4f7;
    border: 1px solid #294652;
    border-radius: 4px;
    padding: 5px 11px;
    cursor: pointer;
    font-size: 12.5px;
    font-weight: 600;
    transition: background 0.12s, color 0.12s, border-color 0.12s;
  }
  .toolbar button:hover {
    border-color: #00e5c8;
    color: #00e5c8;
  }
  .toolbar button.active-toggle {
    background: rgba(0, 229, 200, 0.16);
    border-color: #00e5c8;
    color: #00e5c8;
  }
  .mpc-frame {
    background: #11171c;
    border: 2px solid #22353f;
    border-radius: 8px;
    padding: 10px;
    box-shadow: 0 18px 54px rgba(0, 0, 0, 0.78);
  }
  canvas {
    display: block;
    width: 1280px;
    height: 628px;
    max-width: calc(100vw - 48px);
    height: auto;
    cursor: pointer;
    border-radius: 4px;
  }
  .tab-bar {
    display: grid;
    grid-template-columns: repeat(5, 1fr);
    gap: 6px;
    margin-top: 8px;
    width: 1280px;
    max-width: calc(100vw - 48px);
  }
  .tab-btn {
    background: #131c22;
    color: #88a2ac;
    border: 1px solid #243842;
    border-radius: 4px;
    padding: 9px 6px;
    font-size: 13px;
    font-weight: 700;
    letter-spacing: 0.7px;
    cursor: pointer;
    text-align: center;
  }
  .tab-btn:hover {
    border-color: #00e5c8;
    color: #d6f5f0;
  }
  .tab-btn.active {
    background: #00e5c8;
    color: #071214;
    border-color: #00e5c8;
    box-shadow: 0 0 14px rgba(0, 229, 200, 0.28);
  }
  .status-bar {
    width: 1304px;
    max-width: 100%;
    display: flex;
    justify-content: space-between;
    color: #7c98a2;
    font-size: 12px;
    font-family: ui-monospace, Consolas, monospace;
  }
</style>
</head>
<body>
  <div class="toolbar">
    <div class="toolbar-left">
      <span class="title">DIDJE v1.3.0 — AETHER EDITION UI (1280×628)</span>
      <span class="hint">Click F5 to cycle 4 Pattern Sub-Pages (48 pats) · Direct-tap Rate Divs · Drag knobs/faders</span>
    </div>
    <div class="toolbar-controls">
      <select id="presetSelect" title="Load Factory Preset"></select>
      <label style="color:#88a2ac;font-size:12px;display:flex;align-items:center;gap:5px;">
        Pad AT
        <input id="atSlider" type="range" min="0" max="100" value="0" style="width:74px;accent-color:#00e5c8;cursor:pointer;">
      </label>
      <button id="btnAnim" class="active-toggle" title="Animate 30 Hz Bore, Formant & 16-Step Playhead">Scope: Live</button>
      <button id="btnBadges" class="active-toggle" title="Show MPC Q-Link Hardware Badges">Q-Badges</button>
      <button id="btnReset">Init Patch</button>
      <button id="btnSavePng">Save PNG</button>
    </div>
  </div>

  <div class="mpc-frame">
    <canvas id="screen" width="1280" height="628"></canvas>
    <div class="tab-bar" id="tabBar"></div>
  </div>

  <div class="status-bar">
    <span id="statusLeft">Ready</span>
    <span id="statusRight"></span>
  </div>

<script>
const TUI = __TUI_JSON__;
const QLINKS = __QLINKS_JSON__;
const PARAMS_INFO = __PARAMS_JSON__;
const PRESETS_DATA = __PRESETS_JSON__;
const IMAGES_B64 = __IMAGES_JSON__;

const canvas = document.getElementById("screen");
const ctx = canvas.getContext("2d");
const tabBar = document.getElementById("tabBar");
const statusLeft = document.getElementById("statusLeft");
const statusRight = document.getElementById("statusRight");
const presetSelect = document.getElementById("presetSelect");
const btnAnim = document.getElementById("btnAnim");
const btnBadges = document.getElementById("btnBadges");

// Exact plain-value ranges & skews matching Didje.cpp
const PARAM_SPECS = {
  0:  { min: -24.0, max: 6.0,    unit: " dB", decimals: 1, skew: 1.0 },
  1:  { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  2:  { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  4:  { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  5:  { min: -24.0, max: 24.0,   unit: " st", decimals: 1, skew: 1.0 },
  6:  { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  7:  { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  8:  { min: 0.0,   max: 200.0,  unit: " ms", decimals: 0, skew: 1.0 },
  9:  { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  10: { min: 2.0,   max: 250.0,  unit: " ms", decimals: 0, skew: 1.0 },
  11: { min: 20.0,  max: 450.0,  unit: " ms", decimals: 0, skew: 1.0 },
  13: { min: -50.0, max: 50.0,   unit: "%",   decimals: 0, skew: 1.0 },
  14: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  15: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  17: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  19: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  21: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  22: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  24: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  25: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  26: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  27: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
  28: { min: 20.0,  max: 1500.0, unit: " ms", decimals: 0, skew: 0.55 },
  29: { min: 0.0,   max: 100.0,  unit: "%",   decimals: 0, skew: 1.0 },
};

// 48 circular-breathing phrase accent & vowel tables (for live scope & 16-step playhead simulation)
const PHRASE_ACCENTS = [
  [10], [10,4,8,9,6,3,9,7], [10,7,9,3], [9,3,6,10], [10,6,8], [2,9,8,10],
  [10,0,5,8,3,9,0,7], [10,3,6,9,4,7,10,3,8,9,4,6], [10,2,9,8,2,10,8,3],
  [10,2,8,3,9,2,8,4,10,2,9,3,8,2,9,5], [10,8,9,7], [10,8,4,9],
  [10,9,2,0,8,10,3,0], [8,9,10,9,7,4,2,0], [10,5], [10,0,9,10,0,8,4,10],
  [10,0,8,0,10,9,0,8], [2,10,3,9], [10,0,4,9,0,3,10,0,6,9,0,4,10,0,8,5],
  [10,5,8,6,9,4,10,8,9,5,8,7,10,9,7,10], [6,9,10,4], [9,10],
  [9,9,9,9,9,9,9,10], [9,6,8,5,10,4,9,7],
  // 24..47: v1.3 Expanded Sub-Banks
  [10,8,9,7,10,6,9,8], [10,5,4,9,8,7,5,9], [0,5,9,10], [1,9,8,10,7,9],
  [10,3,5,10,3,6,10,7], [2,7,9,6,2,8,10,7], [9,3,7,10,2,8,6,9,9,3,8,10,4,9,7,10],
  [10,0,7,10,0,9,0,8,10,6,0,10,8,0,9,10], [2,9,8,9,2,9,8,10,2,9,8,9,10,9,10,10],
  [10,2,3,9,2,3,10,2,3,4,9,2,3,10,4,6], [10,4,9,4,10,6,8],
  [10,4,9,8,3,10,7,9,4,10,8,3,9,8,10,5], [10,6,0,3,0,0,8,4,0,5,10,7,0,3,8,5],
  [10,5,2,0,10,8,4,7], [8,8,9,9,10,9,9,8], [10,6,9,4,10,7,8,5],
  [8,8,9,9,9,9,10,10], [10,9,0,10,9,0,10,0,10,9,0,10,0,10,0,10],
  [2,3,4,6,7,8,9,10], [10,6,9,6,10,7,9,7], [9,9,8,9,9,10,8,9],
  [8,7,7,10], [10,7,5,3,9,6,4,2,10,8,6,4], [10,9,8,7,6,5,4,3]
];
const PHRASE_VOWELS = [
  [10], [8,3,9,10,4,2,7,9], [9,5,10,1], [7,2,5,10], [10,4,7], [1,8,7,10],
  [9,2,4,8,2,10,3,6], [10,2,5,8,3,6,9,2,7,10,3,5], [10,1,8,6,1,9,7,2],
  [9,2,7,3,10,2,6,4,9,2,8,3,7,2,10,5], [10,6,9,5], [9,10,3,7],
  [10,8,2,0,7,10,3,1], [6,8,10,9,7,4,2,0], [8,3], [10,1,8,10,1,9,3,10],
  [10,0,7,0,9,10,0,8], [1,10,2,8], [9,1,3,10,1,2,9,1,5,8,1,4,10,1,7,5],
  [7,3,8,4,9,2,10,6,8,3,7,5,10,9,6,10], [4,8,10,3], [8,10],
  [0,5,10,3,8,2,9,6], [8,4,9,3,10,2,7,6],
  // 24..47: v1.3 Expanded Sub-Banks
  [9,6,8,5,10,4,8,9], [8,3,2,9,7,6,3,10], [0,4,8,10], [1,8,6,10,5,9],
  [10,2,4,9,2,5,10,6], [1,5,7,4,1,6,9,5], [8,2,6,10,1,7,4,8,8,2,7,10,3,8,6,10],
  [10,0,5,9,0,10,0,6,9,4,0,10,7,0,8,10], [1,7,6,8,1,7,6,9,1,8,7,8,10,8,9,10],
  [9,2,3,8,2,3,10,2,3,4,8,2,3,9,4,6], [9,3,8,3,10,5,7],
  [9,3,8,7,2,10,6,8,3,9,7,2,8,7,10,4], [9,5,0,2,0,0,8,3,0,4,10,6,0,2,9,4],
  [8,4,1,0,10,9,3,6], [0,3,5,8,10,8,5,3], [1,8,5,10,0,9,4,7],
  [0,1,3,4,6,7,9,10], [8,7,0,9,7,0,10,0,8,7,0,9,0,10,0,10],
  [1,2,3,5,6,8,9,10], [9,3,8,3,10,4,8,4], [0,10,1,9,2,10,0,8],
  [0,1,2,10], [2,4,6,8,3,5,7,9,1,5,8,10], [10,9,7,6,5,4,2,1]
];
const WOBBLE_BEATS = [2.0, 1.0, 1.5, 0.5, 0.75, 0.333333, 0.25, 0.166667, 0.125];

const imgs = {};
let loadedCount = 0;
const imgKeys = Object.keys(IMAGES_B64);

const paramValues = PARAMS_INFO.params.map(p => p.default);
let activeTabIdx = 0;
let selectedParamIdx = -1;
let activeQlinkGroup = 0;
let animateScope = true;
let showQBadges = true;

// Populate 96-preset selector
(PARAMS_INFO.programs || ["Init Eucalyptus"]).forEach((progName, idx) => {
  const opt = document.createElement("option");
  opt.value = String(idx);
  opt.textContent = `${String(idx + 1).padStart(2, "0")}. ${progName}`;
  presetSelect.appendChild(opt);
});

presetSelect.onchange = () => {
  const idx = parseInt(presetSelect.value, 10);
  if (PRESETS_DATA && PRESETS_DATA[idx]) {
    for (let i = 0; i < Math.min(paramValues.length, PRESETS_DATA[idx].length); i++) {
      if (i < 30) paramValues[i] = PRESETS_DATA[idx][i];
    }
    render();
  }
};

function parseBounds(b) {
  const parts = String(b).split(" ").map(Number);
  return { x: parts[0], y: parts[1], w: parts[2], h: parts[3] };
}

function argbToCss(argb) {
  if (!argb || argb.length !== 8) return "#ffffff";
  const a = parseInt(argb.slice(0, 2), 16) / 255;
  const r = parseInt(argb.slice(2, 4), 16);
  const g = parseInt(argb.slice(4, 6), 16);
  const b = parseInt(argb.slice(6, 8), 16);
  return `rgba(${r},${g},${b},${a.toFixed(3)})`;
}

const localDefs = {};
for (const def of TUI.pageData.componentDefinitions.localComponentDefinitions) {
  localDefs[def.key] = def.value;
}

const tabs = TUI.pageData.tabs;
const fnGroups = [];
const fnMap = new Map();
tabs.forEach((tab, idx) => {
  const fk = tab.fnKeyIndex ?? idx;
  if (!fnMap.has(fk)) {
    const grp = { fnKeyIndex: fk, subTabs: [], activeSub: 0 };
    fnMap.set(fk, grp);
    fnGroups.push(grp);
  }
  fnMap.get(fk).subTabs.push({ tab, idx });
});
fnGroups.sort((a, b) => a.fnKeyIndex - b.fnKeyIndex);
fnGroups.forEach(g => g.subTabs.sort((a, b) => (a.tab.fnKeySubIndex ?? 0) - (b.tab.fnKeySubIndex ?? 0)));

tabBar.style.gridTemplateColumns = `repeat(${fnGroups.length}, 1fr)`;

function updateTabButtons() {
  document.querySelectorAll(".tab-btn").forEach((b, gIdx) => {
    const grp = fnGroups[gIdx];
    const cur = grp.subTabs[grp.activeSub];
    const isActive = cur.idx === activeTabIdx;
    b.classList.toggle("active", isActive);
    const fkLabel = `F${gIdx + 1}`;
    b.textContent = grp.subTabs.length > 1
      ? `${fkLabel} · ${cur.tab.tabName} (${grp.activeSub + 1}/${grp.subTabs.length})`
      : `${fkLabel} · ${cur.tab.tabName}`;
  });
}

fnGroups.forEach((grp) => {
  const btn = document.createElement("button");
  btn.className = "tab-btn";
  btn.onclick = () => {
    const cur = grp.subTabs[grp.activeSub];
    if (cur.idx === activeTabIdx && grp.subTabs.length > 1) {
      grp.activeSub = (grp.activeSub + 1) % grp.subTabs.length;
    }
    activeTabIdx = grp.subTabs[grp.activeSub].idx;
    selectedParamIdx = -1;
    activeQlinkGroup = 0;
    updateTabButtons();
    render();
  };
  tabBar.appendChild(btn);
});
updateTabButtons();

function getParamChoiceIndex(pIdx) {
  const p = PARAMS_INFO.params[pIdx];
  if (!p || !p.choices || p.choices.length === 0) return 0;
  return Math.min(p.choices.length - 1, Math.max(0, Math.round(paramValues[pIdx] * (p.choices.length - 1))));
}

function formatParamValue(pIdx) {
  const p = PARAMS_INFO.params[pIdx];
  const v = Math.min(1, Math.max(0, paramValues[pIdx] ?? 0));
  if (p.choices && p.choices.length > 0) {
    const ci = Math.min(p.choices.length - 1, Math.max(0, Math.round(v * (p.choices.length - 1))));
    return p.choices[ci];
  }
  const spec = PARAM_SPECS[pIdx];
  if (spec) {
    const shaped = spec.skew !== 1.0 ? Math.pow(v, 1.0 / spec.skew) : v;
    const plain = spec.min + (spec.max - spec.min) * shaped;
    const prefix = (spec.min < 0 && plain > 0.04) ? "+" : "";
    return prefix + plain.toFixed(spec.decimals) + spec.unit;
  }
  return Math.round(v * 100) + "%";
}

function checkVisible(comp) {
  if (!comp.bounds) return true;
  const inv = comp.bounds.additionalInvalidatingHandles;
  if (Array.isArray(inv)) {
    for (const h of inv) {
      const m = String(h).match(/^IndexedEnabling\/(\d+)\/(\d+)\/Parameter (\d+)$/);
      if (m) {
        const targetIdx = parseInt(m[1], 10);
        const pIdx = parseInt(m[3], 10);
        if (getParamChoiceIndex(pIdx) !== targetIdx) return false;
      }
    }
  }
  const vis = comp.bounds.whenVisible;
  if (!vis || vis === "Always") return true;
  if (vis === "WhenFocussed") return false;
  if (typeof vis === "object" && vis.handleName) {
    const m = String(vis.handleName).match(/Parameter (\d+)/);
    if (m) {
      const pIdx = parseInt(m[1], 10);
      return getParamChoiceIndex(pIdx) === vis.value;
    }
  }
  return true;
}

function drawFilmStrip(imgName, numFrames, normVal, dx, dy, dw, dh) {
  const img = imgs[imgName];
  if (!img) return;
  const frameH = img.height / numFrames;
  const frameIdx = Math.min(numFrames - 1, Math.max(0, Math.round(normVal * (numFrames - 1))));
  ctx.drawImage(img, 0, frameIdx * frameH, img.width, frameH, dx, dy, dw, dh);
}

function resolveParamIndex(comp, fallback) {
  let pIdx = fallback;
  if (comp["handle remapping"] && comp["handle remapping"].map) {
    for (const m of comp["handle remapping"].map) {
      if (m.key === "Data" && String(m.value).startsWith("Parameter ")) {
        pIdx = parseInt(String(m.value).replace("Parameter ", ""), 10);
      }
    }
  }
  return pIdx;
}

function renderComponent(comp, offsetX = 0, offsetY = 0, paramOverride = null) {
  if (!checkVisible(comp)) return;
  const b = parseBounds(comp.bounds.bounds);
  const x = b.x + offsetX;
  const y = b.y + offsetY;
  const w = b.w;
  const h = b.h;
  const cd = comp.componentData;
  const type = cd.type;
  const pIdx = resolveParamIndex(comp, paramOverride);

  if (type === "Label") {
    const d = cd.data;
    const ts = d.textStyle;
    ctx.save();
    ctx.fillStyle = argbToCss(ts.colour);
    const fh = ts.font.height || 18;
    const weight = (ts.font.style || "").toLowerCase().includes("bold") ? "700" : "600";
    ctx.font = `${weight} ${Math.max(10, Math.round(fh * 0.78))}px "Titillium Web", "Segoe UI", sans-serif`;
    ctx.textBaseline = "middle";
    let text = d.text || "";
    if ((d.type === "Name" || d.type === "ParameterName") && pIdx !== null) text = PARAMS_INFO.params[pIdx].name;
    else if ((d.type === "Value" || d.type === "ParameterValue") && pIdx !== null) text = formatParamValue(pIdx);

    const just = String(ts.justification || "");
    if (just === "centre" || just.includes("horizontallyCentred")) {
      ctx.textAlign = "center";
      ctx.fillText(text, x + w / 2, y + h / 2, w - 2);
    } else if (just.includes("right")) {
      ctx.textAlign = "right";
      ctx.fillText(text, x + w - 4, y + h / 2, w - 4);
    } else {
      ctx.textAlign = "left";
      ctx.fillText(text, x + 2, y + h / 2, w - 4);
    }
    ctx.restore();
    return;
  }

  if (type === "Rectangle") {
    const d = cd.data;
    ctx.save();
    if (d.fillColour && !d.fillColour.startsWith("00")) {
      ctx.fillStyle = argbToCss(d.fillColour);
      ctx.fillRect(x, y, w, h);
    }
    if (d.strokeColour && d.strokeThickness > 0) {
      ctx.strokeStyle = argbToCss(d.strokeColour);
      ctx.lineWidth = d.strokeThickness;
      ctx.strokeRect(x, y, w, h);
    }
    ctx.restore();
    return;
  }

  if (type === "Knob" || type === "FilmStrip") {
    const d = cd.data;
    const normVal = pIdx !== null ? paramValues[pIdx] : 0;
    const imgName = d.filmStrip || d.image;
    drawFilmStrip(imgName, d.numFrames || 127, normVal, x, y, w, h);
    return;
  }

  if (type === "Image") {
    const d = cd.data;
    if (d.imageType === "FilmStrip") {
      const normVal = pIdx !== null ? paramValues[pIdx] : 0;
      drawFilmStrip(d.image, d.numFrames || 24, normVal, x, y, w, h);
    } else if (d.image && imgs[d.image]) {
      ctx.drawImage(imgs[d.image], x, y, w, h);
    }
    return;
  }

  if (type === "Button") {
    const d = cd.data;
    const nGrp = d.numButtonsInGroup || 1;
    let isOn = false;
    if (pIdx !== null) {
      if (nGrp === 1) {
        isOn = paramValues[pIdx] >= 0.5;
      } else {
        const bid = (d.buttonId !== undefined) ? d.buttonId : 0;
        const ci = Math.min(nGrp - 1, Math.max(0, Math.round(paramValues[pIdx] * (nGrp - 1))));
        isOn = (ci === bid);
      }
    }
    const imgName = isOn ? d.onImage : d.offImage;
    if (imgs[imgName]) ctx.drawImage(imgs[imgName], x, y, w, h);
    return;
  }

  if (type === "Toggle") {
    const d = cd.data;
    const isOn = pIdx !== null ? paramValues[pIdx] >= 0.5 : false;
    const imgName = isOn ? d.onImage : d.offImage;
    if (imgs[imgName]) ctx.drawImage(imgs[imgName], x, y, w, h);
    return;
  }

  if (localDefs[type]) {
    const def = localDefs[type];
    ctx.save();
    ctx.fillStyle = "rgba(13, 21, 27, 0.58)";
    ctx.strokeStyle = (pIdx !== null && pIdx === selectedParamIdx) ? "#00e5c8" : "rgba(38, 64, 74, 0.45)";
    ctx.lineWidth = (pIdx !== null && pIdx === selectedParamIdx) ? 2 : 1;
    ctx.beginPath();
    ctx.roundRect(x, y, w, h, 6);
    ctx.fill();
    ctx.stroke();
    ctx.restore();

    for (const sub of def.componentsData) {
      if (sub.componentData.type === "Focus") continue;
      renderComponent(sub, x, y, pIdx);
    }
  }
}

function drawQLinkHardwareBadges(tab) {
  if (!showQBadges) return;
  // MPC OS maps 4x4 grid slots in row-major order: Row 0 = Q13..16, Row 1 = Q9..12, Row 2 = Q5..8, Row 3 = Q1..4
  const rowStartQ = [13, 9, 5, 1];
  for (const comp of tab.componentDefinition.componentsData) {
    const type = comp.componentData.type;
    if (!localDefs[type]) continue;
    const b = parseBounds(comp.bounds.bounds);
    const col = Math.min(3, Math.max(0, Math.round((b.x - 24) / 316)));
    const row = Math.min(3, Math.max(0, Math.round((b.y - 45) / 150)));
    const qNum = rowStartQ[row] + col;

    ctx.save();
    ctx.fillStyle = "#e5b822";
    ctx.beginPath();
    ctx.roundRect(b.x + 5, b.y + 6, 22, 16, 3);
    ctx.fill();
    ctx.fillStyle = "#0b1014";
    ctx.font = '800 10px "Titillium Web", "Segoe UI", sans-serif';
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";
    ctx.fillText(`Q${qNum}`, b.x + 16, b.y + 14.5);
    ctx.restore();
  }
}

function getInteractiveRects() {
  const tab = tabs[activeTabIdx];
  const rects = [];
  for (const comp of tab.componentDefinition.componentsData) {
    if (!checkVisible(comp)) continue;
    const ctype = comp.componentData.type;
    if (ctype === "Image" || ctype === "Label") continue;
    const pIdx = resolveParamIndex(comp, null);
    if (pIdx !== null) {
      rects.push({ comp, pIdx, bounds: parseBounds(comp.bounds.bounds) });
    }
  }
  return rects;
}

function render() {
  const tab = tabs[activeTabIdx];
  const bg = argbToCss(tab.componentDefinition.backgroundData.unfocussed.colour);
  ctx.fillStyle = bg;
  ctx.fillRect(0, 0, 1280, 628);

  const bgImg = tab.componentDefinition.backgroundData.unfocussed.image;
  if (bgImg && imgs[bgImg]) {
    ctx.drawImage(imgs[bgImg], 0, 0, 1280, 628);
  }

  for (const comp of tab.componentDefinition.componentsData) {
    renderComponent(comp, 0, 0, null);
  }

  drawQLinkHardwareBadges(tab);

  const qRects = tab.qlinkBoundsData || [];
  if (qRects.length > 0) {
    const gIdx = Math.min(qRects.length - 1, Math.max(0, activeQlinkGroup));
    const qb = parseBounds(qRects[gIdx]);
    ctx.save();
    ctx.strokeStyle = "rgba(0, 229, 200, 0.50)";
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.roundRect(qb.x, qb.y, qb.w, qb.h, 8);
    ctx.stroke();
    ctx.restore();
  }

  const patIdx = getParamChoiceIndex(12);
  const patName = PARAMS_INFO.params[12].choices[patIdx] || "";
  if (selectedParamIdx >= 0) {
    const p = PARAMS_INFO.params[selectedParamIdx];
    statusLeft.textContent = `Selected: ${p.name} (Param ${p.index}) = ${formatParamValue(p.index)}  ·  Phrase: ${patIdx + 1}/48 "${patName}"`;
  } else {
    statusLeft.textContent = `Tab: ${tab.tabName}  ·  Q-Link Bank ${activeQlinkGroup + 1}/${Math.max(1, qRects.length)}  ·  Phrase: ${patIdx + 1}/48 "${patName}"`;
  }
  statusRight.textContent = `5 keys (${tabs.length} pages) · ${PARAMS_INFO.numPrograms || 96} presets · ${PARAMS_INFO.params.length} parameters`;
}

// Mouse & Wheel Interaction
let dragState = null;

function canvasCoords(evt) {
  const r = canvas.getBoundingClientRect();
  return {
    x: (evt.clientX - r.left) * (1280 / r.width),
    y: (evt.clientY - r.top) * (628 / r.height)
  };
}

canvas.addEventListener("mousedown", evt => {
  const pt = canvasCoords(evt);
  const tab = tabs[activeTabIdx];
  const qRects = tab.qlinkBoundsData || [];
  qRects.forEach((qs, idx) => {
    const qb = parseBounds(qs);
    if (pt.x >= qb.x && pt.x <= qb.x + qb.w && pt.y >= qb.y && pt.y <= qb.y + qb.h) {
      activeQlinkGroup = idx;
    }
  });

  const rects = getInteractiveRects();
  for (let i = rects.length - 1; i >= 0; i--) {
    const item = rects[i];
    const b = item.bounds;
    if (pt.x >= b.x && pt.x <= b.x + b.w && pt.y >= b.y && pt.y <= b.y + b.h) {
      selectedParamIdx = item.pIdx;
      const type = item.comp.componentData.type;
      const d = item.comp.componentData.data || {};

      if (type === "Button") {
        const nGrp = d.numButtonsInGroup || 1;
        if (nGrp === 1) {
          paramValues[item.pIdx] = paramValues[item.pIdx] >= 0.5 ? 0.0 : 1.0;
        } else {
          const bid = d.buttonId ?? 0;
          paramValues[item.pIdx] = bid / (nGrp - 1);
        }
        render();
        return;
      }

      if (type === "toggle") {
        paramValues[item.pIdx] = paramValues[item.pIdx] >= 0.5 ? 0.0 : 1.0;
        render();
        return;
      }

      if (type.startsWith("radio") || type.startsWith("seg")) {
        const def = localDefs[type];
        if (def) {
          for (const sub of def.componentsData) {
            if (sub.componentData.type === "Button") {
              const sb = parseBounds(sub.bounds.bounds);
              if (pt.x >= b.x + sb.x && pt.x <= b.x + sb.x + sb.w && pt.y >= b.y + sb.y - 6 && pt.y <= b.y + sb.y + sb.h + 22) {
                const nGrp = sub.componentData.data.numButtonsInGroup || 4;
                const bid = sub.componentData.data.buttonId ?? 0;
                paramValues[item.pIdx] = bid / Math.max(1, nGrp - 1);
                render();
                return;
              }
            }
          }
        }
        render();
        return;
      }

      dragState = {
        pIdx: item.pIdx,
        startY: pt.y,
        startX: pt.x,
        startVal: paramValues[item.pIdx],
        isFader: type.startsWith("fader")
      };
      render();
      return;
    }
  }
  render();
});

window.addEventListener("mousemove", evt => {
  if (!dragState) return;
  const pt = canvasCoords(evt);
  const delta = dragState.isFader ? (pt.x - dragState.startX) / 180 : (dragState.startY - pt.y) / 150;
  paramValues[dragState.pIdx] = Math.min(1, Math.max(0, dragState.startVal + delta));
  render();
});

window.addEventListener("mouseup", () => { dragState = null; });

canvas.addEventListener("wheel", evt => {
  if (selectedParamIdx < 0) return;
  evt.preventDefault();
  const p = PARAMS_INFO.params[selectedParamIdx];
  if (p.choices && p.choices.length > 1) {
    const dir = evt.deltaY < 0 ? 1 : -1;
    const cur = getParamChoiceIndex(selectedParamIdx);
    const next = Math.min(p.choices.length - 1, Math.max(0, cur + dir));
    paramValues[selectedParamIdx] = next / (p.choices.length - 1);
  } else {
    const step = evt.shiftKey ? 0.005 : 0.02;
    const dir = evt.deltaY < 0 ? 1 : -1;
    paramValues[selectedParamIdx] = Math.min(1, Math.max(0, paramValues[selectedParamIdx] + dir * step));
  }
  render();
}, { passive: false });

const atSlider = document.getElementById("atSlider");
let simAftertouch = 0.0;
atSlider.oninput = () => {
  simAftertouch = parseFloat(atSlider.value) / 100.0;
  render();
};

btnAnim.onclick = () => {
  animateScope = !animateScope;
  btnAnim.textContent = animateScope ? "Scope: Live" : "Scope: Static";
  btnAnim.classList.toggle("active-toggle", animateScope);
  if (!animateScope) {
    paramValues[30] = 0.55;
    paramValues[31] = paramValues[1];
    if (paramValues.length > 32) paramValues[32] = 0.0;
    render();
  }
};

btnBadges.onclick = () => {
  showQBadges = !showQBadges;
  btnBadges.classList.toggle("active-toggle", showQBadges);
  render();
};

document.getElementById("btnReset").onclick = () => {
  presetSelect.value = "0";
  atSlider.value = "0";
  simAftertouch = 0.0;
  PARAMS_INFO.params.forEach((p, i) => { paramValues[i] = p.default; });
  render();
};

document.getElementById("btnSavePng").onclick = () => {
  const a = document.createElement("a");
  const slug = tabs[activeTabIdx].tabName.toLowerCase().replace(/[^a-z0-9]+/g, "-");
  a.download = `didje-${slug}.png`;
  a.href = canvas.toDataURL("image/png");
  a.click();
};

// 30 Hz live simulation of Viz Breath (Param 30), Viz Vowel (Param 31) & 16-Step Viz Step (Param 32)
let lastAnimTime = 0;
function tickVisualizer(ts) {
  if (animateScope && ts - lastAnimTime >= 33) {
    lastAnimTime = ts;
    const bpm = 124.0;
    const rateIdx = getParamChoiceIndex(3);
    const stepBeats = WOBBLE_BEATS[rateIdx] || 0.5;
    const patIdx = getParamChoiceIndex(12);
    const accArr = PHRASE_ACCENTS[patIdx] || [10];
    const vowArr = PHRASE_VOWELS[patIdx] || [10];
    const pocket = (paramValues[13] - 0.5);
    const beatsNow = (ts * 0.001) * (bpm / 60.0);
    let cursor = ((beatsNow / stepBeats) - pocket) % accArr.length;
    if (cursor < 0) cursor += accArr.length;
    const sIdx = Math.floor(cursor) % accArr.length;
    const sPhase = cursor - Math.floor(cursor);
    const snap = paramValues[15];
    const atk = 0.20 - 0.14 * snap;
    const shape = sPhase < atk
      ? Math.pow(sPhase / atk, 2) * (3 - 2 * (sPhase / atk))
      : Math.pow((1 - sPhase) / (1 - atk), 2);
    const effWobble = Math.min(1, paramValues[4] + 0.30 * simAftertouch);
    const wobbleEnv = shape * (accArr[sIdx] * 0.1);
    const breathViz = Math.min(1, Math.max(0, 0.42 + 0.15 * Math.min(1, paramValues[2] + 0.45 * simAftertouch) + 0.48 * effWobble * wobbleEnv));
    const vowelViz = Math.min(1, Math.max(0, paramValues[1] + 0.22 * simAftertouch + effWobble * 0.65 * wobbleEnv * (0.35 + 0.65 * vowArr[sIdx] * 0.1)));
    const slot16 = 1 + Math.min(15, Math.max(0, Math.floor((cursor / accArr.length) * 16.0)));
    paramValues[30] = breathViz;
    paramValues[31] = vowelViz;
    if (paramValues.length > 32) paramValues[32] = slot16 / 16.0;
    if (activeTabIdx === 1 || activeTabIdx === 3 || activeTabIdx >= 4) {
      render();
    }
  }
  requestAnimationFrame(tickVisualizer);
}

if (imgKeys.length === 0) {
  render();
  requestAnimationFrame(tickVisualizer);
} else {
  for (const k of imgKeys) {
    const im = new Image();
    im.onload = () => {
      loadedCount++;
      if (loadedCount === imgKeys.length) {
        render();
        requestAnimationFrame(tickVisualizer);
      }
    };
    im.src = IMAGES_B64[k];
    imgs[k] = im;
  }
}
</script>
</body>
</html>
"""


def main():
    ap = argparse.ArgumentParser(description="Generate and open an interactive HTML5 preview of Didje's MPC UI.")
    ap.add_argument("--out", default=DEFAULT_OUT, help="Output HTML file path")
    ap.add_argument("--no-open", action="store_true", help="Do not open the browser automatically")
    args = ap.parse_args()

    for required in (TUI_PATH, QLINKS_PATH, PARAMS_PATH):
        if not os.path.isfile(required):
            print(f"ERROR: Missing required build artifact: {required}", file=sys.stderr)
            print("Run: python tools/build.py plugins/Didje", file=sys.stderr)
            return 1

    tui = load_json(TUI_PATH)
    qlinks = load_json(QLINKS_PATH)
    params = load_json(PARAMS_PATH)
    presets = extract_presets_from_native_binary(params.get("numPrograms", 96), len(params.get("params", [])))
    images = encode_pngs(SKIN_DIR)

    html = (
        HTML_TEMPLATE
        .replace("__TUI_JSON__", json.dumps(tui))
        .replace("__QLINKS_JSON__", json.dumps(qlinks))
        .replace("__PARAMS_JSON__", json.dumps(params))
        .replace("__PRESETS_JSON__", json.dumps(presets))
        .replace("__IMAGES_JSON__", json.dumps(images))
    )

    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as f:
        f.write(html)

    print(f"Wrote interactive UI preview: {args.out} ({os.path.getsize(args.out) // 1024} KB)")
    if not args.no_open:
        webbrowser.open("file://" + os.path.abspath(args.out).replace("\\", "/"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
