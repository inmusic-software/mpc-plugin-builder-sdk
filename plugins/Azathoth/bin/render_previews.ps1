# render_previews.ps1
# Renders accurate 1280x628 composite visual previews of ALL 3 Azathoth MPC tabs
# (doc/master_preview.png, doc/sculpt_preview.png, doc/utility_preview.png)
# including live backlit buttons, meter filmstrip frames, macro dials, UI-kit knobs/faders/switches,
# AND subtle dashed Q-Link boundary overlays for full Intent-to-Look & alignment inspection.

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$Root     = Split-Path -Parent $PSScriptRoot
$SkinsDir = Join-Path $Root "skins"
$DocDir   = Join-Path $Root "doc"
New-Item -ItemType Directory -Force -Path $DocDir | Out-Null

$C_BONE  = [System.Drawing.Color]::FromArgb(255, 244, 241, 234)
$C_MUTED = [System.Drawing.Color]::FromArgb(255, 208, 213, 223)
$C_AMBER = [System.Drawing.Color]::FromArgb(255, 255, 182, 58)
$C_CYAN  = [System.Drawing.Color]::FromArgb(255, 40,  215, 240)

function Draw-StripFrame([System.Drawing.Graphics]$g, [string]$file, [int]$nFrames, [int]$frameIdx, [int]$dx, [int]$dy, [int]$dw, [int]$dh) {
    $img = [System.Drawing.Image]::FromFile((Join-Path $SkinsDir $file))
    $fh = [int][Math]::Floor($img.Height / $nFrames)
    $srcRect = New-Object System.Drawing.Rectangle(0, ($frameIdx * $fh), $img.Width, $fh)
    $dstRect = New-Object System.Drawing.Rectangle($dx, $dy, $dw, $dh)
    $g.DrawImage($img, $dstRect, $srcRect, [System.Drawing.GraphicsUnit]::Pixel)
    $img.Dispose()
}

function Draw-Img([System.Drawing.Graphics]$g, [string]$file, [int]$dx, [int]$dy, [int]$dw, [int]$dh) {
    $img = [System.Drawing.Image]::FromFile((Join-Path $SkinsDir $file))
    $g.DrawImage($img, (New-Object System.Drawing.Rectangle($dx, $dy, $dw, $dh)))
    $img.Dispose()
}

function Draw-Label([System.Drawing.Graphics]$g, [string]$txt, [float]$pt, [System.Drawing.Color]$col, [int]$x, [int]$y, [int]$w, [int]$h, [string]$align = "center") {
    $sf = New-Object System.Drawing.StringFormat
    $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    if ($align -eq "left") { $sf.Alignment = [System.Drawing.StringAlignment]::Near }
    elseif ($align -eq "right") { $sf.Alignment = [System.Drawing.StringAlignment]::Far }
    else { $sf.Alignment = [System.Drawing.StringAlignment]::Center }
    $font = New-Object System.Drawing.Font("Segoe UI", $pt, [System.Drawing.FontStyle]::Bold)
    $br = New-Object System.Drawing.SolidBrush($col)
    $g.DrawString($txt, $font, $br, (New-Object System.Drawing.RectangleF($x, $y, $w, $h)), $sf)
    $font.Dispose(); $br.Dispose(); $sf.Dispose()
}

function Draw-QLinkRect([System.Drawing.Graphics]$g, [int]$x, [int]$y, [int]$w, [int]$h) {
    $pen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(140, 255, 154, 31), 2.0)
    $pen.DashStyle = [System.Drawing.Drawing2D.DashStyle]::Dash
    $g.DrawRectangle($pen, $x, $y, $w, $h)
    $pen.Dispose()
}

