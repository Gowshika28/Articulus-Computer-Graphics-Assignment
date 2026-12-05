param(
    [string]$BinDir = (Join-Path (Split-Path -Parent $PSScriptRoot) "build\bin"),
    [string]$OutDir = (Join-Path (Split-Path -Parent $PSScriptRoot) "screenshots")
)

$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class Win32GuiHelper {
    [StructLayout(LayoutKind.Sequential)]
    public struct RECT {
        public int Left, Top, Right, Bottom;
    }

    [StructLayout(LayoutKind.Sequential)]
    public struct POINT {
        public int X, Y;
    }

    public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")]
    public static extern bool SetProcessDPIAware();

    [DllImport("user32.dll")]
    public static extern bool EnumWindows(EnumWindowsProc lpEnumFunc, IntPtr lParam);

    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);

    [DllImport("user32.dll", CharSet = CharSet.Auto)]
    public static extern int GetClassName(IntPtr hWnd, StringBuilder lpClassName, int nMaxCount);

    [DllImport("user32.dll")]
    public static extern bool IsWindowVisible(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool GetClientRect(IntPtr hWnd, out RECT lpRect);

    [DllImport("user32.dll")]
    public static extern bool ClientToScreen(IntPtr hWnd, ref POINT lpPoint);

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool BringWindowToTop(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool PostMessage(IntPtr hWnd, uint Msg, IntPtr wParam, IntPtr lParam);

    public const uint WM_MOUSEMOVE   = 0x0200;
    public const uint WM_LBUTTONDOWN = 0x0201;
    public const uint WM_LBUTTONUP   = 0x0202;
    public const uint WM_KEYDOWN     = 0x0100;
    public const uint WM_KEYUP       = 0x0101;
    public const uint WM_CHAR        = 0x0102;
    public const uint MK_LBUTTON     = 0x0001;

    public static IntPtr MakeLParam(int x, int y) {
        return (IntPtr)((y << 16) | (x & 0xFFFF));
    }

    public static IntPtr FindGlutWindowForPid(uint targetPid) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((hWnd, lParam) => {
            uint pid = 0;
            GetWindowThreadProcessId(hWnd, out pid);
            if (pid == targetPid && IsWindowVisible(hWnd)) {
                StringBuilder cls = new StringBuilder(64);
                GetClassName(hWnd, cls, cls.Capacity);
                if (cls.ToString() == "GLUT") {
                    found = hWnd;
                    return false;
                }
            }
            return true;
        }, IntPtr.Zero);
        return found;
    }
}
"@

[void][Win32GuiHelper]::SetProcessDPIAware()

function Wait-ForGlutWindow([System.Diagnostics.Process]$Proc, [int]$TimeoutMs = 6000) {
    $elapsed = 0
    while ($elapsed -lt $TimeoutMs) {
        $Proc.Refresh()
        if ($Proc.HasExited) { throw "Process $($Proc.ProcessName) exited early with code $($Proc.ExitCode)" }
        $hwnd = [Win32GuiHelper]::FindGlutWindowForPid([uint32]$Proc.Id)
        if ($hwnd -ne [IntPtr]::Zero) {
            [void][Win32GuiHelper]::BringWindowToTop($hwnd)
            [void][Win32GuiHelper]::SetForegroundWindow($hwnd)
            Start-Sleep -Milliseconds 350
            return $hwnd
        }
        Start-Sleep -Milliseconds 100
        $elapsed += 100
    }
    throw "Timed out waiting for GLUT window."
}

function Capture-ClientArea([IntPtr]$Hwnd, [string]$OutPath) {
    [void][Win32GuiHelper]::BringWindowToTop($Hwnd)
    [void][Win32GuiHelper]::SetForegroundWindow($Hwnd)
    Start-Sleep -Milliseconds 100

    $rect = New-Object Win32GuiHelper+RECT
    [void][Win32GuiHelper]::GetClientRect($Hwnd, [ref]$rect)
    $pt = New-Object Win32GuiHelper+POINT
    $pt.X = 0; $pt.Y = 0
    [void][Win32GuiHelper]::ClientToScreen($Hwnd, [ref]$pt)
    $w = [Math]::Max(1, $rect.Right - $rect.Left)
    $h = [Math]::Max(1, $rect.Bottom - $rect.Top)
    $bmp = New-Object System.Drawing.Bitmap($w, $h)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, (New-Object System.Drawing.Size($w, $h)))
    $bmp.Save($OutPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose()
    $bmp.Dispose()
    Write-Output "Saved screenshot: $OutPath (${w}x${h})"
}

