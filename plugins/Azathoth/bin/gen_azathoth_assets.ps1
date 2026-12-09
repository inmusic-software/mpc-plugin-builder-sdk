# gen_azathoth_assets.ps1
# Generates all high-contrast mastering hardware console graphics for PhilippeBack Azathoth:
#   - 3x 1280x628 console backdrops (bg_master.jpg, bg_sculpt.jpg, bg_utility.jpg)
#   - 4x 216x216 x 25-frame animated mastering dials (az_macro_0..3.png, frame 12 = exact 100% detent)
#   - 4x 25-frame live telemetry filmstrips (mtr_autogain.png, mtr_corr.png, mtr_gr.png, mtr_clip.png)
#   - 12x pairs of high-contrast backlit direct-tap radio/toggle buttons (baked PNG labels)
# Pure .NET System.Drawing — zero external dependencies, runs inside sandbox.

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$Root   = Split-Path -Parent $PSScriptRoot
$OutDir = Join-Path $Root "assets"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$PI = [Math]::PI

# High-Contrast Obsidian & Bone Mastering Palette (anti-smudge under studio lights!)
$C_BG_DEEP   = [System.Drawing.Color]::FromArgb(255, 16,  18,  23)
$C_BG_PANEL  = [System.Drawing.Color]::FromArgb(255, 24,  27,  34)
$C_BG_WELL   = [System.Drawing.Color]::FromArgb(255, 12,  14,  18)
$C_STEEL_HI  = [System.Drawing.Color]::FromArgb(255, 68,  74,  88)
$C_STEEL_MID = [System.Drawing.Color]::FromArgb(255, 44,  49,  60)
$C_STEEL_LO  = [System.Drawing.Color]::FromArgb(255, 29,  33,  41)
$C_BONE      = [System.Drawing.Color]::FromArgb(255, 244, 241, 234)
$C_SILVER    = [System.Drawing.Color]::FromArgb(255, 198, 204, 214)
$C_MUTED     = [System.Drawing.Color]::FromArgb(255, 132, 140, 154)
$C_AMBER     = [System.Drawing.Color]::FromArgb(255, 255, 154, 31)
$C_AMBER_HI  = [System.Drawing.Color]::FromArgb(255, 255, 202, 92)
$C_ORANGE    = [System.Drawing.Color]::FromArgb(255, 255, 102, 24)
$C_CYAN      = [System.Drawing.Color]::FromArgb(255, 40,  215, 240)
$C_CYAN_HI   = [System.Drawing.Color]::FromArgb(255, 138, 240, 255)
$C_GREEN     = [System.Drawing.Color]::FromArgb(255, 44,  230, 122)
$C_GREEN_DIM = [System.Drawing.Color]::FromArgb(255, 26,  112, 64)
$C_RED       = [System.Drawing.Color]::FromArgb(255, 255, 52,  72)
$C_RED_HI    = [System.Drawing.Color]::FromArgb(255, 255, 122, 136)
$C_LED_OFF   = [System.Drawing.Color]::FromArgb(255, 32,  36,  44)

function New-RoundedRect([float]$rx, [float]$ry, [float]$rw, [float]$rh, [float]$rad) {
    $gp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $rad * 2.0
    if ($d -gt $rw) { $d = $rw }
    if ($d -gt $rh) { $d = $rh }
    $gp.AddArc($rx, $ry, $d, $d, 180, 90)
    $gp.AddArc($rx + $rw - $d, $ry, $d, $d, 270, 90)
    $gp.AddArc($rx + $rw - $d, $ry + $rh - $d, $d, $d, 0, 90)
    $gp.AddArc($rx, $ry + $rh - $d, $d, $d, 90, 90)
    $gp.CloseFigure()
    return $gp
}

function Save-Jpeg([System.Drawing.Bitmap]$bmp, [string]$path, [int]$quality = 94) {
    $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() |
             Where-Object { $_.MimeType -eq "image/jpeg" } | Select-Object -First 1
    $ep = New-Object System.Drawing.Imaging.EncoderParameters(1)
    $ep.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter(
        [System.Drawing.Imaging.Encoder]::Quality, [long]$quality)
    $bmp.Save($path, $codec, $ep)
    $ep.Dispose()
}

function Draw-BrushedBase([System.Drawing.Graphics]$g, [int]$w, [int]$h) {
    $bgGrad = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
        (New-Object System.Drawing.PointF(0, 0)),
        (New-Object System.Drawing.PointF(0, $h)),
        [System.Drawing.Color]::FromArgb(255, 22, 25, 32),
        [System.Drawing.Color]::FromArgb(255, 13, 15, 20))
    $g.FillRectangle($bgGrad, 0, 0, $w, $h)
    $bgGrad.Dispose()

    # Subtle brushed anodized metal micro-grain
    $pGrain1 = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(14, 255, 255, 255), 1.0)
    $pGrain2 = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(18, 0, 0, 0), 1.0)
    for ($gy = 0; $gy -lt $h; $gy += 3) {
        $g.DrawLine($pGrain1, 0, $gy, $w, $gy)
        $g.DrawLine($pGrain2, 0, $gy + 1, $w, $gy + 1)
    }
    $pGrain1.Dispose()
    $pGrain2.Dispose()
}

function Draw-HexBolt([System.Drawing.Graphics]$g, [float]$bx, [float]$by, [float]$r) {
    $bRim = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 58, 64, 76))
    $bIn  = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 24, 27, 34))
    $pRim = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(180, 120, 128, 144), 1.2)
    $g.FillEllipse($bRim, [float]($bx - $r), [float]($by - $r), [float]($r * 2), [float]($r * 2))
    $g.DrawEllipse($pRim, [float]($bx - $r), [float]($by - $r), [float]($r * 2), [float]($r * 2))
    $ir = $r * 0.52
    $g.FillEllipse($bIn, [float]($bx - $ir), [float]($by - $ir), [float]($ir * 2), [float]($ir * 2))
    $bRim.Dispose(); $bIn.Dispose(); $pRim.Dispose()
}

function Draw-CenterText([System.Drawing.Graphics]$g, [string]$txt, [System.Drawing.Font]$font, [System.Drawing.Color]$col, [float]$tx, [float]$ty, [float]$tw, [float]$th) {
    $sf = New-Object System.Drawing.StringFormat
    $sf.Alignment = [System.Drawing.StringAlignment]::Center
    $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $br = New-Object System.Drawing.SolidBrush($col)
    $rect = New-Object System.Drawing.RectangleF($tx, $ty, $tw, $th)
    $g.DrawString($txt, $font, $br, $rect, $sf)
    $br.Dispose(); $sf.Dispose()
}