# ===========================================================================
# 1. Page 1: MASTER preview (live realistic state: IRON voicing, AUTO + MATCH,
#    STEREO audition, 0 VU active, +0.75 correlation, 2.5 dB Side Glue GR)
# ===========================================================================
$bmp = New-Object System.Drawing.Bitmap(1280, 628, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit

Draw-Img $g "bg_master.jpg" 0 0 1280 628

# Voicing buttons (IRON selected!)
Draw-Img $g "btn_voic_0_off.png" 366 40 106 46
Draw-Img $g "btn_voic_1_on.png"  480 40 106 46
Draw-Img $g "btn_voic_2_off.png" 594 40 106 46

# Audition buttons (STEREO selected!)
Draw-Img $g "btn_aud_0_on.png"  726  40 98 46
Draw-Img $g "btn_aud_1_off.png" 831  40 98 46
Draw-Img $g "btn_aud_2_off.png" 936  40 98 46
Draw-Img $g "btn_aud_3_off.png" 1041 40 98 46
Draw-Img $g "btn_aud_4_off.png" 1146 40 98 46

# Auto-Gain buttons (AUTO + MATCH OUT active!)
Draw-Img $g "btn_ag_0_off.png" 154 116 82 38
Draw-Img $g "btn_ag_1_on.png"  242 116 82 38
Draw-Img $g "btn_ag_2_off.png" 330 116 82 38
Draw-Img $g "btn_match_on.png" 424 116 116 38

# 4 Live Telemetry Meters (active realistic frames!)
Draw-StripFrame $g "mtr_autogain.png" 25 12 34   164 508 78  # AUTO tracking @ 0 VU Green
Draw-StripFrame $g "mtr_corr.png"     25 21 574  164 344 78  # +0.75 correlation Cyan/Green
Draw-StripFrame $g "mtr_gr.png"       25 10 950  164 296 78  # 2.5 dB Bus/Side Glue GR Amber
Draw-StripFrame $g "mtr_clip.png"     25 4  1084 116 162 38  # -1.0 dB Output Clip Amber activity LED

# 4 Giant Animated Bank 0 Macros
$mXs    = @(32, 342, 652, 962)
$mNames = @("WEIGHT", "SPACE", "IRON", "MIX")
$mVals  = @("115%", "125%", "130%", "100%")
$mFrs   = @(14, 16, 17, 24)
$mCols  = @($C_AMBER, $C_CYAN, $C_AMBER, $C_CYAN)

for ($i = 0; $i -lt 4; $i++) {
    $sx = $mXs[$i]
    $sy = 278
    Draw-Label $g $mNames[$i] 18.0 $C_BONE $sx ($sy + 6) 286 34 "center"
    Draw-StripFrame $g ("az_macro_" + $i + ".png") 25 $mFrs[$i] ($sx + 35) ($sy + 46) 216 216
    Draw-Label $g $mVals[$i] 18.0 $mCols[$i] $sx ($sy + 270) 286 38 "center"
}

# Q-Link boundary preview (22 268 1236 338)
Draw-QLinkRect $g 22 268 1236 338

$g.Dispose()
$bmp.Save((Join-Path $DocDir "master_preview.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()

# ===========================================================================
# 2 & 3. SCULPT and UTILITY previews (with exact inset slot coords + Q-Link rects)
# ===========================================================================
function Render-GridPreview([string]$bgFile, [string]$outFile, [object[]]$slots, [int]$rows) {
    $b = New-Object System.Drawing.Bitmap(1280, 628, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $gr = [System.Drawing.Graphics]::FromImage($b)
    $gr.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $gr.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit

    Draw-Img $gr $bgFile 0 0 1280 628
    $xs = @(62, 356, 650, 944)
    $ys = @(46, 192, 338, 484)

    for ($idx = 0; $idx -lt $slots.Length; $idx++) {
        $row = [int][Math]::Floor($idx / 4)
        $col = $idx % 4
        $sx = $xs[$col]; $sy = $ys[$row]
        $s = $slots[$idx]
        $kind = $s[0]; $nm = $s[1]; $vl = $s[2]; $fr = $s[3]
        if ($kind -eq "knobUni") {
            Draw-StripFrame $gr "knob_uni.png" 127 $fr ($sx + 10) ($sy + 13) 80 80
            Draw-Label $gr $nm 14.0 $C_MUTED ($sx + 100) ($sy + 14) 166 36 "left"
            Draw-Label $gr $vl 17.0 $C_BONE  ($sx + 100) ($sy + 52) 166 42 "left"
        } elseif ($kind -eq "knobBi") {
            Draw-StripFrame $gr "knob_bi.png" 127 $fr ($sx + 10) ($sy + 13) 80 80
            Draw-Label $gr $nm 14.0 $C_MUTED ($sx + 100) ($sy + 14) 166 36 "left"
            Draw-Label $gr $vl 17.0 $C_BONE  ($sx + 100) ($sy + 52) 166 42 "left"
        } elseif ($kind -eq "faderUni") {
            Draw-Label $gr $nm 14.0 $C_MUTED ($sx + 13) ($sy + 8) 135 34 "left"
            Draw-Label $gr $vl 15.0 $C_BONE  ($sx + 148) ($sy + 8) 113 34 "right"
            Draw-StripFrame $gr "fader_h_uni.png" 127 $fr ($sx + 13) ($sy + 54) 248 36
        } elseif ($kind -eq "toggle") {
            Draw-Label $gr $nm 14.0 $C_MUTED ($sx + 14) ($sy + 12) 164 36 "left"
            Draw-Label $gr $vl 16.0 $C_BONE  ($sx + 14) ($sy + 52) 164 42 "left"
            $tImg = if ($fr -gt 0) { "toggle_on.png" } else { "toggle_off.png" }
            Draw-Img $gr $tImg ($sx + 182) ($sy + 20) 84 68
        }
    }

    for ($r = 0; $r -lt $rows; $r++) {
        Draw-QLinkRect $gr 54 ($ys[$r] - 8) 1172 123
    }

    $gr.Dispose()
    $b.Save((Join-Path $DocDir $outFile), [System.Drawing.Imaging.ImageFormat]::Png)
    $b.Dispose()
}

$sculptSlots = @(
    @("knobUni",  "Low Boost",   "+2.5 dB", 40),
    @("knobUni",  "Low Atten",   "1.5 dB",  24),
    @("knobUni",  "Low Freq",    "60 Hz",   84),
    @("knobBi",   "Mid Sculpt",  "-0.5 dB", 58),

    @("knobUni",  "High Boost",  "+1.5 dB", 24),
    @("knobUni",  "High Q",      "Medium",  63),
    @("knobUni",  "High Atten",  "0.5 dB",   8),
    @("knobUni",  "Iron Drive",  "35%",     44),

    @("knobUni",  "Mono-Maker",  "100 Hz",  68),
    @("knobUni",  "Sust Width",  "110%",    77),
    @("knobBi",   "Trans Width", "95%",     53),
    @("knobUni",  "Side Glue",   "2.5 dB",  53),

    @("knobUni",  "Dynamic Air", "+1.5 dB", 32),
    @("knobUni",  "Air Freq",    "10 kHz",  63),
    @("faderUni", "Mix",         "100%",   126),
    @("knobBi",   "Output Trim", "-0.3 dB", 75)
)
Render-GridPreview "bg_sculpt.jpg" "sculpt_preview.png" $sculptSlots 4

$utilitySlots = @(
    @("knobBi",   "L/R Balance", "Center",  63),
    @("knobUni",  "Phase Inv",   "Off",      0),
    @("knobUni",  "Sub HPF",     "25 Hz",   28),
    @("knobUni",  "High LPF",    "19.0 kHz",88),

    @("knobUni",  "Mid Freq",    "420 Hz",  36),
    @("knobUni",  "High Freq",   "10 kHz",  84),
    @("knobUni",  "Punch Glue",  "1.8 dB",  38),
    @("toggle",   "Safety Clip", "On",       1),

    @("toggle",   "EQP Active",  "On",       1),
    @("toggle",   "Enh Active",  "On",       1),
    @("knobUni",  "Auto-Gain",   "Lock",   126),
    @("toggle",   "Match Out",   "On",       1),

    @("knobUni",  "Voicing",     "Iron",    63),
    @("knobUni",  "Audition",    "Stereo",   0),
    @("knobBi",   "Output Trim", "-0.3 dB", 75),
    @("faderUni", "Mix",         "100%",   126)
)
Render-GridPreview "bg_utility.jpg" "utility_preview.png" $utilitySlots 4

Write-Host "Rendered master_preview.png, sculpt_preview.png, and utility_preview.png into $DocDir."