function GridToClientPixel([IntPtr]$Hwnd, [double]$Col, [double]$Row) {
    $rect = New-Object Win32GuiHelper+RECT
    [void][Win32GuiHelper]::GetClientRect($Hwnd, [ref]$rect)
    $w = [double][Math]::Max(1, $rect.Right - $rect.Left)
    $h = [double][Math]::Max(1, $rect.Bottom - $rect.Top)
    $minDim = [Math]::Min($w, $h)
    $cell = $minDim / 21.0
    $span = 19.0 * $cell
    $originX = ($w - $span) * 0.5
    $originY = ($h - $span) * 0.5
    return @{
        x = [int][Math]::Round($originX + $Col * $cell)
        y = [int][Math]::Round($originY + $Row * $cell)
    }
}

function Send-Click([IntPtr]$Hwnd, [int]$X, [int]$Y) {
    [void][Win32GuiHelper]::PostMessage($Hwnd, [Win32GuiHelper]::WM_LBUTTONDOWN, [IntPtr][Win32GuiHelper]::MK_LBUTTON, [Win32GuiHelper]::MakeLParam($X, $Y))
    Start-Sleep -Milliseconds 30
    [void][Win32GuiHelper]::PostMessage($Hwnd, [Win32GuiHelper]::WM_LBUTTONUP, [IntPtr]::Zero, [Win32GuiHelper]::MakeLParam($X, $Y))
    Start-Sleep -Milliseconds 40
}

function Send-CharKey([IntPtr]$Hwnd, [int]$CharCode) {
    $vk = $CharCode
    if ($CharCode -ge 97 -and $CharCode -le 122) { $vk = $CharCode - 32 }
    [void][Win32GuiHelper]::PostMessage($Hwnd, [Win32GuiHelper]::WM_KEYDOWN, [IntPtr]$vk, [IntPtr]1)
    [void][Win32GuiHelper]::PostMessage($Hwnd, [Win32GuiHelper]::WM_CHAR, [IntPtr]$CharCode, [IntPtr]1)
    [void][Win32GuiHelper]::PostMessage($Hwnd, [Win32GuiHelper]::WM_KEYUP, [IntPtr]$vk, [IntPtr]0xC0000001)
    Start-Sleep -Milliseconds 80
}

# --- Test Problem 1 ---
Write-Output "--- Testing Problem 1 GUI ---"
$p1Exe = Join-Path $BinDir "Problem1_CircleRasterization.exe"
$p1 = Start-Process -FilePath $p1Exe -WorkingDirectory $BinDir -PassThru
try {
    $hwnd = Wait-ForGlutWindow $p1
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem1_initial_grid.png")

    # Drag 1: fractional center (12.5, 8.5), radius ~6.185
    $c = GridToClientPixel $hwnd 12.5 8.5
    $edge = GridToClientPixel $hwnd 12.5 14.685
    [void][Win32GuiHelper]::PostMessage($hwnd, [Win32GuiHelper]::WM_LBUTTONDOWN, [IntPtr][Win32GuiHelper]::MK_LBUTTON, [Win32GuiHelper]::MakeLParam($c.x, $c.y))
    Start-Sleep -Milliseconds 80
    [void][Win32GuiHelper]::PostMessage($hwnd, [Win32GuiHelper]::WM_MOUSEMOVE, [IntPtr][Win32GuiHelper]::MK_LBUTTON, [Win32GuiHelper]::MakeLParam($edge.x, $edge.y))
    Start-Sleep -Milliseconds 200
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem1_dragging.png")

    [void][Win32GuiHelper]::PostMessage($hwnd, [Win32GuiHelper]::WM_LBUTTONUP, [IntPtr]::Zero, [Win32GuiHelper]::MakeLParam($edge.x, $edge.y))
    Start-Sleep -Milliseconds 250
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem1_rasterized.png")

    # Drag 2: grid-centered circle (7.0, 11.0), radius 4.0 (verifies reset-on-new-drag)
    $c2 = GridToClientPixel $hwnd 7.0 11.0
    $edge2 = GridToClientPixel $hwnd 11.0 11.0
    [void][Win32GuiHelper]::PostMessage($hwnd, [Win32GuiHelper]::WM_LBUTTONDOWN, [IntPtr][Win32GuiHelper]::MK_LBUTTON, [Win32GuiHelper]::MakeLParam($c2.x, $c2.y))
    Start-Sleep -Milliseconds 80
    [void][Win32GuiHelper]::PostMessage($hwnd, [Win32GuiHelper]::WM_MOUSEMOVE, [IntPtr][Win32GuiHelper]::MK_LBUTTON, [Win32GuiHelper]::MakeLParam($edge2.x, $edge2.y))
    Start-Sleep -Milliseconds 120
    [void][Win32GuiHelper]::PostMessage($hwnd, [Win32GuiHelper]::WM_LBUTTONUP, [IntPtr]::Zero, [Win32GuiHelper]::MakeLParam($edge2.x, $edge2.y))
    Start-Sleep -Milliseconds 250
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem1_second_circle.png")

    Send-CharKey $hwnd 27
    if (-not $p1.WaitForExit(3000)) { throw "Problem 1 did not exit cleanly on ESC." }
    Write-Output "Problem 1 exited cleanly on ESC."
} finally {
    if (!$p1.HasExited) { $p1.Kill() }
}

