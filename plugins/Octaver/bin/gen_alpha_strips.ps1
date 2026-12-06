# gen_alpha_strips.ps1
# Renders 8 bespoke animated Space: 1999 (Cosmos 1999 / Moonbase Alpha) instrument
# macro filmstrips (156x3588 = 156x156 x 23 frames; frame 11 = exact 0% center)
# into plugins/Octaver/assets/alpha_strip_0..7.png, plus a full 1280x628 preview
# at plugins/Octaver/doc/macros_preview.png.
# Pure .NET System.Drawing — zero external dependencies.

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$SIZE   = 156
$FRAMES = 23       # 0..22 -> exact center at frame 11 (0%)
$HALF   = $SIZE * 0.5
$PI     = [Math]::PI

$Root   = Split-Path -Parent $PSScriptRoot
$OutDir = Join-Path $Root "assets"
$DocDir = Join-Path $Root "doc"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
New-Item -ItemType Directory -Force -Path $DocDir | Out-Null

# 1975 Space: 1999 Palette
$C_CREAM_HI  = [System.Drawing.Color]::FromArgb(255, 247, 238, 218)
$C_CREAM     = [System.Drawing.Color]::FromArgb(255, 232, 219, 192)
$C_CREAM_SH  = [System.Drawing.Color]::FromArgb(255, 186, 172, 145)
$C_OBSID     = [System.Drawing.Color]::FromArgb(255, 18,  19,  22)
$C_FACE      = [System.Drawing.Color]::FromArgb(255, 24,  25,  29)
$C_TRACK     = [System.Drawing.Color]::FromArgb(255, 52,  53,  58)
$C_ORANGE    = [System.Drawing.Color]::FromArgb(255, 255, 106, 26)
$C_ORANGE_HI = [System.Drawing.Color]::FromArgb(255, 255, 148, 56)
$C_YELLOW    = [System.Drawing.Color]::FromArgb(255, 245, 197, 43)
$C_YELLOW_HI = [System.Drawing.Color]::FromArgb(255, 255, 232, 130)
$C_IVORY     = [System.Drawing.Color]::FromArgb(255, 224, 210, 178)

function Clamp01([double]$v) {
    if ($v -lt 0.0) { return 0.0 }
    if ($v -gt 1.0) { return 1.0 }
    return $v
}

function LerpColor($a, $b, [double]$t) {
    $u = Clamp01 $t
    $r = [int][Math]::Round($a.R + ($b.R - $a.R) * $u)
    $g = [int][Math]::Round($a.G + ($b.G - $a.G) * $u)
    $bl = [int][Math]::Round($a.B + ($b.B - $a.B) * $u)
    $al = [int][Math]::Round($a.A + ($b.A - $a.A) * $u)
    return [System.Drawing.Color]::FromArgb($al, $r, $g, $bl)
}

function New-SquirclePath([float]$x, [float]$y, [float]$w, [float]$h, [float]$r) {
    $gp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $r * 2.0
    $gp.AddArc($x, $y, $d, $d, 180, 90)
    $gp.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $gp.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $gp.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $gp.CloseFigure()
    return $gp
}