# ===========================================================================
# 1. BACKLIT HARDWARE RADIO & TOGGLE BUTTONS (Baked PNG text, zero sibling Labels!)
# ===========================================================================
function Render-HardwareButton([string]$nameBase, [string]$label, [int]$bw, [int]$bh, [System.Drawing.Color]$onCol, [float]$fontSize = 13.0) {
    foreach ($isOn in @($true, $false)) {
        $bmp = New-Object System.Drawing.Bitmap($bw, $bh, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        $g.Clear([System.Drawing.Color]::Transparent)

        $outer = New-RoundedRect 1 1 ($bw - 2) ($bh - 2) 7
        $inner = New-RoundedRect 3 3 ($bw - 6) ($bh - 6) 5

        if ($isOn) {
            # Bright unmistakable backlit hardware keycap
            $cTop = [System.Drawing.Color]::FromArgb(255,
                [Math]::Min(255, $onCol.R + 28),
                [Math]::Min(255, $onCol.G + 28),
                [Math]::Min(255, $onCol.B + 28))
            $cBot = [System.Drawing.Color]::FromArgb(255,
                [int][Math]::Floor($onCol.R * 0.72),
                [int][Math]::Floor($onCol.G * 0.72),
                [int][Math]::Floor($onCol.B * 0.72))
            $grad = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
                (New-Object System.Drawing.PointF(0, 2)),
                (New-Object System.Drawing.PointF(0, ($bh - 2))),
                $cTop, $cBot)
            $g.FillPath($grad, $inner)
            $grad.Dispose()

            $pGlow = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(245, 255, 255, 255), 2.0)
            $g.DrawPath($pGlow, $outer)
            $pGlow.Dispose()

            # Top highlight bar
            $bHi = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(95, 255, 255, 255))
            $g.FillRectangle($bHi, 8, 5, $bw - 16, 4)
            $bHi.Dispose()

            # High-contrast text (dark obsidian on bright amber/cyan/green; pure white on crimson)
            $luma = 0.299 * $onCol.R + 0.587 * $onCol.G + 0.114 * $onCol.B
            $txtCol = if ($luma -gt 135) { [System.Drawing.Color]::FromArgb(255, 12, 14, 18) } else { [System.Drawing.Color]::FromArgb(255, 255, 255, 255) }
        } else {
            # Crisp recessed dark steel unlit button (still highly readable bone-silver text!)
            $grad = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
                (New-Object System.Drawing.PointF(0, 2)),
                (New-Object System.Drawing.PointF(0, ($bh - 2))),
                [System.Drawing.Color]::FromArgb(255, 42, 47, 58),
                [System.Drawing.Color]::FromArgb(255, 26, 30, 38))
            $g.FillPath($grad, $inner)
            $grad.Dispose()

            $pOff = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(220, 86, 94, 112), 1.6)
            $g.DrawPath($pOff, $outer)
            $pOff.Dispose()

            # Subtle unlit accent pip at top
            $bPip = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(110, $onCol.R, $onCol.G, $onCol.B))
            $g.FillRectangle($bPip, [float](($bw - 24) * 0.5), 5, 24, 3)
            $bPip.Dispose()

            $txtCol = $C_BONE
        }

        $font = New-Object System.Drawing.Font("Segoe UI", $fontSize, [System.Drawing.FontStyle]::Bold)
        Draw-CenterText $g $label $font $txtCol 0 2 $bw ($bh - 2)
        $font.Dispose()
        $outer.Dispose(); $inner.Dispose()
        $g.Dispose()

        $suffix = if ($isOn) { "_on.png" } else { "_off.png" }
        $bmp.Save((Join-Path $OutDir ($nameBase + $suffix)), [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
    }
}

Write-Host "Rendering backlit hardware buttons..."
# Voicing (3 buttons: 106x46)
Render-HardwareButton "btn_voic_0" "MASTER" 106 46 $C_CYAN   13.0
Render-HardwareButton "btn_voic_1" "IRON"   106 46 $C_AMBER  13.0
Render-HardwareButton "btn_voic_2" "CLUB"   106 46 $C_GREEN  13.0

# Audition Matrix (5 buttons: 98x46)
Render-HardwareButton "btn_aud_0" "STEREO" 98 46 $C_CYAN   12.0
Render-HardwareButton "btn_aud_1" "MONO"   98 46 $C_AMBER  12.0
Render-HardwareButton "btn_aud_2" "MID"    98 46 $C_AMBER  12.0
Render-HardwareButton "btn_aud_3" "SIDE"   98 46 $C_CYAN   12.0
Render-HardwareButton "btn_aud_4" "DELTA"  98 46 $C_RED    12.0

# Auto-Gain Mode (3 buttons: 82x38) + Match Out Toggle (116x38)
Render-HardwareButton "btn_ag_0"  "OFF"       82  38 $C_SILVER 11.5
Render-HardwareButton "btn_ag_1"  "AUTO"      82  38 $C_GREEN  11.5
Render-HardwareButton "btn_ag_2"  "LOCK"      82  38 $C_AMBER  11.5
Render-HardwareButton "btn_match" "MATCH OUT" 116 38 $C_CYAN   11.0

# ===========================================================================
# 2. FOUR 25-FRAME LIVE TELEMETRY FILMSTRIPS
# ===========================================================================
Write-Host "Rendering live telemetry meter filmstrips..."

