# gen_robot_strips.ps1 - Generate 8 bespoke Cylon-themed 180x180 x 22-frame
# robot animation filmstrips (180x3960 PNG, < 4096px GPU limit) for Vocoder MACROS.
#
# Macros:
#   0: CYLON     - Chrome Centurion helmet with sweeping crimson visor eye
#   1: VP CHORUS - 3-phase blooming stereo vocal wave droid
#   2: CLARITY   - Cyber-mic optical iris opening over rising 16-band formant bars
#   3: MONSTER   - Heavy armored mech jaw opening with pulsing sub-bass eyes
#   4: ANGEL     - Silver-chrome cyber-seraph unfolding mechanical wings & halo
#   5: WOBBLE    - Gyro-oscillator visor with intensifying crimson LFO sine wave
#   6: ALIEN     - Bio-mech 3-eyed xenomorph with scrambling hexagonal spectral nodes
#   7: STUTTER   - Laser-shutter chopper visor subdividing 1/8 -> 1/16 -> 1/32

param(
    [string]$OutDir = "plugins\Vocoder\skins",
    [string]$PreviewPath = "plugins\Vocoder\build\macros_preview.png"
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
New-Item -ItemType Directory -Force -Path (Split-Path $PreviewPath -Parent) | Out-Null

$SIZE   = 180
$FRAMES = 22
$HALF   = 90.0
$PI     = [Math]::PI

function Clamp([double]$v, [double]$lo, [double]$hi) {
    if ($v -lt $lo) { return $lo }
    if ($v -gt $hi) { return $hi }
    return $v
}

function Col([int]$a, [int]$r, [int]$g, [int]$b) {
    return [System.Drawing.Color]::FromArgb(
        [int](Clamp $a 0 255),
        [int](Clamp $r 0 255),
        [int](Clamp $g 0 255),
        [int](Clamp $b 0 255)
    )
}

function Draw-BezelAndArc($g, [double]$ox, [double]$oy, [double]$t, [System.Drawing.Color]$accentCol) {
    $cx = $ox + $HALF; $cy = $oy + $HALF

    # Subtle radial glow behind bezel proportional to t
    if ($t -gt 0.01) {
        for ($i = 3; $i -ge 1; $i--) {
            $rad = 78.0 + $i * 4.0
            $alpha = [int]((14 + 34 * $t) / $i)
            $br = New-Object System.Drawing.SolidBrush (Col $alpha $accentCol.R $accentCol.G $accentCol.B)
            $g.FillEllipse($br, [float]($cx - $rad), [float]($cy - $rad), [float]($rad * 2), [float]($rad * 2))
            $br.Dispose()
        }
    }

    # Outer dark-chrome machined ring
    $rectOuter = New-Object System.Drawing.RectangleF ([float]($cx - 78), [float]($cy - 78), 156.0, 156.0)
    $lgOuter = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rectOuter, (Col 255 96 102 112), (Col 255 24 26 30), 135.0
    $g.FillEllipse($lgOuter, $rectOuter)
    $lgOuter.Dispose()

    # Inner recessed dark brushed gunmetal well
    $rectWell = New-Object System.Drawing.RectangleF ([float]($cx - 70), [float]($cy - 70), 140.0, 140.0)
    $lgWell = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rectWell, (Col 255 18 19 23), (Col 255 34 36 42), 135.0
    $g.FillEllipse($lgWell, $rectWell)
    $lgWell.Dispose()

    # Subtle machined bevel highlight
    $pRim = New-Object System.Drawing.Pen (Col 90 210 220 235), 1.2
    $g.DrawEllipse($pRim, [float]($cx - 70), [float]($cy - 70), 140.0, 140.0)
    $pRim.Dispose()

    # Track arc (270 deg sweep, from 135 deg to 405 deg)
    $arcRect = New-Object System.Drawing.RectangleF ([float]($cx - 74), [float]($cy - 74), 148.0, 148.0)
    $pTrack = New-Object System.Drawing.Pen (Col 255 40 42 48), 5.0
    $pTrack.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pTrack.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
    $g.DrawArc($pTrack, $arcRect, 135.0, 270.0)
    $pTrack.Dispose()

    # Active glowing arc
    if ($t -gt 0.005) {
        $sweep = [float](270.0 * $t)
        $pGlow = New-Object System.Drawing.Pen (Col ([int](90 + 90 * $t)) $accentCol.R $accentCol.G $accentCol.B), 9.0
        $pGlow.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pGlow.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawArc($pGlow, $arcRect, 135.0, $sweep)
        $pGlow.Dispose()

        $pArc = New-Object System.Drawing.Pen (Col 255 $accentCol.R $accentCol.G $accentCol.B), 4.5
        $pArc.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pArc.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawArc($pArc, $arcRect, 135.0, $sweep)
        $pArc.Dispose()
    }
}

# 0: CYLON - Chrome Centurion helmet with sweeping crimson visor eye
function Draw-Robot0($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 30 40
    Draw-BezelAndArc $g $ox $oy $t $acc

    # Helmet dome (polished chrome gradient)
    $gp = New-Object System.Drawing.Drawing2D.GraphicsPath
    $gp.AddArc([float]($cx - 38), [float]($cy - 44), 76.0, 62.0, 180.0, 180.0)
    $gp.AddLine([float]($cx + 38), [float]($cy - 10), [float]($cx + 32), [float]($cy + 36))
    $gp.AddLine([float]($cx + 32), [float]($cy + 36), [float]($cx + 16), [float]($cy + 46))
    $gp.AddLine([float]($cx + 16), [float]($cy + 46), [float]($cx - 16), [float]($cy + 46))
    $gp.AddLine([float]($cx - 16), [float]($cy + 46), [float]($cx - 32), [float]($cy + 36))
    $gp.CloseFigure()

    $rectH = New-Object System.Drawing.RectangleF ([float]($cx - 40), [float]($cy - 46), 80.0, 96.0)
    $brH = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rectH, (Col 255 155 162 174), (Col 255 36 40 46), 65.0
    $g.FillPath($brH, $gp)
    $brH.Dispose()

    $pH = New-Object System.Drawing.Pen (Col 200 225 232 242), 1.6
    $g.DrawPath($pH, $gp)
    $pH.Dispose(); $gp.Dispose()

    # Center crest ridge
    $brCrest = New-Object System.Drawing.SolidBrush (Col 180 210 218 228)
    $g.FillRectangle($brCrest, [float]($cx - 5), [float]($cy - 45), 10.0, 32.0)
    $brCrest.Dispose()

    # Dark visor slit
    $brSlit = New-Object System.Drawing.SolidBrush (Col 255 12 8 10)
    $g.FillRectangle($brSlit, [float]($cx - 31), [float]($cy - 11), 62.0, 14.0)
    $brSlit.Dispose()

    # Sweeping crimson Cylon eye (sweeps smoothly across visor as t goes 0..1)
    $eyeX = $cx + [Math]::Sin($t * $PI * 3.0 - $PI * 0.5) * 21.0
    $eyeY = $cy - 4.0
    # Red scanner trail
    $brTrail = New-Object System.Drawing.SolidBrush (Col ([int](50 + 130 * $t)) 255 24 34)
    $g.FillRectangle($brTrail, [float]($cx - 28), [float]($cy - 8), 56.0, 8.0)
    $brTrail.Dispose()
    # Bright scanning core
    for ($r = 16; $r -ge 4; $r -= 4) {
        $al = [int](Clamp (60 + 180 * $t) 40 255)
        $brE = New-Object System.Drawing.SolidBrush (Col ([int]($al / ($r / 4.0))) 255 ([int](30 + (16 - $r) * 10)) ([int](40 + (16 - $r) * 10)))
        $g.FillEllipse($brE, [float]($eyeX - $r), [float]($eyeY - $r * 0.45), [float]($r * 2.0), [float]($r * 0.9))
        $brE.Dispose()
    }
    $brCore = New-Object System.Drawing.SolidBrush (Col 255 255 230 230)
    $g.FillEllipse($brCore, [float]($eyeX - 4), [float]($eyeY - 2.5), 8.0, 5.0)
    $brCore.Dispose()

    # Vocoder mouth grill bars
    $pGrill = New-Object System.Drawing.Pen (Col 220 20 22 26), 2.5
    for ($i = 0; $i -lt 5; $i++) {
        $gy = $cy + 14.0 + $i * 6.0
        $w  = 28.0 - $i * 2.5
        $g.DrawLine($pGrill, [float]($cx - $w * 0.5), [float]$gy, [float]($cx + $w * 0.5), [float]$gy)
    }
    $pGrill.Dispose()
}

# 1: VP CHORUS - 3-phase blooming stereo vocal wave droid
function Draw-Robot1($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 60 95
    Draw-BezelAndArc $g $ox $oy $t $acc

    # 3 phase-shifted glowing vocal waves (0, 120, 240 deg)
    $phases = @(0.0, 2.094, 4.188)
    $colors = @(
        (Col ([int](110 + 145 * $t)) 255 45 75),
        (Col ([int](100 + 130 * $t)) 255 120 140),
        (Col ([int](90 + 130 * $t)) 210 225 245)
    )
    for ($w = 0; $w -lt 3; $w++) {
        $pts = New-Object System.Collections.Generic.List[System.Drawing.PointF]
        $amp = 6.0 + 26.0 * $t
        $yOff = ($w - 1) * (5.0 + 10.0 * $t)
        for ($i = 0; $i -le 36; $i++) {
            $u = ($i / 36.0) * 2.0 - 1.0
            $env = [Math]::Cos($u * $PI * 0.5)
            $px = $cx + $u * 52.0
            $py = $cy + $yOff + [Math]::Sin($u * $PI * 2.0 + $phases[$w] + $t * $PI * 2.0) * $amp * $env
            $pts.Add((New-Object System.Drawing.PointF ([float]$px, [float]$py)))
        }
        $pW = New-Object System.Drawing.Pen $colors[$w], ([float](2.2 + 1.2 * $t))
        $g.DrawLines($pW, $pts.ToArray())
        $pW.Dispose()
    }

    # Central chrome chorus droid core emblem
    $brCore = New-Object System.Drawing.SolidBrush (Col 235 42 46 54)
    $g.FillEllipse($brCore, [float]($cx - 16), [float]($cy - 16), 32.0, 32.0)
    $brCore.Dispose()
    $pCore = New-Object System.Drawing.Pen (Col 230 225 232 242), 2.0
    $g.DrawEllipse($pCore, [float]($cx - 16), [float]($cy - 16), 32.0, 32.0)
    $pCore.Dispose()
    # Twin glowing stereo eyes inside core
    $brEye = New-Object System.Drawing.SolidBrush (Col 255 255 ([int](60 + 120 * $t)) ([int](80 + 100 * $t)))
    $g.FillEllipse($brEye, [float]($cx - 9), [float]($cy - 3.5), 6.5, 6.5)
    $g.FillEllipse($brEye, [float]($cx + 2.5), [float]($cy - 3.5), 6.5, 6.5)
    $brEye.Dispose()
}

# 2: CLARITY - Cyber-mic optical iris opening over rising formant spectrum bars
function Draw-Robot2($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 85 85
    Draw-BezelAndArc $g $ox $oy $t $acc

    # 9 sharp glowing formant spectrum bars inside the optical lens
    $heights = @(0.35, 0.65, 0.90, 0.55, 1.00, 0.72, 0.85, 0.50, 0.30)
    for ($b = 0; $b -lt 9; $b++) {
        $bx = $cx - 40.0 + $b * 10.0
        $bh = (10.0 + 62.0 * $t) * $heights[$b]
        $brB = New-Object System.Drawing.SolidBrush (Col ([int](100 + 155 * $t)) 255 ([int](50 + 130 * $t)) ([int](60 + 130 * $t)))
        $g.FillRectangle($brB, [float]($bx - 3.0), [float]($cy - $bh * 0.5), 6.0, [float]$bh)
        $brB.Dispose()
    }

    # Mechanical optical iris ring + crosshair ticks rotating open with t
    $irisR = 24.0 + 24.0 * $t
    $pIris = New-Object System.Drawing.Pen (Col 220 215 224 236), 2.2
    $g.DrawEllipse($pIris, [float]($cx - $irisR), [float]($cy - $irisR), [float]($irisR * 2), [float]($irisR * 2))
    for ($k = 0; $k -lt 6; $k++) {
        $ang = ($k * $PI / 3.0) + $t * 0.9
        $x1 = $cx + [Math]::Cos($ang) * $irisR
        $y1 = $cy + [Math]::Sin($ang) * $irisR
        $x2 = $cx + [Math]::Cos($ang) * 56.0
        $y2 = $cy + [Math]::Sin($ang) * 56.0
        $g.DrawLine($pIris, [float]$x1, [float]$y1, [float]$x2, [float]$y2)
    }
    $pIris.Dispose()
}

# 3: MONSTER - Heavy armored mech jaw opening with angry glowing red eyes
function Draw-Robot3($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 220 18 28
    Draw-BezelAndArc $g $ox $oy $t $acc

    $jawOpen = 4.0 + 16.0 * $t

    # Glowing inner furnace mouth
    $brMouth = New-Object System.Drawing.SolidBrush (Col ([int](70 + 185 * $t)) 255 22 18)
    $g.FillRectangle($brMouth, [float]($cx - 26), [float]($cy + 6), 52.0, [float]($jawOpen + 8.0))
    $brMouth.Dispose()

    # Upper armored skull plate
    $brHead = New-Object System.Drawing.SolidBrush (Col 255 72 76 86)
    $pHead  = New-Object System.Drawing.Pen (Col 220 190 198 210), 1.8
    $g.FillRectangle($brHead, [float]($cx - 38), [float]($cy - 40), 76.0, 48.0)
    $g.DrawRectangle($pHead, [float]($cx - 38), [float]($cy - 40), 76.0, 48.0)

    # Lower heavy mech jaw dropping down as t increases
    $jawY = $cy + 10.0 + $jawOpen
    $g.FillRectangle($brHead, [float]($cx - 32), [float]$jawY, 64.0, 22.0)
    $g.DrawRectangle($pHead, [float]($cx - 32), [float]$jawY, 64.0, 22.0)

    # Metallic teeth along jaw
    $brTooth = New-Object System.Drawing.SolidBrush (Col 235 215 222 232)
    for ($i = -2; $i -le 2; $i++) {
        $tx = $cx + $i * 11.0
        $g.FillRectangle($brTooth, [float]($tx - 3), [float]($cy + 8), 6.0, 6.0)
        $g.FillRectangle($brTooth, [float]($tx - 3), [float]($jawY - 6), 6.0, 6.0)
    }
    $brTooth.Dispose(); $brHead.Dispose(); $pHead.Dispose()

    # Angry angled crimson mech eyes
    $pEye = New-Object System.Drawing.Pen (Col 255 255 ([int](25 + 60 * $t)) 25), ([float](4.0 + 2.5 * $t))
    $g.DrawLine($pEye, [float]($cx - 28), [float]($cy - 22), [float]($cx - 8), [float]($cy - 14))
    $g.DrawLine($pEye, [float]($cx + 28), [float]($cy - 22), [float]($cx + 8), [float]($cy - 14))
    $pEye.Dispose()
}

# 4: ANGEL - Silver-chrome cyber-seraph unfolding mechanical wings & halo
function Draw-Robot4($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 150 165
    Draw-BezelAndArc $g $ox $oy $t $acc

    # Unfolding mechanical wings (4 feather blades per side)
    $spread = 0.25 + 0.75 * $t
    for ($side = -1; $side -le 1; $side += 2) {
        for ($f = 0; $f -lt 4; $f++) {
            $ang = (-0.55 + $f * 0.34) * $spread
            $len = (26.0 + 28.0 * $t) * (1.0 - $f * 0.12)
            $x1 = $cx + $side * 12.0
            $y1 = $cy + 4.0 + $f * 4.0
            $x2 = $x1 + $side * [Math]::Cos($ang) * $len
            $y2 = $y1 + [Math]::Sin($ang) * $len - 10.0 * $t
            $pWing = New-Object System.Drawing.Pen (Col ([int](130 + 125 * $t)) 225 232 245), ([float](3.5 - $f * 0.4))
            $pWing.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
            $g.DrawLine($pWing, [float]$x1, [float]$y1, [float]$x2, [float]$y2)
            $pWing.Dispose()
        }
    }

    # Glowing halo ring above cyber-seraph head
    $pHalo = New-Object System.Drawing.Pen (Col ([int](90 + 165 * $t)) 255 ([int](140 + 90 * $t)) ([int](150 + 85 * $t))), ([float](2.2 + 1.8 * $t))
    $g.DrawEllipse($pHalo, [float]($cx - 22), [float]($cy - 44 - 4 * $t), 44.0, 12.0)
    $pHalo.Dispose()

    # Sleek silver-chrome droid head
    $brHead = New-Object System.Drawing.SolidBrush (Col 255 175 184 198)
    $g.FillEllipse($brHead, [float]($cx - 16), [float]($cy - 22), 32.0, 38.0)
    $brHead.Dispose()
    $brVisor = New-Object System.Drawing.SolidBrush (Col 255 255 ([int](70 + 130 * $t)) ([int](90 + 120 * $t)))
    $g.FillRectangle($brVisor, [float]($cx - 12), [float]($cy - 8), 24.0, 5.0)
    $brVisor.Dispose()
}

# 5: WOBBLE - Gyro-oscillator visor with intensifying crimson LFO sine wave
function Draw-Robot5($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 45 45
    Draw-BezelAndArc $g $ox $oy $t $acc

    # Twin tilted chrome gyro rings
    $pGyro = New-Object System.Drawing.Pen (Col 170 190 198 212), 1.8
    $g.TranslateTransform([float]$cx, [float]$cy)
    $g.RotateTransform([float](-25.0 + 50.0 * $t))
    $g.DrawEllipse($pGyro, -50.0, -24.0, 100.0, 48.0)
    $g.RotateTransform([float](50.0 - 100.0 * $t))
    $g.DrawEllipse($pGyro, -50.0, -24.0, 100.0, 48.0)
    $g.ResetTransform()
    $pGyro.Dispose()

    # Intensifying crimson LFO sine wave across center
    $pts = New-Object System.Collections.Generic.List[System.Drawing.PointF]
    $cycles = 1.0 + 2.5 * $t
    $amp    = 6.0 + 30.0 * $t
    for ($i = 0; $i -le 44; $i++) {
        $u = ($i / 44.0) * 2.0 - 1.0
        $env = [Math]::Cos($u * $PI * 0.5)
        $px = $cx + $u * 54.0
        $py = $cy + [Math]::Sin($u * $PI * $cycles + $t * $PI * 2.0) * $amp * $env
        $pts.Add((New-Object System.Drawing.PointF ([float]$px, [float]$py)))
    }
    $pWave = New-Object System.Drawing.Pen (Col 255 255 42 52), ([float](2.8 + 1.5 * $t))
    $g.DrawLines($pWave, $pts.ToArray())
    $pWave.Dispose()
}

# 6: ALIEN - Bio-mech 3-eyed xenomorph with scrambling spectral nodes
function Draw-Robot6($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 30 110
    Draw-BezelAndArc $g $ox $oy $t $acc

    # Orbiting scrambled spectral matrix nodes
    for ($n = 0; $n -lt 8; $n++) {
        $ang = ($n * $PI / 4.0) + $t * $PI * (1.2 + ($n % 2) * 0.8)
        $rad = 32.0 + 20.0 * $t + (($n % 3) - 1) * 6.0 * $t
        $nx  = $cx + [Math]::Cos($ang) * $rad
        $ny  = $cy + [Math]::Sin($ang) * $rad
        $brN = New-Object System.Drawing.SolidBrush (Col ([int](90 + 165 * $t)) 255 40 115)
        $g.FillRectangle($brN, [float]($nx - 4), [float]($ny - 4), 8.0, 8.0)
        $brN.Dispose()
    }

    # Angular dark-chrome alien robot head
    $poly = @(
        (New-Object System.Drawing.PointF ([float]$cx, [float]($cy - 34))),
        (New-Object System.Drawing.PointF ([float]($cx + 28), [float]($cy - 10))),
        (New-Object System.Drawing.PointF ([float]($cx + 16), [float]($cy + 34))),
        (New-Object System.Drawing.PointF ([float]$cx, [float]($cy + 42))),
        (New-Object System.Drawing.PointF ([float]($cx - 16), [float]($cy + 34))),
        (New-Object System.Drawing.PointF ([float]($cx - 28), [float]($cy - 10)))
    )
    $brA = New-Object System.Drawing.SolidBrush (Col 255 58 62 72)
    $pA  = New-Object System.Drawing.Pen (Col 220 205 215 230), 1.8
    $g.FillPolygon($brA, $poly)
    $g.DrawPolygon($pA, $poly)
    $brA.Dispose(); $pA.Dispose()

    # 3 glowing alien crimson-magenta eyes (triangle)
    $brE = New-Object System.Drawing.SolidBrush (Col 255 255 ([int](40 + 100 * $t)) ([int](110 + 90 * $t)))
    $g.FillEllipse($brE, [float]($cx - 15), [float]($cy - 8), 9.0, 7.0)
    $g.FillEllipse($brE, [float]($cx + 6),  [float]($cy - 8), 9.0, 7.0)
    $g.FillEllipse($brE, [float]($cx - 4.5), [float]($cy - 22), 9.0, 7.0)
    $brE.Dispose()
}

# 7: STUTTER - Laser-shutter chopper visor subdividing 1/8 -> 1/16 -> 1/32
function Draw-Robot7($g, $ox, $oy, $t) {
    $cx = $ox + $HALF; $cy = $oy + $HALF
    $acc = Col 255 255 30 40
    Draw-BezelAndArc $g $ox $oy $t $acc

    # Number of rhythmic gate slices steps up with t (2 -> 4 -> 8 slices)
    $slices = 2
    if ($t -gt 0.70) { $slices = 8 }
    elseif ($t -gt 0.35) { $slices = 4 }

    $barW = 104.0 / ($slices * 2 - 1)
    $barH = 26.0 + 46.0 * $t

    # Draw glowing crimson chopper gate bars
    for ($s = 0; $s -lt $slices; $s++) {
        $bx = ($cx - 52.0) + $s * ($barW * 2.0)
        $brS = New-Object System.Drawing.SolidBrush (Col ([int](110 + 145 * $t)) 255 32 42)
        $g.FillRectangle($brS, [float]$bx, [float]($cy - $barH * 0.5), [float]([Math]::Max(4.0, $barW)), [float]$barH)
        $brS.Dispose()
    }

    # Horizontal chrome laser-visor frame clamping the stutter bars
    $pFrame = New-Object System.Drawing.Pen (Col 230 215 224 238), 2.5
    $g.DrawLine($pFrame, [float]($cx - 54), [float]($cy - $barH * 0.5 - 4), [float]($cx + 54), [float]($cy - $barH * 0.5 - 4))
    $g.DrawLine($pFrame, [float]($cx - 54), [float]($cy + $barH * 0.5 + 4), [float]($cx + 54), [float]($cy + $barH * 0.5 + 4))
    $pFrame.Dispose()
}

$drawFns = @(
    ${function:Draw-Robot0},
    ${function:Draw-Robot1},
    ${function:Draw-Robot2},
    ${function:Draw-Robot3},
    ${function:Draw-Robot4},
    ${function:Draw-Robot5},
    ${function:Draw-Robot6},
    ${function:Draw-Robot7}
)

# Also build a 4x2 contact-sheet preview (at 65% sweep) so we can visually inspect all 8!
$preview = New-Object System.Drawing.Bitmap (4 * $SIZE), (2 * $SIZE)
$gpv = [System.Drawing.Graphics]::FromImage($preview)
$gpv.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$gpv.Clear((Col 255 24 25 28))

for ($idx = 0; $idx -lt 8; $idx++) {
    $strip = New-Object System.Drawing.Bitmap $SIZE, ($SIZE * $FRAMES), ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($strip)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.Clear([System.Drawing.Color]::Transparent)

    for ($f = 0; $f -lt $FRAMES; $f++) {
        $t = $f / [double]($FRAMES - 1)
        & $drawFns[$idx] $g 0.0 ($f * $SIZE) $t
    }
    $g.Dispose()

    $outPath = Join-Path $OutDir ("robot_strip_{0}.png" -f $idx)
    $strip.Save($outPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $strip.Dispose()

    # Render frame 14 (~67%) into preview sheet
    $colIdx = $idx % 4
    $rowIdx = [int][Math]::Floor($idx / 4)
    & $drawFns[$idx] $gpv ([double]($colIdx * $SIZE)) ([double]($rowIdx * $SIZE)) 0.67
}

$gpv.Dispose()
$preview.Save($PreviewPath, [System.Drawing.Imaging.ImageFormat]::Png)
$preview.Dispose()

Write-Host "Generated 8 Cylon robot filmstrips (180x3960, 22 frames) in $OutDir"
