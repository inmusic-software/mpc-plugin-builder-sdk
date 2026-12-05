# prep_alpha_backgrounds.ps1
# Composes the 4 generated 1975 Space: 1999 (Moonbase Alpha) background artworks
# into exact 1280x628 high-contrast MPC touchscreen console backdrops under plugins/Octaver/assets/.
# Pure .NET System.Drawing (built into Windows PowerShell 5.1).

param(
    [string]$BrainDir = "C:\Users\Philippe Back\.gemini\antigravity-cli\brain\f6e5a725-4a0b-4154-95d0-a1114ca91c08"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$W = 1280
$H = 628

$Root   = Split-Path -Parent $PSScriptRoot
$OutDir = Join-Path $Root "assets"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

function New-RoundedPath([float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $gp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2.0
    $gp.AddArc($x, $y, $d, $d, 180, 90)
    $gp.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $gp.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $gp.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $gp.CloseFigure()
    return $gp
}

function Save-Jpeg([System.Drawing.Bitmap]$bmp, [string]$path, [int]$quality = 92) {
    $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() |
             Where-Object { $_.MimeType -eq "image/jpeg" } | Select-Object -First 1
    $ep = New-Object System.Drawing.Imaging.EncoderParameters(1)
    $ep.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter(
        [System.Drawing.Imaging.Encoder]::Quality, [long]$quality)
    $bmp.Save($path, $codec, $ep)
    $ep.Dispose()
}

function Draw-CoverZoom([System.Drawing.Graphics]$g, [System.Drawing.Image]$src, [int]$dstW, [int]$dstH, [float]$zoom = 1.0, [float]$yBias = 0.5) {
    $srcAspect = [float]$src.Width / [float]$src.Height
    $dstAspect = [float]$dstW / [float]$dstH
    if ($srcAspect -gt $dstAspect) {
        $cropH = [float]$src.Height / $zoom
        $cropW = $cropH * $dstAspect
    } else {
        $cropW = [float]$src.Width / $zoom
        $cropH = $cropW / $dstAspect
    }
    $sx = ([float]$src.Width - $cropW) * 0.5
    $sy = ([float]$src.Height - $cropH) * $yBias
    $srcRect = New-Object System.Drawing.RectangleF($sx, $sy, $cropW, $cropH)
    $dstRect = New-Object System.Drawing.RectangleF(0, 0, $dstW, $dstH)
    $g.DrawImage($src, $dstRect, $srcRect, [System.Drawing.GraphicsUnit]::Pixel)
}

# Colors (1975 Space: 1999 Moonbase Alpha)
$cCream  = [System.Drawing.Color]::FromArgb(255, 238, 226, 200)
$cOrange = [System.Drawing.Color]::FromArgb(255, 255, 106, 26)
$cYellow = [System.Drawing.Color]::FromArgb(255, 245, 197, 43)
$cObsid  = [System.Drawing.Color]::FromArgb(255, 20,  21,  24)

# ---------------------------------------------------------------------------
# 1. bg_macros.jpg — Eagle Transporter viewport on top + wide clean obsidian bay
# ---------------------------------------------------------------------------
$srcMacrosPath = Join-Path $BrainDir "moonbase_alpha_ui_bg_1796498357153.jpg"
$srcMacros = [System.Drawing.Image]::FromFile($srcMacrosPath)
$bmp = New-Object System.Drawing.Bitmap($W, $H, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic

# Draw full image fitted cleanly (preserve top Eagle viewport + cream/orange side rails!)
$g.DrawImage($srcMacros, (New-Object System.Drawing.Rectangle(0, 0, $W, $H)))

# Widen and clean the recessed dark obsidian instrument bay so all 8 156x156 gauges fit comfortably
# Bay rect: x=98..1182 (w=1084), y=162..612 (h=450) — leaves Eagle viewport (y=0..158) 100% untouched!
$bayPath = New-RoundedPath 98 162 1084 450 20
$bayShadow = New-RoundedPath 94 158 1092 458 22
$bShadow = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(145, 10, 10, 12))
$g.FillPath($bShadow, $bayShadow)
$bBay = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(248, 19, 20, 23))
$g.FillPath($bBay, $bayPath)

# Crisp inner subtle retro grid & bezel highlight
$pBezel = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(190, 238, 226, 200), 2.0)
$g.DrawPath($pBezel, $bayPath)
$pOrangeAccent = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(170, 255, 106, 26), 1.5)
$g.DrawLine($pOrangeAccent, 124, 386, 1156, 386)