# 2A. Auto-Gain 7-LED Calibration Bar + Status LED + Red Clip Override (508 x 78 x 25 frames)
$AG_W = 508; $AG_H = 78; $AG_FRAMES = 25
$agBmp = New-Object System.Drawing.Bitmap($AG_W, ($AG_H * $AG_FRAMES), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($agBmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.Clear([System.Drawing.Color]::Transparent)

$agLabels = @("-12", "-6", "-3", "0 VU", "+3", "+6", "+12")
$fSmall = New-Object System.Drawing.Font("Segoe UI", 9.5, [System.Drawing.FontStyle]::Bold)
$fTiny  = New-Object System.Drawing.Font("Segoe UI", 8.5, [System.Drawing.FontStyle]::Bold)

for ($fr = 0; $fr -lt $AG_FRAMES; $fr++) {
    $oy = $fr * $AG_H

    # Recessed dark meter well
    $well = New-RoundedRect 2 ($oy + 2) ($AG_W - 4) ($AG_H - 4) 8
    $bWell = New-Object System.Drawing.SolidBrush($C_BG_WELL)
    $pWell = New-Object System.Drawing.Pen($C_STEEL_MID, 1.5)
    $g.FillPath($bWell, $well)
    $g.DrawPath($pWell, $well)
    $bWell.Dispose(); $pWell.Dispose(); $well.Dispose()

    # Decode frame state (0..24)
    $statusMode = "OFF"     # OFF | FROZEN | TRACK | LOCK
    $activeBucket = -1      # 0..6
    $isClip = $false
    if ($fr -eq 0) { $statusMode = "OFF" }
    elseif ($fr -eq 1) { $statusMode = "OFF"; $isClip = $true }
    elseif ($fr -ge 2 -and $fr -le 8)  { $statusMode = "FROZEN"; $activeBucket = $fr - 2 }
    elseif ($fr -ge 9 -and $fr -le 15) { $statusMode = "TRACK";  $activeBucket = $fr - 9 }
    elseif ($fr -eq 16) { $statusMode = "TRACK"; $activeBucket = 0; $isClip = $true }
    elseif ($fr -ge 17 -and $fr -le 23) { $statusMode = "LOCK";  $activeBucket = $fr - 17 }
    elseif ($fr -eq 24) { $statusMode = "LOCK";  $activeBucket = 0; $isClip = $true }

    # Status LED (left side, x=14..54)
    $stsCol = $C_LED_OFF
    $stsGlow = $false
    $stsText = "OFF"
    if ($statusMode -eq "FROZEN") { $stsCol = $C_GREEN_DIM; $stsText = "HOLD" }
    elseif ($statusMode -eq "TRACK") { $stsCol = $C_GREEN; $stsGlow = $true; $stsText = "AUTO" }
    elseif ($statusMode -eq "LOCK")  { $stsCol = $C_AMBER; $stsGlow = $true; $stsText = "LOCK" }

    if ($stsGlow) {
        $bH = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(75, $stsCol.R, $stsCol.G, $stsCol.B))
        $g.FillEllipse($bH, 16, ($oy + 12), 34, 34)
        $bH.Dispose()
    }
    $bSts = New-Object System.Drawing.SolidBrush($stsCol)
    $pSts = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(200, 160, 170, 184), 1.5)
    $g.FillEllipse($bSts, 22, ($oy + 18), 22, 22)
    $g.DrawEllipse($pSts, 22, ($oy + 18), 22, 22)
    $bSts.Dispose(); $pSts.Dispose()
    Draw-CenterText $g $stsText $fTiny $C_SILVER 8 ($oy + 50) 50 18

    # Vertical divider
    $pDiv = New-Object System.Drawing.Pen($C_STEEL_MID, 1.2)
    $g.DrawLine($pDiv, 64, ($oy + 10), 64, ($oy + $AG_H - 10))
    $pDiv.Dispose()

    # 7 Thick LED Segments: x = 76 + idx * 60, w = 54, h = 34
    for ($bi = 0; $bi -lt 7; $bi++) {
        $lx = 76 + $bi * 60
        $ly = $oy + 12
        $lw = 54
        $lh = 34
        $ledPath = New-RoundedRect $lx $ly $lw $lh 5

        $isLit = $false
        $ledCol = $C_LED_OFF
        if ($isClip -and $bi -eq 0) {
            $isLit = $true
            $ledCol = $C_RED
        } elseif ($activeBucket -ge 0) {
            if ($bi -eq 3 -and $activeBucket -eq 3) {
                $isLit = $true
                $ledCol = if ($statusMode -eq "FROZEN") { $C_GREEN_DIM } else { $C_GREEN }
            } elseif ($activeBucket -lt 3 -and $bi -ge $activeBucket -and $bi -le 2) {
                $isLit = $true
                $ledCol = if ($statusMode -eq "FROZEN") { [System.Drawing.Color]::FromArgb(255, 145, 92, 28) } else { $C_AMBER }
            } elseif ($activeBucket -gt 3 -and $bi -ge 4 -and $bi -le $activeBucket) {
                $isLit = $true
                $ledCol = if ($statusMode -eq "FROZEN") { [System.Drawing.Color]::FromArgb(255, 28, 118, 138) } else { $C_CYAN }
            } elseif ($bi -eq 3) {
                # Center 0 VU always shows subtle guide anchor when active
                $ledCol = [System.Drawing.Color]::FromArgb(255, 24, 58, 38)
            }
        }

        if ($isLit) {
            $bG = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(55, $ledCol.R, $ledCol.G, $ledCol.B))
            $gPath = New-RoundedRect ($lx - 2) ($ly - 2) ($lw + 4) ($lh + 4) 6
            $g.FillPath($bG, $gPath)
            $bG.Dispose(); $gPath.Dispose()
        }

        $bLed = New-Object System.Drawing.SolidBrush($ledCol)
        $g.FillPath($bLed, $ledPath)
        $bLed.Dispose()

        $pBorder = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(140, 110, 118, 134), 1.0)
        $g.DrawPath($pBorder, $ledPath)
        $pBorder.Dispose()
        $ledPath.Dispose()

        if ($isClip -and $bi -eq 0) {
            Draw-CenterText $g "CLIP" $fTiny $C_BONE $lx $ly $lw $lh
        }

        $lblCol = if ($bi -eq 3) { $C_GREEN } elseif ($isClip -and $bi -eq 0) { $C_RED_HI } else { $C_BONE }
        Draw-CenterText $g $agLabels[$bi] $fSmall $lblCol $lx ($oy + 50) $lw 20
    }
}
$g.Dispose()
$agBmp.Save((Join-Path $OutDir "mtr_autogain.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$agBmp.Dispose()

# 2B. Phase Correlation Bar (-1 .. 0 .. +1, 344 x 78 x 25 frames; frame 12 = neutral 0)
$CR_W = 344; $CR_H = 78; $CR_FRAMES = 25
$crBmp = New-Object System.Drawing.Bitmap($CR_W, ($CR_H * $CR_FRAMES), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($crBmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.Clear([System.Drawing.Color]::Transparent)

for ($fr = 0; $fr -lt $CR_FRAMES; $fr++) {
    $oy = $fr * $CR_H
    $well = New-RoundedRect 2 ($oy + 2) ($CR_W - 4) ($CR_H - 4) 8
    $bWell = New-Object System.Drawing.SolidBrush($C_BG_WELL)
    $pWell = New-Object System.Drawing.Pen($C_STEEL_MID, 1.5)
    $g.FillPath($bWell, $well); $g.DrawPath($pWell, $well)
    $bWell.Dispose(); $pWell.Dispose(); $well.Dispose()

    # 24 discrete vertical LED segments across x = 14..330 (seg w=11, gap=2 -> 24*13 = 312px)
    $corrNorm = ($fr - 12.0) / 12.0  # -1.0 .. +1.0
    $segs = 24
    $centerSeg = 12  # 0..11 negative, 12..23 positive
    for ($si = 0; $si -lt $segs; $si++) {
        $sx = 16 + $si * 13
        $sy = $oy + 12
        $sw = 10
        $sh = 34

        $lit = $false
        if ($fr -lt 12) {
            # Negative phase warning: fill from center leftwards to $fr
            if ($si -ge $fr -and $si -lt 12) { $lit = $true }
        } elseif ($fr -gt 12) {
            # Positive phase: fill from center rightwards to ($fr - 1)
            if ($si -ge 12 -and $si -lt $fr) { $lit = $true }
        }

        $scol = $C_LED_OFF
        if ($lit) {
            if ($si -lt 12) { $scol = $C_RED }
            elseif ($si -lt 16) { $scol = $C_AMBER }
            elseif ($si -lt 20) { $scol = $C_GREEN }
            else { $scol = $C_CYAN }
        } else {
            # Subtle zone tint even when unlit so scale reads effortlessly
            if ($si -lt 12) { $scol = [System.Drawing.Color]::FromArgb(255, 44, 24, 28) }
            else { $scol = [System.Drawing.Color]::FromArgb(255, 24, 36, 40) }
        }

        $br = New-Object System.Drawing.SolidBrush($scol)
        $g.FillRectangle($br, $sx, $sy, $sw, $sh)
        $br.Dispose()
    }

    # Bright bone-white center 0 marker line
    $pZero = New-Object System.Drawing.Pen($C_BONE, 2.0)
    $g.DrawLine($pZero, 171, ($oy + 8), 171, ($oy + 49))
    $pZero.Dispose()

    # Scale labels (-1, -.5, 0, +.5, +1)
    Draw-CenterText $g "-1"  $fSmall $C_RED_HI  8   ($oy + 50) 32 20
    Draw-CenterText $g "-.5" $fSmall $C_SILVER  76  ($oy + 50) 40 20
    Draw-CenterText $g "0"   $fSmall $C_BONE    151 ($oy + 50) 40 20
    Draw-CenterText $g "+.5" $fSmall $C_SILVER  226 ($oy + 50) 40 20
    Draw-CenterText $g "+1"  $fSmall $C_CYAN    302 ($oy + 50) 34 20
}
$g.Dispose()
$crBmp.Save((Join-Path $OutDir "mtr_corr.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$crBmp.Dispose()

# 2C. Side-Glue Gain Reduction Meter (0 .. 6 dB, 296 x 78 x 25 frames)
$GR_W = 296; $GR_H = 78; $GR_FRAMES = 25
$grBmp = New-Object System.Drawing.Bitmap($GR_W, ($GR_H * $GR_FRAMES), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($grBmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.Clear([System.Drawing.Color]::Transparent)

for ($fr = 0; $fr -lt $GR_FRAMES; $fr++) {
    $oy = $fr * $GR_H
    $well = New-RoundedRect 2 ($oy + 2) ($GR_W - 4) ($GR_H - 4) 8
    $bWell = New-Object System.Drawing.SolidBrush($C_BG_WELL)
    $pWell = New-Object System.Drawing.Pen($C_STEEL_MID, 1.5)
    $g.FillPath($bWell, $well); $g.DrawPath($pWell, $well)
    $bWell.Dispose(); $pWell.Dispose(); $well.Dispose()

    # 18 crisp LED segments across x = 14..284 (w=12, gap=3 -> 18*15 = 270px)
    $litCount = [int][Math]::Round(($fr / 24.0) * 18.0)
    for ($si = 0; $si -lt 18; $si++) {
        $sx = 14 + $si * 15
        $sy = $oy + 12
        $sw = 12
        $sh = 34
        $lit = ($si -lt $litCount)
        $scol = [System.Drawing.Color]::FromArgb(255, 34, 30, 26)
        if ($lit) {
            if ($si -lt 9)       { $scol = $C_AMBER }
            elseif ($si -lt 14)  { $scol = $C_ORANGE }
            else                 { $scol = $C_RED }
        }
        $br = New-Object System.Drawing.SolidBrush($scol)
        $g.FillRectangle($br, $sx, $sy, $sw, $sh)
        $br.Dispose()
    }

    # Crisp 0..6 dB ticks
    $grTicks = @("0", "1", "2", "3", "4", "5", "6 dB")
    for ($ti = 0; $ti -lt 7; $ti++) {
        $tx = 6 + [int][Math]::Round($ti * 43.0)
        $tw = if ($ti -eq 6) { 36 } else { 24 }
        $tc = if ($ti -ge 5) { $C_RED_HI } elseif ($ti -ge 3) { $C_AMBER } else { $C_BONE }
        Draw-CenterText $g $grTicks[$ti] $fSmall $tc $tx ($oy + 50) $tw 20
    }
}
$g.Dispose()
$grBmp.Save((Join-Path $OutDir "mtr_gr.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$grBmp.Dispose()

# 2D. Output Safety Clipper Peak / Clip LED Pill (0..6 dB, 162 x 38 x 25 frames)
#     Frame 0 = Safe (OUT OK), Frames 1..8 = Amber (0.25..2.0 dB), Frames 9..24 = Red (>2.0..6.0 dB)
$CL_W = 162; $CL_H = 38; $CL_FRAMES = 25
$clBmp = New-Object System.Drawing.Bitmap($CL_W, ($CL_H * $CL_FRAMES), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($clBmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.Clear([System.Drawing.Color]::Transparent)

$fClipLbl = New-Object System.Drawing.Font("Segoe UI", 10.0, [System.Drawing.FontStyle]::Bold)
$fClipDb  = New-Object System.Drawing.Font("Segoe UI", 9.5,  [System.Drawing.FontStyle]::Bold)

for ($fr = 0; $fr -lt $CL_FRAMES; $fr++) {
    $oy = $fr * $CL_H
    $clipDb = $fr * 0.25
    $isSafe  = ($fr -eq 0)
    $isAmber = ($fr -ge 1 -and $fr -le 8)
    $isRed   = ($fr -ge 9)

    $bgCol  = if ($isRed) { [System.Drawing.Color]::FromArgb(255, 64, 14, 22) } elseif ($isAmber) { [System.Drawing.Color]::FromArgb(255, 44, 30, 12) } else { $C_BG_WELL }
    $rimCol = if ($isRed) { $C_RED } elseif ($isAmber) { $C_AMBER } else { $C_STEEL_MID }
    $rimW   = if ($isSafe) { 1.4 } else { 1.9 }

    $pill = New-RoundedRect 1 ($oy + 1) ($CL_W - 2) ($CL_H - 2) 7
    $bPill = New-Object System.Drawing.SolidBrush($bgCol)
    $pPill = New-Object System.Drawing.Pen($rimCol, [float]$rimW)
    $g.FillPath($bPill, $pill)
    $g.DrawPath($pPill, $pill)
    $bPill.Dispose(); $pPill.Dispose(); $pill.Dispose()

    # Status LED dot on left (cx=19, cy=$oy+19)
    $ledCol = if ($isRed) { $C_RED } elseif ($isAmber) { $C_AMBER } else { [System.Drawing.Color]::FromArgb(255, 26, 72, 44) }
    if (-not $isSafe) {
        $bGlow = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(95, $ledCol.R, $ledCol.G, $ledCol.B))
        $g.FillEllipse($bGlow, 7, ($oy + 7), 24, 24)
        $bGlow.Dispose()
    }
    $bDot = New-Object System.Drawing.SolidBrush($ledCol)
    $pDot = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(210, 180, 190, 204), 1.2)
    $g.FillEllipse($bDot, 12, ($oy + 12), 14, 14)
    $g.DrawEllipse($pDot, 12, ($oy + 12), 14, 14)
    $bDot.Dispose(); $pDot.Dispose()

    # Label & dB readout
    $lblText = if ($isRed) { "CLIP!" } elseif ($isAmber) { "CLIP" } else { "OUT OK" }
    $lblCol  = if ($isRed) { [System.Drawing.Color]::FromArgb(255, 255, 255, 255) } elseif ($isAmber) { $C_AMBER_HI } else { $C_SILVER }
    $dbText  = if ($isSafe) { "0.0 dB" } else { ("-{0:0.0} dB" -f $clipDb) }
    $dbCol   = if ($isRed) { $C_RED_HI } elseif ($isAmber) { $C_BONE } else { $C_MUTED }

    Draw-CenterText $g $lblText $fClipLbl $lblCol 30 ($oy + 3) 64 24
    Draw-CenterText $g $dbText  $fClipDb  $dbCol  94 ($oy + 3) 62 24

    # Subtle bottom micro-bar showing clipper bite depth (0..6 dB)
    $barX = 34; $barY = $oy + 29; $barW = 118; $barH = 4
    $bTrack = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 28, 32, 40))
    $g.FillRectangle($bTrack, $barX, $barY, $barW, $barH)
    $bTrack.Dispose()
    if (-not $isSafe) {
        $fillW = [int][Math]::Max(6, [Math]::Round(($fr / 24.0) * $barW))
        $bFill = New-Object System.Drawing.SolidBrush($ledCol)
        $g.FillRectangle($bFill, $barX, $barY, $fillW, $barH)
        $bFill.Dispose()
    }
}
$fClipLbl.Dispose(); $fClipDb.Dispose()
$g.Dispose()
$clBmp.Save((Join-Path $OutDir "mtr_clip.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$clBmp.Dispose()

$fSmall.Dispose(); $fTiny.Dispose()

# ===========================================================================
# 3. FOUR 216x216 x 25-FRAME ANIMATED COSMIC MASTERING DIALS (Bank 0 Macros)
#    0: WEIGHT (bipolar 0..200%, amber-gold nuclear gravity core)
#    1: SPACE  (bipolar 0..200%, electric cyan non-Euclidean stereo halo)
#    2: IRON   (bipolar 0..200%, molten amber-orange Permalloy coil)
#    3: MIX    (unipolar 0..100%, bone-white & cyan mastering vernier)
# ===========================================================================
Write-Host "Rendering 4x 216x216 (25-frame) animated Azathoth mastering dials..."

$DSZ    = 216
$DHALF  = $DSZ * 0.5
$DFR    = 25   # 0..24 -> exact center detent at frame 12!

for ($mIdx = 0; $mIdx -lt 4; $mIdx++) {
    $bmp = New-Object System.Drawing.Bitmap($DSZ, ($DSZ * $DFR), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $g.Clear([System.Drawing.Color]::Transparent)

    $accent = switch ($mIdx) {
        0 { $C_AMBER }
        1 { $C_CYAN }
        2 { $C_ORANGE }
        3 { $C_BONE }
    }
    $accentHi = switch ($mIdx) {
        0 { $C_AMBER_HI }
        1 { $C_CYAN_HI }
        2 { $C_AMBER }
        3 { $C_CYAN }
    }
    $subTag = switch ($mIdx) {
        0 { "SUB CORE" }
        1 { "M/S HALO" }
        2 { "IRON + AIR" }
        3 { "DRY / WET" }
    }
    $isBipolar = ($mIdx -lt 3)
    $fTag = New-Object System.Drawing.Font("Segoe UI", 8.5, [System.Drawing.FontStyle]::Bold)

    for ($fr = 0; $fr -lt $DFR; $fr++) {
        $oy = $fr * $DSZ
        $dcx = $DHALF
        $dcy = $oy + $DHALF
        $norm = $fr / [double]($DFR - 1)          # 0.0 .. 1.0
        $bi   = ($norm - 0.5) * 2.0               # -1.0 .. +1.0 (0.0 at frame 12)

        # Outer machined anodized steel housing ring
        $outerR = 100.0
        $bRing = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
            (New-Object System.Drawing.PointF(8, ($oy + 8))),
            (New-Object System.Drawing.PointF(($DSZ - 8), ($oy + $DSZ - 8))),
            [System.Drawing.Color]::FromArgb(255, 76, 84, 100),
            [System.Drawing.Color]::FromArgb(255, 28, 32, 40))
        $g.FillEllipse($bRing, [float]($dcx - $outerR), [float]($dcy - $outerR), [float]($outerR * 2), [float]($outerR * 2))
        $bRing.Dispose()

        # Recessed obsidian dial face
        $faceR = 90.0
        $bFace = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 13, 15, 20))
        $g.FillEllipse($bFace, [float]($dcx - $faceR), [float]($dcy - $faceR), [float]($faceR * 2), [float]($faceR * 2))
        $bFace.Dispose()

        # Subtle tick ring (13 crisp mastering calibration ticks from 135 deg to 405 deg = 270 deg sweep)
        for ($tk = 0; $tk -le 12; $tk++) {
            $angDeg = 135.0 + ($tk / 12.0) * 270.0
            $angRad = $angDeg * $PI / 180.0
            $r1 = if (($tk % 6) -eq 0) { 80.0 } else { 83.0 }
            $r2 = 88.0
            $pTkCol = if ($isBipolar -and $tk -eq 6) { $C_BONE } else { $C_STEEL_HI }
            $tkWidth = if ($tk -eq 6) { 2.4 } else { 1.4 }
            $pTk = New-Object System.Drawing.Pen($pTkCol, [float]$tkWidth)
            $g.DrawLine($pTk,
                [float]($dcx + $r1 * [Math]::Cos($angRad)), [float]($dcy + $r1 * [Math]::Sin($angRad)),
                [float]($dcx + $r2 * [Math]::Cos($angRad)), [float]($dcy + $r2 * [Math]::Sin($angRad)))
            $pTk.Dispose()
        }

        # Outer illuminated value arc (radius 74 px, thick 9 px!)
        $arcR = 74.0
        $pTrack = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 36, 41, 52), 9.0)
        $pTrack.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pTrack.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawArc($pTrack, [float]($dcx - $arcR), [float]($dcy - $arcR), [float]($arcR * 2), [float]($arcR * 2), 135.0, 270.0)
        $pTrack.Dispose()

        # Illuminated active sweep
        $sweepStart = 135.0
        $sweepLen   = 0.0
        if ($isBipolar) {
            # Center detent at 270 deg (12 o'clock)
            $sweepStart = 270.0
            $sweepLen   = $bi * 135.0
        } else {
            $sweepStart = 135.0
            $sweepLen   = $norm * 270.0
        }

        if ([Math]::Abs($sweepLen) -gt 1.0) {
            # Soft luminous glow behind arc
            $pArcGlow = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(75, $accent.R, $accent.G, $accent.B), 16.0)
            $pArcGlow.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
            $pArcGlow.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
            $g.DrawArc($pArcGlow, [float]($dcx - $arcR), [float]($dcy - $arcR), [float]($arcR * 2), [float]($arcR * 2), [float]$sweepStart, [float]$sweepLen)
            $pArcGlow.Dispose()

            $pArc = New-Object System.Drawing.Pen($accent, 8.5)
            $pArc.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
            $pArc.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
            $g.DrawArc($pArc, [float]($dcx - $arcR), [float]($dcy - $arcR), [float]($arcR * 2), [float]($arcR * 2), [float]$sweepStart, [float]$sweepLen)
            $pArc.Dispose()
        } else {
            # Exact center detent pip on bipolar controls at 100%
            $bPip = New-Object System.Drawing.SolidBrush($accentHi)
            $g.FillEllipse($bPip, [float]($dcx - 4.5), [float]($dcy - $arcR - 4.5), 9.0, 9.0)
            $bPip.Dispose()
        }

        # Clipped inner animated icon viewport (radius 58 px) — prevents any graphic bleed!
        $innerR = 58.0
        $clipPath = New-Object System.Drawing.Drawing2D.GraphicsPath
        $clipPath.AddEllipse([float]($dcx - $innerR), [float]($dcy - $innerR), [float]($innerR * 2), [float]($innerR * 2))
        $gState = $g.Save()
        $g.SetClip($clipPath)

        # Dark cosmic interior cap
        $bCap = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
            (New-Object System.Drawing.PointF(($dcx - $innerR), ($dcy - $innerR))),
            (New-Object System.Drawing.PointF(($dcx + $innerR), ($dcy + $innerR))),
            [System.Drawing.Color]::FromArgb(255, 34, 38, 48),
            [System.Drawing.Color]::FromArgb(255, 16, 18, 24))
        $g.FillPath($bCap, $clipPath)
        $bCap.Dispose()

        if ($mIdx -eq 0) {
            # WEIGHT: Concentric gravitational nuclear core rings expanding with weight
            $coreScale = 0.55 + 0.45 * $norm
            for ($ri = 3; $ri -ge 1; $ri--) {
                $rr = (12.0 + $ri * 13.0) * $coreScale
                $alpha = [int](45 + (4 - $ri) * 45 * (0.4 + 0.6 * $norm))
                $pGr = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb($alpha, $C_AMBER.R, $C_AMBER.G, $C_AMBER.B), 2.4)
                $g.DrawEllipse($pGr, [float]($dcx - $rr), [float]($dcy - $rr), [float]($rr * 2), [float]($rr * 2))
                $pGr.Dispose()
            }
            $cR = 9.0 + 10.0 * $norm
            $bCore = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb([int](120 + 135 * $norm), $C_AMBER_HI.R, $C_AMBER_HI.G, $C_AMBER_HI.B))
            $g.FillEllipse($bCore, [float]($dcx - $cR), [float]($dcy - $cR), [float]($cR * 2), [float]($cR * 2))
            $bCore.Dispose()
        }
        elseif ($mIdx -eq 1) {
            # SPACE: Locked central mono spine + expanding elliptical stereo halo arcs!
            $haloW = 14.0 + 40.0 * $norm
            $haloH = 18.0 + 26.0 * $norm
            for ($hi = 0; $hi -lt 2; $hi++) {
                $hw = $haloW * (1.0 - $hi * 0.28)
                $hh = $haloH * (1.0 - $hi * 0.22)
                $al = [int](100 + 130 * $norm - $hi * 30)
                $pHalo = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb($al, $C_CYAN.R, $C_CYAN.G, $C_CYAN.B), 2.8)
                $g.DrawEllipse($pHalo, [float]($dcx - $hw), [float]($dcy - $hh), [float]($hw * 2), [float]($hh * 2))
                $pHalo.Dispose()
            }
            # Immovable dead-center vertical mono spine
            $pSpine = New-Object System.Drawing.Pen($C_BONE, 3.0)
            $g.DrawLine($pSpine, [float]$dcx, [float]($dcy - 34), [float]$dcx, [float]($dcy + 34))
            $pSpine.Dispose()
        }
        elseif ($mIdx -eq 2) {
            # IRON: Glowing Permalloy E-I transformer lamination windings + molten flux arcs!
            $glowAl = [int](55 + 195 * $norm)
            $bGlow = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb([int]($glowAl * 0.45), $C_ORANGE.R, $C_ORANGE.G, $C_ORANGE.B))
            $g.FillEllipse($bGlow, [float]($dcx - 38), [float]($dcy - 38), 76, 76)
            $bGlow.Dispose()

            $pCoil = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb($glowAl, $C_AMBER_HI.R, $C_AMBER_HI.G, $C_AMBER_HI.B), 3.0)
            for ($ci = -2; $ci -le 2; $ci++) {
                $cyOff = $dcy + $ci * 10.0
                $g.DrawLine($pCoil, [float]($dcx - 26), [float]$cyOff, [float]($dcx + 26), [float]$cyOff)
            }
            $pCoil.Dispose()
            # Outer transformer iron core frame
            $pCore = New-Object System.Drawing.Pen($C_SILVER, 2.2)
            $g.DrawRectangle($pCore, [float]($dcx - 32), [float]($dcy - 28), 64, 56)
            $pCore.Dispose()
        }
        else {
            # MIX: Clean parallel Dry/Wet split pie fill inside precision reticle
            $sweepMix = [float]($norm * 360.0)
            if ($sweepMix -gt 1.0) {
                $bPie = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(145, $C_CYAN.R, $C_CYAN.G, $C_CYAN.B))
                $g.FillPie($bPie, [float]($dcx - 34), [float]($dcy - 34), [float]68, [float]68, [float]-90.0, [float]$sweepMix)
                $bPie.Dispose()
            }
            $pRet = New-Object System.Drawing.Pen($C_BONE, 2.0)
            $g.DrawEllipse($pRet, [float]($dcx - 34), [float]($dcy - 34), 68, 68)
            $pRet.Dispose()
        }

        $g.Restore($gState)

        # Crisp beveled rim around inner cap
        $pRim = New-Object System.Drawing.Pen($C_STEEL_HI, 2.2)
        $g.DrawPath($pRim, $clipPath)
        $pRim.Dispose()
        $clipPath.Dispose()

        # High-visibility radial pointer needle (points straight to current angle!)
        $ptrDeg = 135.0 + $norm * 270.0
        $ptrRad = $ptrDeg * $PI / 180.0
        $px1 = $dcx + 24.0 * [Math]::Cos($ptrRad)
        $py1 = $dcy + 24.0 * [Math]::Sin($ptrRad)
        $px2 = $dcx + 62.0 * [Math]::Cos($ptrRad)
        $py2 = $dcy + 62.0 * [Math]::Sin($ptrRad)
        $pPtrShadow = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(180, 0, 0, 0), 7.0)
        $pPtrShadow.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pPtrShadow.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawLine($pPtrShadow, [float]$px1, [float]$py1, [float]$px2, [float]$py2)
        $pPtrShadow.Dispose()

        $pPtr = New-Object System.Drawing.Pen($C_BONE, 4.0)
        $pPtr.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pPtr.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawLine($pPtr, [float]$px1, [float]$py1, [float]$px2, [float]$py2)
        $pPtr.Dispose()

        # Subtle bottom sub-role tag in the open arc gap (between 135 deg and 45 deg at 6 o'clock)
        Draw-CenterText $g $subTag $fTag $C_SILVER 36 ($oy + $DSZ - 26) ($DSZ - 72) 18
    }

    $fTag.Dispose()
    $g.Dispose()
    $bmp.Save((Join-Path $OutDir ("az_macro_" + $mIdx + ".png")), [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
}

# ===========================================================================
# 4. THREE 1280x628 HIGH-CONTRAST CONSOLE BACKDROPS
# ===========================================================================
Write-Host "Rendering 1280x628 console backdrops (bg_master, bg_sculpt, bg_utility)..."

$W = 1280; $H = 628

# --- 4A. bg_master.jpg (Page 1: MASTER) ---
$bmp = New-Object System.Drawing.Bitmap($W, $H, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
Draw-BrushedBase $g $W $H

# Subtle rack side ears & bolts
$bEar = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 28, 32, 40))
$g.FillRectangle($bEar, 0, 0, 14, $H)
$g.FillRectangle($bEar, ($W - 14), 0, 14, $H)
$bEar.Dispose()
$pEarLine = New-Object System.Drawing.Pen($C_STEEL_HI, 1.5)
$g.DrawLine($pEarLine, 14, 0, 14, $H)
$g.DrawLine($pEarLine, ($W - 14), 0, ($W - 14), $H)
$pEarLine.Dispose()