function Draw-Housing([System.Drawing.Graphics]$g, [float]$oy, [double]$biVal, [int]$idx) {
    # $biVal in [-1.0 .. +1.0], 0.0 at center frame 11
    $cx = $HALF
    $cy = $oy + $HALF

    # Molded Apollo cream 1975 instrument module bezel
    $outer = New-SquirclePath 4 ($oy + 4) ($SIZE - 8) ($SIZE - 8) 22
    $lg = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
        (New-Object System.Drawing.PointF(4, ($oy + 4))),
        (New-Object System.Drawing.PointF(($SIZE - 4), ($oy + $SIZE - 4))),
        $C_CREAM_HI, $C_CREAM_SH)
    $g.FillPath($lg, $outer)

    # Tiny 70s corner stripe accent (orange top-left / yellow bottom-right; weathered hazard stripes on FUZZ CORE)
    $bOrg = New-Object System.Drawing.SolidBrush($C_ORANGE)
    $bYel = New-Object System.Drawing.SolidBrush($C_YELLOW)
    if ($idx -eq 2) {
        # Gritty 1974 stompbox hazard stripes on FUZZ CORE cream tabs
        $bBlk = New-Object System.Drawing.SolidBrush($C_OBSID)
        for ($hi = 0; $hi -lt 4; $hi++) {
            $bTop = if (($hi % 2) -eq 0) { $bOrg } else { $bBlk }
            $bBot = if (($hi % 2) -eq 0) { $bYel } else { $bBlk }
            $g.FillRectangle($bTop, (16 + $hi * 10), ($oy + 7), 8, 5)
            $g.FillRectangle($bBot, ($SIZE - 56 + $hi * 10), ($oy + $SIZE - 12), 8, 5)
        }
        $bBlk.Dispose()
    } else {
        $g.FillRectangle($bOrg, 20, ($oy + 7), 22, 4)
        $g.FillRectangle($bYel, 45, ($oy + 7), 10, 4)
        $g.FillRectangle($bYel, ($SIZE - 55), ($oy + $SIZE - 11), 10, 4)
        $g.FillRectangle($bOrg, ($SIZE - 42), ($oy + $SIZE - 11), 22, 4)
    }

    # Dark molded outline
    $pOut = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(220, 26, 24, 22), 2.0)
    $g.DrawPath($pOut, $outer)

    # Recessed matte obsidian circular instrument face
    $rFace = 61.0
    $bFace = New-Object System.Drawing.SolidBrush($C_FACE)
    $g.FillEllipse($bFace, ($cx - $rFace), ($cy - $rFace), ($rFace * 2.0), ($rFace * 2.0))
    $pRim = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(255, 12, 12, 14), 3.0)
    $g.DrawEllipse($pRim, ($cx - $rFace), ($cy - $rFace), ($rFace * 2.0), ($rFace * 2.0))

    # Subtle inner CRT bezel ring
    $rInner = 46.0
    $pInRing = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(75, 232, 219, 192), 1.0)
    $g.DrawEllipse($pInRing, ($cx - $rInner), ($cy - $rInner), ($rInner * 2.0), ($rInner * 2.0))

    # Tick marks around 270 deg scale (135 deg = -100%, 270 deg = 0%, 405 deg = +100%)
    for ($t = -6; $t -le 6; $t++) {
        $angDeg = 270.0 + $t * 22.5
        $angRad = $angDeg * $PI / 180.0
        $r1 = if ($t -eq 0) { 58.0 } elseif (($t % 3) -eq 0) { 57.0 } else { 56.0 }
        $r2 = if ($t -eq 0) { 49.0 } elseif (($t % 3) -eq 0) { 51.0 } else { 52.5 }
        $col = if ($t -eq 0) { $C_CREAM_HI } elseif ($t -gt 0) { [System.Drawing.Color]::FromArgb(140, 255, 130, 50) } else { [System.Drawing.Color]::FromArgb(120, 224, 210, 178) }
        $pw = if ($t -eq 0) { 2.2 } else { 1.2 }
        $pt = New-Object System.Drawing.Pen($col, $pw)
        $g.DrawLine($pt,
            [float]($cx + $r1 * [Math]::Cos($angRad)), [float]($cy + $r1 * [Math]::Sin($angRad)),
            [float]($cx + $r2 * [Math]::Cos($angRad)), [float]($cy + $r2 * [Math]::Sin($angRad)))
        $pt.Dispose()
    }

    # Unfilled track arc
    $rArc = 53.5
    $arcRect = New-Object System.Drawing.RectangleF(($cx - $rArc), ($cy - $rArc), ($rArc * 2.0), ($rArc * 2.0))
    $pTrack = New-Object System.Drawing.Pen($C_TRACK, 5.5)
    $pTrack.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pTrack.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
    $g.DrawArc($pTrack, $arcRect, 135.0, 270.0)

    # Active bipolar glowing arc from 270 deg (top center)
    $absBi = [Math]::Abs($biVal)
    if ($absBi -gt 0.01) {
        $sweep = [float]($biVal * 135.0)
        $arcCol = if ($biVal -gt 0.0) { LerpColor $C_ORANGE $C_YELLOW ($absBi * 0.75) } else { LerpColor $C_IVORY $C_YELLOW ($absBi * 0.55) }
        $glowCol = [System.Drawing.Color]::FromArgb([int](55 + 70 * $absBi), $arcCol.R, $arcCol.G, $arcCol.B)
        $pGlow = New-Object System.Drawing.Pen($glowCol, 10.5)
        $pGlow.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pGlow.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawArc($pGlow, $arcRect, 270.0, $sweep)
        $pAct = New-Object System.Drawing.Pen($arcCol, 5.5)
        $pAct.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pAct.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawArc($pAct, $arcRect, 270.0, $sweep)
        $pGlow.Dispose(); $pAct.Dispose()
    }

    # Pointer pip on the arc
    $pipDeg = 270.0 + $biVal * 135.0
    $pipRad = $pipDeg * $PI / 180.0
    $px = [float]($cx + $rArc * [Math]::Cos($pipRad))
    $py = [float]($cy + $rArc * [Math]::Sin($pipRad))
    $bPip = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
    $g.FillEllipse($bPip, ($px - 4.0), ($py - 4.0), 8.0, 8.0)

    # Subtle bottom-rim pitch markings on SUB -1/-2 (#0) and OCT +1/HM (#1) gauges
    if ($idx -eq 0 -or $idx -eq 1) {
        $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        $fMini = New-Object System.Drawing.Font("Segoe UI", 8.5, [System.Drawing.FontStyle]::Bold)
        $sfM = New-Object System.Drawing.StringFormat
        $sfM.Alignment = [System.Drawing.StringAlignment]::Center
        $txtCol = if ($idx -eq 0) { $C_ORANGE_HI } else { $C_YELLOW }
        $bMini = New-Object System.Drawing.SolidBrush($txtCol)
        $mark = if ($idx -eq 0) { "-2  -1" } else { "+1  +5" }
        $g.DrawString($mark, $fMini, $bMini, (New-Object System.Drawing.RectangleF(($cx - 32), ($cy + 46), 64, 15)), $sfM)
        $fMini.Dispose(); $sfM.Dispose(); $bMini.Dispose()
    }

    $outer.Dispose(); $lg.Dispose(); $bOrg.Dispose(); $bYel.Dispose()
    $pOut.Dispose(); $bFace.Dispose(); $pRim.Dispose(); $pInRing.Dispose()
    $pTrack.Dispose(); $bPip.Dispose()
}