# Subtle dark mounting halo wells for the 8 gauges (centers: 250, 510, 770, 1030; rows y: 170..380 & 392..602)
$slotXs = @(132, 392, 652, 912)
$slotYs = @(170, 392)
$bWell = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(90, 10, 11, 14))
$pWell = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(42, 245, 197, 43), 1.0)
foreach ($sy in $slotYs) {
    foreach ($sx in $slotXs) {
        $wp = New-RoundedPath $sx $sy 236 208 14
        $g.FillPath($bWell, $wp)
        $g.DrawPath($pWell, $wp)
        $wp.Dispose()
    }
}

# Small 1970s status indicator pills along top of bay
$bOrg = New-Object System.Drawing.SolidBrush($cOrange)
$bYel = New-Object System.Drawing.SolidBrush($cYellow)
$bCrm = New-Object System.Drawing.SolidBrush($cCream)
$g.FillRectangle($bOrg, 118, 165, 36, 4)
$g.FillRectangle($bYel, 160, 165, 22, 4)
$g.FillRectangle($bYel, 1098, 165, 22, 4)
$g.FillRectangle($bOrg, 1126, 165, 36, 4)

# ---- Top-Left Header Placard: OCTAVER + Octave Pitch Scale (-2 -1 0 +1 +5) ----
# Sits cleanly inside the left molded cream header panel (x=14..232, y=16..140)
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$leftBay = New-RoundedPath 16 18 206 122 12
$bHeaderBay = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(248, 20, 21, 25))
$pHeaderRim = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(230, 44, 42, 38), 2.0)
$pHeaderIn  = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(140, 255, 106, 26), 1.2)
$g.FillPath($bHeaderBay, $leftBay)
$g.DrawPath($pHeaderRim, $leftBay)
$g.FillRectangle($bOrg, 26, 24, 186, 4)

$fTitle = New-Object System.Drawing.Font("Segoe UI", 17, [System.Drawing.FontStyle]::Bold)
$fSub   = New-Object System.Drawing.Font("Segoe UI", 8.5, [System.Drawing.FontStyle]::Bold)
$fScale = New-Object System.Drawing.Font("Segoe UI", 10.5, [System.Drawing.FontStyle]::Bold)
$sfC = New-Object System.Drawing.StringFormat
$sfC.Alignment = [System.Drawing.StringAlignment]::Center
$sfC.LineAlignment = [System.Drawing.StringAlignment]::Center

$g.DrawString("OCTAVER", $fTitle, $bCrm, (New-Object System.Drawing.RectangleF(20, 32, 198, 28)), $sfC)
$g.DrawString("5-ENGINE MULTI-MODE", $fSub, $bYel, (New-Object System.Drawing.RectangleF(20, 58, 198, 16)), $sfC)

# 5-pill octave pitch scale (-2, -1, 0, +1, +5)
$pitches = @("-2", "-1", "0", "+1", "+5")
$bPillBg = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 34, 36, 42))
$bPill0  = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 62, 58, 48))
$bDark   = New-Object System.Drawing.SolidBrush($cObsid)
for ($pi = 0; $pi -lt 5; $pi++) {
    $px = 26 + $pi * 38
    $py = 82
    $pw = 34
    $ph = 44
    $pp = New-RoundedPath $px $py $pw $ph 6
    if ($pi -eq 2) {
        $g.FillPath($bPill0, $pp)
    } else {
        $g.FillPath($bPillBg, $pp)
    }
    # Top color LED bar per octave band: orange for subs, cream for dry 0, yellow for uppers
    $ledB = if ($pi -lt 2) { $bOrg } elseif ($pi -eq 2) { $bCrm } else { $bYel }
    $g.FillRectangle($ledB, ($px + 4), ($py + 4), ($pw - 8), 5)
    $g.DrawPath($pHeaderIn, $pp)
    $g.DrawString($pitches[$pi], $fScale, $bCrm, (New-Object System.Drawing.RectangleF($px, ($py + 12), $pw, 28)), $sfC)
    $pp.Dispose()
}

# ---- Top-Right Header Placard: Live Interactive ENGINE Bay ----
# Sits cleanly inside the right molded cream header panel (x=1058..1264, y=18..140)
# Live MPC Parameter 5 ("Engine") value label mounts at x=1066..1256, y=54..116!
$rightBay = New-RoundedPath 1058 18 206 122 12
$g.FillPath($bHeaderBay, $rightBay)
$g.DrawPath($pHeaderRim, $rightBay)
$g.FillRectangle($bYel, 1068, 24, 186, 4)

$g.DrawString("ACTIVE ENGINE", $fSub, $bYel, (New-Object System.Drawing.RectangleF(1062, 33, 198, 16)), $sfC)
# Recessed inner CRT window where live MPC Label renders Analog/Poly/Fuzz/Hybrid/Synth
$engScreen = New-RoundedPath 1070 54 182 54 8
$bEngScr = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 11, 12, 15))
$pEngScr = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(195, 255, 106, 26), 1.6)
$g.FillPath($bEngScr, $engScreen)
$g.DrawPath($pEngScr, $engScreen)
$g.DrawString("TAP TO SWITCH ENGINE", $fSub, $bCrm, (New-Object System.Drawing.RectangleF(1062, 114, 198, 18)), $sfC)