# Helper to draw framed mastering sub-panel
function Draw-ModuleFrame([System.Drawing.Graphics]$gr, [float]$fx, [float]$fy, [float]$fw, [float]$fh, [System.Drawing.Color]$topBarCol) {
    $p = New-RoundedRect $fx $fy $fw $fh 10
    $b = New-Object System.Drawing.SolidBrush($C_BG_PANEL)
    $pen = New-Object System.Drawing.Pen($C_STEEL_HI, 1.6)
    $gr.FillPath($b, $p)
    $gr.DrawPath($pen, $p)
    $b.Dispose(); $pen.Dispose(); $p.Dispose()

    $bBar = New-Object System.Drawing.SolidBrush($topBarCol)
    $gr.FillRectangle($bBar, [float]($fx + 14), [float]($fy + 1), [float]($fw - 28), 3)
    $bBar.Dispose()
}

# Top Zone A frames (y=10..96)
Draw-ModuleFrame $g 24  10 320 86 $C_AMBER
Draw-ModuleFrame $g 356 10 348 86 $C_AMBER
Draw-ModuleFrame $g 716 10 540 86 $C_CYAN

# Left Identity Emblem & High-Contrast Typography (x=24..344, y=10..96)
# Cosmic nuclear core glyph on left of title (cx=56, cy=53)
$pOrb1 = New-Object System.Drawing.Pen($C_CYAN, 1.8)
$pOrb2 = New-Object System.Drawing.Pen($C_AMBER, 2.0)
$g.DrawEllipse($pOrb1, 36, 39, 40, 28)
$g.DrawEllipse($pOrb2, 43, 33, 26, 40)
$bDot = New-Object System.Drawing.SolidBrush($C_BONE)
$g.FillEllipse($bDot, 51, 48, 10, 10)
$pOrb1.Dispose(); $pOrb2.Dispose(); $bDot.Dispose()