# ---------------------------------------------------------------------------
# 8 Distinct Animated Center Space: 1999 Icons
# ---------------------------------------------------------------------------
function Draw-Icon([System.Drawing.Graphics]$g, [int]$idx, [float]$oy, [double]$u, [double]$biVal) {
    # $u in [0..1] (0.5 = center), $biVal in [-1..+1]
    $cx = $HALF
    $cy = $oy + $HALF
    $savedState = $g.Save()
    $clipPath = New-Object System.Drawing.Drawing2D.GraphicsPath
    $clipPath.AddEllipse([float]($cx - 45.0), [float]($cy - 45.0), [float]90.0, [float]90.0)
    $g.SetClip($clipPath)

    switch ($idx) {
        0 {
            # 0: SUB THRUST — Eagle Twin Booster Pods + animated plasma exhaust flames
            $flame = 6.0 + $u * 34.0
            $glowA = [int](45 + $u * 185)
            $bGlow = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb($glowA, 255, 106, 26))
            $bCore = New-Object System.Drawing.SolidBrush((LerpColor $C_ORANGE $C_YELLOW_HI $u))
            foreach ($dx in @(-14.0, 14.0)) {
                # Outer exhaust plume
                $pts = @(
                    (New-Object System.Drawing.PointF(($cx + $dx - 7.5), ($cy - 4))),
                    (New-Object System.Drawing.PointF(($cx + $dx + 7.5), ($cy - 4))),
                    (New-Object System.Drawing.PointF(($cx + $dx),       ($cy - 4 + $flame)))
                )
                $g.FillPolygon($bGlow, $pts)
                # Inner bright yellow core
                $pts2 = @(
                    (New-Object System.Drawing.PointF(($cx + $dx - 3.8), ($cy - 4))),
                    (New-Object System.Drawing.PointF(($cx + $dx + 3.8), ($cy - 4))),
                    (New-Object System.Drawing.PointF(($cx + $dx),       ($cy - 4 + $flame * 0.68)))
                )
                $g.FillPolygon($bCore, $pts2)
            }
            # Cross truss + twin cream thruster bells
            $bCrm = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
            $bOrg = New-Object System.Drawing.SolidBrush($C_ORANGE)
            $pBlk = New-Object System.Drawing.Pen($C_OBSID, 1.5)
            $g.FillRectangle($bOrg, ($cx - 20), ($cy - 22), 40, 8)
            $g.FillRectangle($bCrm, ($cx - 22), ($cy - 27), 16, 15)
            $g.FillRectangle($bCrm, ($cx + 6),  ($cy - 27), 16, 15)
            foreach ($dx in @(-14.0, 14.0)) {
                $noz = @(
                    (New-Object System.Drawing.PointF(($cx + $dx - 5.5), ($cy - 12))),
                    (New-Object System.Drawing.PointF(($cx + $dx + 5.5), ($cy - 12))),
                    (New-Object System.Drawing.PointF(($cx + $dx + 8.0), ($cy - 4))),
                    (New-Object System.Drawing.PointF(($cx + $dx - 8.0), ($cy - 4)))
                )
                $g.FillPolygon($bCrm, $noz)
                $g.DrawPolygon($pBlk, $noz)
            }
            $bGlow.Dispose(); $bCore.Dispose(); $bCrm.Dispose(); $bOrg.Dispose(); $pBlk.Dispose()
        }
        1 {
            # 1: EAGLE SHIM — Golden lunar halo + starburst + top-down Eagle Transporter
            $rHalo = 16.0 + $u * 24.0
            $pHalo1 = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb([int](55 + 160 * $u), 245, 197, 43), 2.2)
            $pHalo2 = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb([int](35 + 110 * $u), 255, 106, 26), 1.4)
            $g.DrawEllipse($pHalo1, ($cx - $rHalo), ($cy - $rHalo), ($rHalo * 2), ($rHalo * 2))
            $rH2 = $rHalo * 0.68
            $g.DrawEllipse($pHalo2, ($cx - $rH2), ($cy - $rH2), ($rH2 * 2), ($rH2 * 2))

            # Shimmering 4-point stars rotating gently
            $starLen = 6.0 + $u * 14.0
            $pStar = New-Object System.Drawing.Pen($C_YELLOW_HI, 1.6)
            foreach ($ang in @(45, 135, 225, 315)) {
                $rad = ($ang + $u * 45.0) * $PI / 180.0
                $sx = $cx + ($rHalo * 0.85) * [Math]::Cos($rad)
                $sy = $cy + ($rHalo * 0.85) * [Math]::Sin($rad)
                $g.DrawLine($pStar, [float]($sx - $starLen * 0.35), [float]$sy, [float]($sx + $starLen * 0.35), [float]$sy)
                $g.DrawLine($pStar, [float]$sx, [float]($sy - $starLen * 0.35), [float]$sx, [float]($sy + $starLen * 0.35))
            }

            # Top-down Eagle Transporter silhouette (pointing up!)
            $bCrm = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
            $bOrg = New-Object System.Drawing.SolidBrush($C_ORANGE)
            # Spine + central rescue-orange pod
            $g.FillRectangle($bCrm, ($cx - 4),  ($cy - 18), 8, 36)
            $g.FillRectangle($bOrg, ($cx - 7),  ($cy - 6),  14, 15)
            # Conical command module beak
            $nose = @(
                (New-Object System.Drawing.PointF($cx,       ($cy - 28))),
                (New-Object System.Drawing.PointF(($cx + 6), ($cy - 17))),
                (New-Object System.Drawing.PointF(($cx - 6), ($cy - 17)))
            )
            $g.FillPolygon($bCrm, $nose)
            # 4 landing pod struts
            $g.FillRectangle($bCrm, ($cx - 17), ($cy - 13), 34, 5)
            $g.FillRectangle($bCrm, ($cx - 17), ($cy + 10), 34, 5)
            $g.FillRectangle($bCrm, ($cx - 19), ($cy - 15), 6, 9)
            $g.FillRectangle($bCrm, ($cx + 13), ($cy - 15), 6, 9)
            $g.FillRectangle($bCrm, ($cx - 19), ($cy + 8),  6, 9)
            $g.FillRectangle($bCrm, ($cx + 13), ($cy + 8),  6, 9)
            $pHalo1.Dispose(); $pHalo2.Dispose(); $pStar.Dispose(); $bCrm.Dispose(); $bOrg.Dispose()
        }
        2 {
            # 2: REACTOR — Nuclear Disposal Area 2 glowing trefoil + heat aura
            $auraR = 16.0 + $u * 25.0
            $auraCol = LerpColor ([System.Drawing.Color]::FromArgb(40, 224, 210, 178)) ([System.Drawing.Color]::FromArgb(145, 255, 80, 16)) $u
            $bAura = New-Object System.Drawing.SolidBrush($auraCol)
            $g.FillEllipse($bAura, ($cx - $auraR), ($cy - $auraR), ($auraR * 2), ($auraR * 2))

            $bladeCol = LerpColor $C_IVORY (LerpColor $C_YELLOW $C_ORANGE $u) $u
            $bBlade = New-Object System.Drawing.SolidBrush($bladeCol)
            $rotOff = $biVal * 36.0
            $rOut = 30.0
            for ($k = 0; $k -lt 3; $k++) {
                $startA = [float](-120.0 + $k * 120.0 + $rotOff)
                $g.FillPie($bBlade, [float]($cx - $rOut), [float]($cy - $rOut), [float]($rOut * 2), [float]($rOut * 2), $startA, [float]56.0)
            }
            $bCenter = New-Object System.Drawing.SolidBrush($C_FACE)
            $g.FillEllipse($bCenter, ($cx - 10), ($cy - 10), 20, 20)
            $bCore = New-Object System.Drawing.SolidBrush((LerpColor $C_CREAM $C_YELLOW_HI $u))
            $g.FillEllipse($bCore, ($cx - 6), ($cy - 6), 12, 12)
            $bAura.Dispose(); $bBlade.Dispose(); $bCenter.Dispose(); $bCore.Dispose()
        }
        3 {
            # 3: ALPHA WAH — Main Mission CRT Oscilloscope + sweeping resonant filter peak
            $pGrid = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(50, 245, 197, 43), 1.0)
            $g.DrawLine($pGrid, ($cx - 34), $cy, ($cx + 34), $cy)
            $g.DrawLine($pGrid, $cx, ($cy - 26), $cx, ($cy + 26))
            $g.DrawRectangle($pGrid, ($cx - 34), ($cy - 24), 68, 48)

            # Resonant bell curve sweeping left -> right with value
            $peakX = $cx - 22.0 + $u * 44.0
            $resH  = 12.0 + [Math]::Abs($biVal) * 18.0
            $pts = New-Object System.Collections.Generic.List[System.Drawing.PointF]
            for ($s = 0; $s -le 34; $s++) {
                $px = $cx - 34.0 + $s * 2.0
                $dx = ($px - $peakX) / 9.5
                $bell = [Math]::Exp(-$dx * $dx) * $resH
                # Lowpass slope rolling off past peak
                $lp = if ($px -lt $peakX) { 8.0 } else { 8.0 * [Math]::Exp(-($px - $peakX) / 14.0) }
                $py = ($cy + 18.0) - $lp - $bell
                $pts.Add((New-Object System.Drawing.PointF([float]$px, [float]$py)))
            }
            $cWave = LerpColor $C_IVORY $C_ORANGE $u
            $pGlow = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(95, $cWave.R, $cWave.G, $cWave.B), 6.0)
            $pLine = New-Object System.Drawing.Pen($C_YELLOW_HI, 2.4)
            $arr = $pts.ToArray()
            $g.DrawLines($pGlow, $arr)
            $g.DrawLines($pLine, $arr)
            $pGrid.Dispose(); $pGlow.Dispose(); $pLine.Dispose()
        }
        4 {
            # 4: ORBIT SWL — Lunar horizon + parabolic orbital arc + moving spacecraft chevron
            $pMoon = New-Object System.Drawing.Pen($C_CREAM_SH, 2.0)
            $bMoon = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(75, 232, 219, 192))
            $moonRect = New-Object System.Drawing.RectangleF(($cx - 46), ($cy + 14), 92, 50)
            $g.FillEllipse($bMoon, $moonRect)
            $g.DrawArc($pMoon, $moonRect, 200, 140)

            # Orbital flight arc
            $pts = New-Object System.Collections.Generic.List[System.Drawing.PointF]
            for ($s = 0; $s -le 24; $s++) {
                $t = $s / 24.0
                $ax = ($cx - 32.0) + $t * 64.0
                $ay = ($cy + 14.0) - [Math]::Sin($t * $PI) * 34.0
                $pts.Add((New-Object System.Drawing.PointF([float]$ax, [float]$ay)))
            }
            $pArc = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(145, 255, 106, 26), 2.2)
            $g.DrawLines($pArc, $pts.ToArray())

            # Glowing ship chevron gliding along orbit at position $u
            $sx = ($cx - 32.0) + $u * 64.0
            $sy = ($cy + 14.0) - [Math]::Sin($u * $PI) * 34.0
            $bGlow = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(110, 245, 197, 43))
            $g.FillEllipse($bGlow, [float]($sx - 9), [float]($sy - 9), 18, 18)
            $bShip = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
            $chev = @(
                (New-Object System.Drawing.PointF([float]($sx + 8), [float]$sy)),
                (New-Object System.Drawing.PointF([float]($sx - 6), [float]($sy - 5))),
                (New-Object System.Drawing.PointF([float]($sx - 3), [float]$sy)),
                (New-Object System.Drawing.PointF([float]($sx - 6), [float]($sy + 5)))
            )
            $g.FillPolygon($bShip, $chev)
            $pMoon.Dispose(); $bMoon.Dispose(); $pArc.Dispose(); $bGlow.Dispose(); $bShip.Dispose()
        }
        5 {
            # 5: CENTRIFUGE — Rotating dual-ring Moonbase Alpha centrifuge turbine
            $rot = $biVal * 150.0
            $pRingO = New-Object System.Drawing.Pen($C_CREAM, 2.2)
            $pRingI = New-Object System.Drawing.Pen($C_ORANGE, 2.2)
            $g.DrawEllipse($pRingO, ($cx - 32), ($cy - 32), 64, 64)
            $g.DrawEllipse($pRingI, ($cx - 19), ($cy - 19), 38, 38)

            $pBlade = New-Object System.Drawing.Pen((LerpColor $C_CREAM_HI $C_YELLOW $u), 4.0)
            $pBlade.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
            for ($k = 0; $k -lt 4; $k++) {
                $rad = ($rot + $k * 90.0) * $PI / 180.0
                $x1 = [float]($cx + 8.0  * [Math]::Cos($rad))
                $y1 = [float]($cy + 8.0  * [Math]::Sin($rad))
                $x2 = [float]($cx + 31.0 * [Math]::Cos($rad))
                $y2 = [float]($cy + 31.0 * [Math]::Sin($rad))
                $g.DrawLine($pBlade, $x1, $y1, $x2, $y2)
            }
            # Counter-rotating inner pods
            $bPod = New-Object System.Drawing.SolidBrush($C_ORANGE_HI)
            for ($k = 0; $k -lt 4; $k++) {
                $rad = (-$rot * 0.7 + $k * 90.0 + 45.0) * $PI / 180.0
                $px = [float]($cx + 19.0 * [Math]::Cos($rad))
                $py = [float]($cy + 19.0 * [Math]::Sin($rad))
                $g.FillEllipse($bPod, ($px - 4.0), ($py - 4.0), 8.0, 8.0)
            }
            $bHub = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
            $g.FillEllipse($bHub, ($cx - 6), ($cy - 6), 12, 12)
            $pRingO.Dispose(); $pRingI.Dispose(); $pBlade.Dispose(); $bPod.Dispose(); $bHub.Dispose()
        }
        6 {
            # 6: DEEP SPACE — Stereo Warp / Radar Horizon fanning from tight mono -> wide panorama
            $pRad = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(55, 232, 219, 192), 1.0)
            foreach ($rr in @(12, 24, 36)) {
                $g.DrawEllipse($pRad, ($cx - $rr), ($cy - $rr), ($rr * 2), ($rr * 2))
            }
            $spreadDeg = 6.0 + $u * 68.0
            $bCone = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb([int](65 + 115 * $u), 255, 106, 26))
            $pEdge = New-Object System.Drawing.Pen($C_YELLOW, 2.0)
            $coneRect = New-Object System.Drawing.RectangleF(($cx - 36), ($cy - 36), 72, 72)
            # Left & right stereo cones expanding outward
            $g.FillPie($bCone, [float]($cx - 36), [float]($cy - 36), [float]72.0, [float]72.0, [float](180.0 - $spreadDeg), [float]($spreadDeg * 2.0))
            $g.FillPie($bCone, [float]($cx - 36), [float]($cy - 36), [float]72.0, [float]72.0, [float](-$spreadDeg), [float]($spreadDeg * 2.0))
            $g.DrawArc($pEdge, $coneRect, [float](180.0 - $spreadDeg), [float]($spreadDeg * 2.0))
            $g.DrawArc($pEdge, $coneRect, [float](-$spreadDeg), [float]($spreadDeg * 2.0))
            $bMid = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
            $g.FillEllipse($bMid, ($cx - 5), ($cy - 5), 10, 10)
            $pRad.Dispose(); $bCone.Dispose(); $pEdge.Dispose(); $bMid.Dispose()
        }
        7 {
            # 7: STASIS — Interlocking hexagonal stasis field rings locking bright above +35%
            $latched = ($biVal -ge 0.34)
            $rot1 = $biVal * 45.0
            $rot2 = -$biVal * 45.0 + 30.0
            $r1 = 32.0 - $u * 4.0
            $r2 = 22.0 + $u * 4.0

            if ($latched) {
                $bFlash = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(75, 245, 197, 43))
                $g.FillEllipse($bFlash, ($cx - 36), ($cy - 36), 72, 72)
                $bFlash.Dispose()
            }

            $hex1 = New-Object System.Collections.Generic.List[System.Drawing.PointF]
            $hex2 = New-Object System.Collections.Generic.List[System.Drawing.PointF]
            for ($k = 0; $k -lt 6; $k++) {
                $a1 = ($rot1 + $k * 60.0) * $PI / 180.0
                $a2 = ($rot2 + $k * 60.0) * $PI / 180.0
                $hex1.Add((New-Object System.Drawing.PointF([float]($cx + $r1 * [Math]::Cos($a1)), [float]($cy + $r1 * [Math]::Sin($a1)))))
                $hex2.Add((New-Object System.Drawing.PointF([float]($cx + $r2 * [Math]::Cos($a2)), [float]($cy + $r2 * [Math]::Sin($a2)))))
            }
            $cH1 = if ($latched) { $C_YELLOW_HI } else { $C_CREAM }
            $cH2 = if ($latched) { $C_ORANGE_HI } else { $C_ORANGE }
            $pH1 = New-Object System.Drawing.Pen($cH1, 2.4)
            $pH2 = New-Object System.Drawing.Pen($cH2, 2.0)
            $g.DrawPolygon($pH1, $hex1.ToArray())
            $g.DrawPolygon($pH2, $hex2.ToArray())

            # Stasis crystal diamond core
            $dSize = 8.0 + $u * 7.0
            $dia = @(
                (New-Object System.Drawing.PointF($cx, ($cy - $dSize))),
                (New-Object System.Drawing.PointF(($cx + $dSize * 0.75), $cy)),
                (New-Object System.Drawing.PointF($cx, ($cy + $dSize))),
                (New-Object System.Drawing.PointF(($cx - $dSize * 0.75), $cy))
            )
            $cDia = if ($latched) { $C_YELLOW_HI } else { LerpColor $C_IVORY $C_ORANGE $u }
            $bDia = New-Object System.Drawing.SolidBrush($cDia)
            $g.FillPolygon($bDia, $dia)
            $pH1.Dispose(); $pH2.Dispose(); $bDia.Dispose()
        }
    }
    $g.Restore($savedState)
    $clipPath.Dispose()
}