$leftBay.Dispose(); $rightBay.Dispose(); $engScreen.Dispose()
$bHeaderBay.Dispose(); $pHeaderRim.Dispose(); $pHeaderIn.Dispose()
$fTitle.Dispose(); $fSub.Dispose(); $fScale.Dispose(); $sfC.Dispose()
$bPillBg.Dispose(); $bPill0.Dispose(); $bDark.Dispose(); $bEngScr.Dispose(); $pEngScr.Dispose()

Save-Jpeg $bmp (Join-Path $OutDir "bg_macros.jpg") 92
$bayPath.Dispose(); $bayShadow.Dispose(); $bShadow.Dispose(); $bBay.Dispose()
$pBezel.Dispose(); $pOrangeAccent.Dispose(); $bWell.Dispose(); $pWell.Dispose()
$bOrg.Dispose(); $bYel.Dispose(); $bCrm.Dispose(); $g.Dispose(); $bmp.Dispose(); $srcMacros.Dispose()
Write-Host "Wrote bg_macros.jpg"

# ---------------------------------------------------------------------------
# 2..4. Console Pages (OCTAVER, SHAPER, MOD & FX)
# Keep full control grid (x=18..1262, y=30..612) inside dark legible bay with
# sleek Space: 1999 cream/orange/yellow perimeter rail & ships visible behind!
# ---------------------------------------------------------------------------
$consoleSpecs = @(
    @{ file = "bg_octaver.jpg"; src = "moonbase_alpha_console_bg_1796498358925.jpg"; zoom = 1.02; yBias = 0.50; tintAlpha = 35;  rail = "eagle" },
    @{ file = "bg_shaper.jpg";  src = "moonbase_alpha_console_bg_1796498356697.jpg"; zoom = 1.05; yBias = 0.50; tintAlpha = 30;  rail = "hawk"  },
    @{ file = "bg_modfx.jpg";   src = "moonbase_alpha_background_1796498357700.jpg"; zoom = 1.02; yBias = 0.58; tintAlpha = 25;  rail = "alpha" }
)

foreach ($sp in $consoleSpecs) {
    $srcPath = Join-Path $BrainDir $sp.src
    $srcImg = [System.Drawing.Image]::FromFile($srcPath)
    $cbmp = New-Object System.Drawing.Bitmap($W, $H, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $cg = [System.Drawing.Graphics]::FromImage($cbmp)
    $cg.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $cg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic

    Draw-CoverZoom $cg $srcImg $W $H ([float]$sp.zoom) ([float]$sp.yBias)

    # Subtle dark readability veil inside the active control bay only (preserves outer cream/orange bezel!)
    $inner = New-RoundedPath 16 18 ($W - 32) ($H - 36) 14
    $bTint = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb([int]$sp.tintAlpha, 14, 14, 16))
    $cg.FillPath($bTint, $inner)

    # Crisp thin 1970s inner cream/orange framing hairline right outside Q-Link rects (Q-Links start at x=13,y=35)
    $pEdge = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(145, 238, 226, 200), 1.5)
    $framePath = New-RoundedPath 7 7 ($W - 14) ($H - 14) 14
    $cg.DrawPath($pEdge, $framePath)

    # Top-bar 70s Cosmos 1999 orange/yellow indicator bars (y=12..17 — well above SLOT_Y[0]=45 & QLink top=35!)
    $bO = New-Object System.Drawing.SolidBrush($cOrange)
    $bY = New-Object System.Drawing.SolidBrush($cYellow)
    $bC = New-Object System.Drawing.SolidBrush($cCream)
    $cg.FillRectangle($bO, 30, 12, 84, 5)
    $cg.FillRectangle($bY, 122, 12, 42, 5)
    $cg.FillRectangle($bC, 172, 12, 18, 5)

    $cg.FillRectangle($bC, ($W - 190), 12, 18, 5)
    $cg.FillRectangle($bY, ($W - 164), 12, 42, 5)
    $cg.FillRectangle($bO, ($W - 114), 12, 84, 5)

    Save-Jpeg $cbmp (Join-Path $OutDir $sp.file) 92

    $inner.Dispose(); $bTint.Dispose(); $pEdge.Dispose(); $framePath.Dispose()
    $bO.Dispose(); $bY.Dispose(); $bC.Dispose(); $cg.Dispose(); $cbmp.Dispose(); $srcImg.Dispose()
    Write-Host "Wrote $($sp.file)"
}