$fBrand = New-Object System.Drawing.Font("Segoe UI", 23.0, [System.Drawing.FontStyle]::Bold)
$fSub   = New-Object System.Drawing.Font("Segoe UI", 9.5,  [System.Drawing.FontStyle]::Bold)
$fStamp = New-Object System.Drawing.Font("Segoe UI", 8.5,  [System.Drawing.FontStyle]::Regular)
$bBone  = New-Object System.Drawing.SolidBrush($C_BONE)
$bCyan  = New-Object System.Drawing.SolidBrush($C_CYAN)
$bSilv  = New-Object System.Drawing.SolidBrush($C_SILVER)
$g.DrawString("AZATHOTH", $fBrand, $bBone, 86, 17)
$g.DrawString("EQP · IRON · M/S MASTER", $fSub, $bCyan, 89, 55)
$g.DrawString("PHILIPPE BACK // v1.1", $fStamp, $bSilv, 89, 73)
$fBrand.Dispose(); $fSub.Dispose(); $fStamp.Dispose(); $bBone.Dispose(); $bCyan.Dispose(); $bSilv.Dispose()

# Header Legends for Voicing & Audition Matrix
$fHdr = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Bold)
Draw-CenterText $g "VOICING CIRCUIT" $fHdr $C_BONE 356 14 348 22
Draw-CenterText $g "AUDITION MATRIX" $fHdr $C_BONE 716 14 540 22