# Generate all 8 filmstrips (156 x 3588 = 23 frames)
$stripPaths = @()
for ($idx = 0; $idx -lt 8; $idx++) {
    $bmp = New-Object System.Drawing.Bitmap($SIZE, ($SIZE * $FRAMES), [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.Clear([System.Drawing.Color]::Transparent)

    for ($f = 0; $f -lt $FRAMES; $f++) {
        $u = [double]$f / [double]($FRAMES - 1)    # 0.0 .. 1.0
        $biVal = $u * 2.0 - 1.0                    # -1.0 .. +1.0 (0.0 exact at f=11)
        $oy = [float]($f * $SIZE)
        Draw-Housing $g $oy $biVal $idx
        Draw-Icon    $g $idx $oy $u $biVal
    }

    $outPath = Join-Path $OutDir ("alpha_strip_{0}.png" -f $idx)
    $bmp.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $stripPaths += $outPath
    $g.Dispose(); $bmp.Dispose()
    Write-Host "Wrote alpha_strip_$idx.png ($SIZE x $($SIZE * $FRAMES))"
}

# Generate 10 backlit 1975 Space: 1999 Engine radio keycap PNGs (baked labels, zero sibling Labels!)
# Row A (3 x 60x38): ANA (0), POL (1), FUZ (2)   |   Row B (2 x 92x38): HYBRID (3), SYNTH (4)
$engSpecs = @(
    @{ id = 0; label = "ANA";    w = 60; h = 38; x = 1068; y = 49 },
    @{ id = 1; label = "POL";    w = 60; h = 38; x = 1131; y = 49 },
    @{ id = 2; label = "FUZ";    w = 60; h = 38; x = 1194; y = 49 },
    @{ id = 3; label = "HYBRID"; w = 91; h = 38; x = 1068; y = 92 },
    @{ id = 4; label = "SYNTH";  w = 91; h = 38; x = 1163; y = 92 }
)

function New-EngineKeycap([string]$label, [int]$bw, [int]$bh, [bool]$isOn) {
    $kb = New-Object System.Drawing.Bitmap($bw, $bh, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $kg = [System.Drawing.Graphics]::FromImage($kb)
    $kg.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $kg.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $kg.Clear([System.Drawing.Color]::Transparent)

    $kp = New-SquirclePath 1 1 ($bw - 2) ($bh - 2) 6
    if ($isOn) {
        $bgBr = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
            (New-Object System.Drawing.PointF(0, 0)),
            (New-Object System.Drawing.PointF(0, $bh)),
            $C_ORANGE_HI, $C_ORANGE)
        $kg.FillPath($bgBr, $kp)
        $bgBr.Dispose()
        # Bright glowing yellow top LED strip
        $ledBr = New-Object System.Drawing.SolidBrush($C_YELLOW_HI)
        $kg.FillRectangle($ledBr, 6, 4, ($bw - 12), 4)
        $ledBr.Dispose()
        $rimPen = New-Object System.Drawing.Pen($C_CREAM_HI, 1.6)
        $kg.DrawPath($rimPen, $kp)
        $rimPen.Dispose()
        $txtCol = $C_OBSID
    } else {
        $bgBr = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
            (New-Object System.Drawing.PointF(0, 0)),
            (New-Object System.Drawing.PointF(0, $bh)),
            [System.Drawing.Color]::FromArgb(255, 42, 44, 50),
            [System.Drawing.Color]::FromArgb(255, 25, 26, 30))
        $kg.FillPath($bgBr, $kp)
        $bgBr.Dispose()
        # Dim amber unlit LED strip
        $ledBr = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 72, 62, 48))
        $kg.FillRectangle($ledBr, 6, 4, ($bw - 12), 4)
        $ledBr.Dispose()
        $rimPen = New-Object System.Drawing.Pen([System.Drawing.Color]::FromArgb(180, 145, 134, 114), 1.2)
        $kg.DrawPath($rimPen, $kp)
        $rimPen.Dispose()
        $txtCol = $C_CREAM
    }

    $kf = New-Object System.Drawing.Font("Segoe UI", 11, [System.Drawing.FontStyle]::Bold)
    $ksf = New-Object System.Drawing.StringFormat
    $ksf.Alignment = [System.Drawing.StringAlignment]::Center
    $ksf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $ktb = New-Object System.Drawing.SolidBrush($txtCol)
    $kg.DrawString($label, $kf, $ktb, (New-Object System.Drawing.RectangleF(0, 8, $bw, ($bh - 10))), $ksf)

    $kp.Dispose(); $kf.Dispose(); $ksf.Dispose(); $ktb.Dispose(); $kg.Dispose()
    return $kb
}