# --- Test Problem 2 ---
Write-Output "--- Testing Problem 2 GUI ---"
$p2Exe = Join-Path $BinDir "Problem2_BestFitCircle.exe"
$p2 = Start-Process -FilePath $p2Exe -WorkingDirectory $BinDir -PassThru
try {
    $hwnd = Wait-ForGlutWindow $p2

    # Edge case 1: press G with 0 points (must not crash)
    Send-CharKey $hwnd ([int][char]'g')
    Start-Sleep -Milliseconds 120

    # Edge case 2: click 3 collinear points, press G (must not crash), then deselect one and clear
    foreach ($colPt in @(@(2,2), @(5,2), @(8,2))) {
        $px = GridToClientPixel $hwnd $colPt[0] $colPt[1]
        Send-Click $hwnd $px.x $px.y
    }
    Send-CharKey $hwnd ([int][char]'g')
    Start-Sleep -Milliseconds 150
    Send-CharKey $hwnd ([int][char]'c')
    Start-Sleep -Milliseconds 150

    # Main test: click circular points + one extra point that gets toggled off
    $extraPx = GridToClientPixel $hwnd 0 0
    Send-Click $hwnd $extraPx.x $extraPx.y
    Send-Click $hwnd $extraPx.x $extraPx.y  # toggle back to gray!

    $pts = @(@(4,9), @(4,10), @(9,4), @(10,4), @(15,9), @(15,10), @(9,15), @(10,15), @(5,6), @(14,6), @(5,13), @(14,13))
    foreach ($pt in $pts) {
        $px = GridToClientPixel $hwnd $pt[0] $pt[1]
        Send-Click $hwnd $px.x $px.y
    }
    Start-Sleep -Milliseconds 150
    Send-CharKey $hwnd ([int][char]'g')
    Start-Sleep -Milliseconds 250
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem2_best_fit_circle.png")

    Send-CharKey $hwnd ([int][char]'c')
    Start-Sleep -Milliseconds 250
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem2_cleared.png")

    Send-CharKey $hwnd 27
    if (-not $p2.WaitForExit(3000)) { throw "Problem 2 did not exit cleanly on ESC." }
    Write-Output "Problem 2 exited cleanly on ESC."
} finally {
    if (!$p2.HasExited) { $p2.Kill() }
}

# --- Test Extra Credit ---
Write-Output "--- Testing Extra Credit GUI ---"
$p3Exe = Join-Path $BinDir "Problem3_BestFitEllipse.exe"
$p3 = Start-Process -FilePath $p3Exe -WorkingDirectory $BinDir -PassThru
try {
    $hwnd = Wait-ForGlutWindow $p3

    # Tilted ellipse points
    $ePts = @(@(3,11), @(4,8), @(6,6), @(9,5), @(13,5), @(16,7), @(16,9), @(15,12), @(13,14), @(10,15), @(6,14), @(4,13))
    foreach ($pt in $ePts) {
        $px = GridToClientPixel $hwnd $pt[0] $pt[1]
        Send-Click $hwnd $px.x $px.y
    }
    Start-Sleep -Milliseconds 150
    Send-CharKey $hwnd ([int][char]'g')
    Start-Sleep -Milliseconds 250
    Capture-ClientArea $hwnd (Join-Path $OutDir "problem3_best_fit_ellipse.png")

    Send-CharKey $hwnd 27
    if (-not $p3.WaitForExit(3000)) { throw "Extra Credit did not exit cleanly on ESC." }
    Write-Output "Extra Credit exited cleanly on ESC."
} finally {
    if (!$p3.HasExited) { $p3.Kill() }
}

Write-Output "GUI verification and screenshot capture complete."