# Zone B — 3 Telemetry Bays (y=106..254)
Draw-ModuleFrame $g 24  106 528 148 $C_GREEN
Draw-ModuleFrame $g 564 106 364 148 $C_CYAN
Draw-ModuleFrame $g 940 106 316 148 $C_AMBER

$fBay = New-Object System.Drawing.Font("Segoe UI", 11.0, [System.Drawing.FontStyle]::Bold)
$fBaySub = New-Object System.Drawing.Font("Segoe UI", 9.0, [System.Drawing.FontStyle]::Bold)
$bBone2 = New-Object System.Drawing.SolidBrush($C_BONE)
$bMut2  = New-Object System.Drawing.SolidBrush($C_SILVER)
$g.DrawString("AUTO-GAIN", $fBay, $bBone2, 36, 118)
$g.DrawString("-18 dBFS", $fBaySub, $bMut2, 38, 138)

$g.DrawString("PHASE CORRELATION", $fBay, $bBone2, 578, 122)
$g.DrawString("M/S LOCK", $fBaySub, $bMut2, 850, 125)

$g.DrawString("GLUE GR", $fBay, $bBone2, 952, 116)
$g.DrawString("BUS + SIDE", $fBaySub, $bMut2, 954, 136)
$fBay.Dispose(); $fBaySub.Dispose(); $bBone2.Dispose(); $bMut2.Dispose(); $fHdr.Dispose()