foreach ($es in $engSpecs) {
    $bOn  = New-EngineKeycap $es.label $es.w $es.h $true
    $bOff = New-EngineKeycap $es.label $es.w $es.h $false
    $bOn.Save((Join-Path $OutDir ("eng_{0}_on.png" -f $es.id)),  [System.Drawing.Imaging.ImageFormat]::Png)
    $bOff.Save((Join-Path $OutDir ("eng_{0}_off.png" -f $es.id)), [System.Drawing.Imaging.ImageFormat]::Png)
    $bOn.Dispose(); $bOff.Dispose()
}
Write-Host "Wrote eng_0..4_on/off.png (5 backlit Space: 1999 Engine buttons)"

# Render full 1280x628 MACROS tab preview (with bg_macros.jpg + 5 Engine buttons + 8 gauges)
$bgPath = Join-Path $OutDir "bg_macros.jpg"
if (Test-Path $bgPath) {
    $bgImg = [System.Drawing.Image]::FromFile($bgPath)
    $prev = New-Object System.Drawing.Bitmap(1280, 628, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $pg = [System.Drawing.Graphics]::FromImage($prev)
    $pg.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $pg.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $pg.DrawImage($bgImg, 0, 0, 1280, 628)

    # Composite the 5 Engine radio keycaps (showing HYBRID #3 active!)
    foreach ($es in $engSpecs) {
        $kFile = if ($es.id -eq 3) { "eng_{0}_on.png" -f $es.id } else { "eng_{0}_off.png" -f $es.id }
        $kImg = [System.Drawing.Image]::FromFile((Join-Path $OutDir $kFile))
        $pg.DrawImage($kImg, $es.x, $es.y, $es.w, $es.h)
        $kImg.Dispose()
    }

    $labels = @("SUB -1/-2", "OCT +1/HM", "FUZZ CORE", "ENV WAH", "PAD SWELL", "ROTARY", "SPACE WID", "FREEZE PAD")
    $demoFrames = @(16, 18, 19, 14, 15, 17, 20, 21) # vivid demo poses
    $slotXs = @(132, 392, 652, 912)
    $slotYs = @(170, 392)
    $fontCap = New-Object System.Drawing.Font("Segoe UI", 13, [System.Drawing.FontStyle]::Bold)
    $fontVal = New-Object System.Drawing.Font("Segoe UI", 11, [System.Drawing.FontStyle]::Bold)
    $bCap = New-Object System.Drawing.SolidBrush($C_CREAM_HI)
    $bVal = New-Object System.Drawing.SolidBrush($C_YELLOW)
    $sf = New-Object System.Drawing.StringFormat
    $sf.Alignment = [System.Drawing.StringAlignment]::Center

    for ($idx = 0; $idx -lt 8; $idx++) {
        $r = [int][Math]::Floor($idx / 4)
        $c = $idx % 4
        $sx = $slotXs[$c]
        $sy = $slotYs[$r]
        $strip = [System.Drawing.Image]::FromFile($stripPaths[$idx])
        $df = $demoFrames[$idx]
        $srcRect = New-Object System.Drawing.Rectangle(0, ($df * $SIZE), $SIZE, $SIZE)
        $dstRect = New-Object System.Drawing.Rectangle(($sx + 40), ($sy + 26), $SIZE, $SIZE)
        $pg.DrawImage($strip, $dstRect, $srcRect, [System.Drawing.GraphicsUnit]::Pixel)
        $strip.Dispose()

        $pg.DrawString($labels[$idx], $fontCap, $bCap, (New-Object System.Drawing.RectangleF($sx, ($sy + 3), 236, 22)), $sf)
        $pct = [int][Math]::Round((($df / [double]($FRAMES - 1)) * 2.0 - 1.0) * 100.0)
        $valStr = if ($pct -gt 0) { "+$pct%" } else { "$pct%" }
        $pg.DrawString($valStr, $fontVal, $bVal, (New-Object System.Drawing.RectangleF($sx, ($sy + 183), 236, 20)), $sf)
    }

    $prevPath = Join-Path $DocDir "macros_preview.png"
    $prev.Save($prevPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $fontCap.Dispose(); $fontVal.Dispose(); $bCap.Dispose(); $bVal.Dispose(); $sf.Dispose()
    $pg.Dispose(); $prev.Dispose(); $bgImg.Dispose()
    Write-Host "Wrote preview: $prevPath"
}