# Zone C — Bank 0 Macro Deck Recessed Well (y=266..610)
$deckPath = New-RoundedRect 20 266 1240 342 12
$bDeck = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 18, 20, 26))
$pDeck = New-Object System.Drawing.Pen($C_STEEL_MID, 1.5)
$g.FillPath($bDeck, $deckPath)
$g.DrawPath($pDeck, $deckPath)
$bDeck.Dispose(); $pDeck.Dispose(); $deckPath.Dispose()

# Individual subtle recessed wells for the 4 Macro Gauges (x=32, 342, 652, 962; y=278; w=286; h=318)
$macroXs = @(32, 342, 652, 962)
$macroAccents = @($C_AMBER, $C_CYAN, $C_ORANGE, $C_BONE)
for ($mi = 0; $mi -lt 4; $mi++) {
    $wp = New-RoundedRect $macroXs[$mi] 278 286 318 12
    $bw = New-Object System.Drawing.SolidBrush($C_BG_PANEL)
    $pw = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(140, $macroAccents[$mi].R, $macroAccents[$mi].G, $macroAccents[$mi].B), 1.4)
    $g.FillPath($bw, $wp)
    $g.DrawPath($pw, $wp)
    $bw.Dispose(); $pw.Dispose(); $wp.Dispose()
}

$g.Dispose()
Save-Jpeg $bmp (Join-Path $OutDir "bg_master.jpg") 94
$bmp.Dispose()

# --- 4B & 4C. bg_sculpt.jpg and bg_utility.jpg (High-Contrast 4x4 Inset Rack Console) ---
function Render-GridBackdrop([string]$filename, [string]$subtitle, [string[]]$rowTags, [int]$rowCount) {
    $b = New-Object System.Drawing.Bitmap($W, $H, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $gr = [System.Drawing.Graphics]::FromImage($b)
    $gr.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $gr.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    Draw-BrushedBase $gr $W $H

    # Left & Right machined side rails (x=0..46 and x=1234..1280) — strictly clear of Q-Link x=54..1226!
    $bRail = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 26, 30, 38))
    $gr.FillRectangle($bRail, 0, 0, 44, $H)
    $gr.FillRectangle($bRail, 1236, 0, 44, $H)
    $bRail.Dispose()
    $pRail = New-Object System.Drawing.Pen($C_STEEL_HI, 1.8)
    $gr.DrawLine($pRail, 44, 0, 44, $H)
    $gr.DrawLine($pRail, 1236, 0, 1236, $H)
    $pRail.Dispose()

    # Corner rack bolts
    foreach ($by in @(28, 600)) {
        Draw-HexBolt $gr 22 $by 8
        Draw-HexBolt $gr 1258 $by 8
    }

    # Crisp Top Header Strip (y=0..34 — strictly above Q-Link y=38!)
    $bTop = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 22, 25, 33))
    $gr.FillRectangle($bTop, 45, 0, 1190, 34)
    $bTop.Dispose()
    $pTop = New-Object System.Drawing.Pen($C_AMBER, 1.6)
    $gr.DrawLine($pTop, 45, 34, 1235, 34)
    $pTop.Dispose()

    $fTopA = New-Object System.Drawing.Font("Segoe UI", 12.5, [System.Drawing.FontStyle]::Bold)
    $fTopB = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Bold)
    $bBn = New-Object System.Drawing.SolidBrush($C_BONE)
    $bCy = New-Object System.Drawing.SolidBrush($C_CYAN)
    $bAm = New-Object System.Drawing.SolidBrush($C_AMBER)
    $gr.DrawString("AZATHOTH", $fTopA, $bBn, 62, 6)
    $gr.DrawString($subtitle, $fTopB, $bCy, 182, 8)
    $gr.DrawString("PHILIPPE BACK", $fTopB, $bAm, 1094, 8)
    $fTopA.Dispose(); $fTopB.Dispose(); $bBn.Dispose(); $bCy.Dispose(); $bAm.Dispose()

    # Subtle recessed slots & left-rail bank pills matching inset grid:
    # SLOT_X = [62, 356, 650, 944], SLOT_W = 274, SLOT_Y = [46, 192, 338, 484], SLOT_H = 107
    $slotXs = @(62, 356, 650, 944)
    $slotYs = @(46, 192, 338, 484)
    $rowCols = @($C_AMBER, $C_ORANGE, $C_CYAN, $C_GREEN)
    $fRow = New-Object System.Drawing.Font("Segoe UI", 9.0, [System.Drawing.FontStyle]::Bold)

    for ($ri = 0; $ri -lt $rowCount; $ri++) {
        $ry = $slotYs[$ri]
        $rc = $rowCols[$ri % $rowCols.Length]

        # Left-rail colored bank pill
        $bPill = New-Object System.Drawing.SolidBrush($rc)
        $gr.FillRectangle($bPill, 38, ($ry + 8), 4, 91)
        $bPill.Dispose()

        # Rotated vertical row bank tag inside left rail (x=2..36)
        $st = $gr.Save()
        $gr.TranslateTransform(20, ($ry + 54))
        $gr.RotateTransform(-90)
        Draw-CenterText $gr $rowTags[$ri] $fRow $C_BONE -50 -14 100 28
        $gr.Restore($st)

        # Recessed slot wells
        foreach ($sx in $slotXs) {
            $wp = New-RoundedRect $sx $ry 274 107 8
            $bw = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(230, 22, 25, 32))
            $pw = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(145, 68, 76, 92), 1.2)
            $gr.FillPath($bw, $wp)
            $gr.DrawPath($pw, $wp)
            $bw.Dispose(); $pw.Dispose(); $wp.Dispose()
        }
    }

    $fRow.Dispose()
    $gr.Dispose()
    Save-Jpeg $b (Join-Path $OutDir $filename) 94
    $b.Dispose()
}

Render-GridBackdrop "bg_sculpt.jpg"  "// SCULPT — PULTEC EQP-1A/MEQ-5 · PERMALLOY IRON · M/S ENHANCER" @("EQP LO", "EQP HI", "SPACE", "FINISH") 4
Render-GridBackdrop "bg_utility.jpg" "// UTILITY — INPUT CONDITIONING · BUS GLUE · STAGES · ROUTING"   @("INPUT", "BUS", "STAGE", "ROUTE") 4

Write-Host "All Azathoth assets generated cleanly in $OutDir."
