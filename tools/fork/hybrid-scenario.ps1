# SPDX-License-Identifier: MPL-2.0
<#
.SYNOPSIS
Run one hidden Windows decomp scenario against the active development install.
.DESCRIPTION
Uses the live Vulkan caches in place (normal runtime checkpoint writes apply).
Only cking.sav is seeded into a fresh build/hybrid-scenario run directory.
The default route presses A every second, stops before Origin (30 Hz steps),
then walks, turns the camera and releases both sticks. Stick times are seconds
from Origin. Inspect log, steps.txt, passes.txt, trace.txt, cam.txt and perf.json.
Hybrid uses -Fps, then WWHD_FORK_HYBRID_FPS, then 120. Baselines ignore the
environment cap. TimeoutSeconds covers boot and play, plus 10s to close.
.EXAMPLE
./tools/fork/hybrid-scenario.ps1 -Mode hybrid -Fps 144
.EXAMPLE
./tools/fork/hybrid-scenario.ps1 -Mode true60 -Origin 1500 -Seconds 12
.EXAMPLE
./tools/fork/hybrid-scenario.ps1 -Mode hybrid -Fps 120 -Origin 700 -Hops
#>
[CmdletBinding()]
param(
    [ValidateSet('hybrid', 'true60', 'true120', '30', 'switch')]
    [string]$Mode = 'hybrid',
    [Alias('Cap')][ValidateRange(60, 240)]
    [int]$Fps = $(if ($Mode -eq 'hybrid' -and $env:WWHD_FORK_HYBRID_FPS) { $env:WWHD_FORK_HYBRID_FPS } else { 120 }),
    [ValidateRange(300, 6000)][int]$Origin = 1200,
    [ValidateRange(2, 300)][int]$Seconds = 10,
    [ValidateRange(1, 3600)][int]$TimeoutSeconds = 150,
    [string]$CaptureFrames = '',
    [switch]$Hops,
    [string]$Stick = '0.5-3:0:1,3-5:0.8:0.6,5-7:-1:0',
    [string]$RightStick = '2-4:0.7:0,5-6:-0.6:0.2'
)
$ErrorActionPreference = 'Stop'
if ($Mode -ne 'hybrid' -and $PSBoundParameters.ContainsKey('Fps')) { throw '-Fps applies only to hybrid.' }
if ($Mode -eq 'switch' -and $Seconds -lt 9) { throw 'The switch scenario requires at least nine seconds.' }
$data = if ($env:WWHD_DEV) { Join-Path $env:WWHD_DEV 'data' } else { 'F:\DevelopmentProjects\WWHD-upstream\data' }
$data = (Resolve-Path -LiteralPath $data).Path
if (Get-Process -Name 'wwhd-decomp' -ErrorAction SilentlyContinue) {
    throw 'Close the running decomp instance before using the shared cache.'
}
$exe = "$data\bin\wwhd-decomp.exe"
$cache = "$data\user\shader-prebuild\live"
$seed = "$data\save\user\cking.sav"
foreach ($path in @($exe, "$data\game\content", "$cache\vulkan-shaders\spirv.bin", $seed)) {
    if (!(Test-Path -LiteralPath $path)) { throw "Missing development install prerequisite $path" }
}
$size = (Get-Item -LiteralPath $seed).Length
if (!$size -or $size -gt 64KB) { throw "Unexpected cking.sav size ($size bytes)" }

# FORK: Process.CloseMainWindow ignores hidden windows. Ask only this child's
# SDL TV window to close, so quit_game() flushes caches and releases the save.
if (!('HybridScenarioWindow' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class HybridScenarioWindow {
    [System.Runtime.InteropServices.StructLayout(LayoutKind.Sequential)]
    struct TimerPolicy { public uint Version, ControlMask, StateMask; }
    [DllImport("kernel32.dll")] static extern bool SetProcessInformation(IntPtr process, int kind, ref TimerPolicy policy, uint bytes);
    public static bool RespectTimers(IntPtr child) {
        // ProcessPowerThrottling. Honor this child's own timeBeginPeriod(1)
        // while occluded. No changes to this shell or any other process.
        var timer = new TimerPolicy { Version = 1, ControlMask = 4, StateMask = 0 };
        return SetProcessInformation(child, 4, ref timer, 12);
    }
    delegate bool Visitor(IntPtr window, IntPtr arg);
    [DllImport("user32.dll")] static extern bool EnumWindows(Visitor visit, IntPtr arg);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr window, StringBuilder title, int length);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr window, uint msg, IntPtr w, IntPtr l);
    public static void Close(uint child) {
        EnumWindows(delegate(IntPtr window, IntPtr arg) {
            uint pid;
            GetWindowThreadProcessId(window, out pid);
            if (pid != child) return true;
            var title = new StringBuilder(256);
            GetWindowText(window, title, title.Capacity);
            if (!title.ToString().Contains("Wind Waker HD")) return true;
            return !PostMessageW(window, 0x0010, IntPtr.Zero, IntPtr.Zero); // WM_CLOSE
        }, IntPtr.Zero);
    }
}
'@
}

$root = [IO.Path]::GetFullPath("$PSScriptRoot\..\..\build\hybrid-scenario")
$label = if ($Mode -eq 'hybrid') { "hybrid$Fps" } else { $Mode }
if ($Hops) {
    if ($Seconds -lt 9 -or $Mode -eq 'switch') { throw 'Hops requires nine seconds in a single mode.' }
    $label = "hops$label"
    $Stick = '1-1.55:1:0,2.5-3.05:-1:0,4-4.55:0:-1,5.5-6.05:1:0,7-7.55:-1:0'
    $RightStick = ''
}
$run = Join-Path $root "$(Get-Date -Format yyyyMMdd-HHmmss-fff)-$label-$([guid]::NewGuid().ToString('N').Substring(0,8))"
$user = "$run\user"
[void][IO.Directory]::CreateDirectory("$user\states")
[void][IO.Directory]::CreateDirectory("$run\save\user")
Copy-Item -LiteralPath $seed -Destination "$run\save\user\cking.sav"
Write-Host "Scenario files in $run"

# FORK: keep entry and movement on the same game clock at all output rates.
$presses = for ($f = 120; $f -le $Origin - 90; $f += 30) { "$f-$($f+8):8000" }
$options = @{
    WWHD_HIDDEN = 1; WWHD_HIDDEN_WINDOWS = 1; WWHD_FULLSCREEN = 0
    WWHD_NO_AUDIO = 1; WWHD_NO_HOST_INPUT = 1; WWHD_NO_GAMEPAD = 1
    WWHD_VK_RECORD_WORKER = 1; WWHD_CHEAPIB = 0
    WWHD_LAST_SESSION = 0; WWHD_USER_DIR = $user; WWHD_STATE_DIR = "$user\states"
    WWHD_SHADER_CACHE = "$cache\shaders.bin"; WWHD_VK_SHADER_CACHE = "$cache\vulkan-shaders"
    WWHD_VK_PIPELINE_CACHE_DIR = $cache
    # Hidden Windows processes can incur a 15.6 ms wait for every audio
    # quantum. Keep input on the step clock and let the muted mixer run freely.
    WWHD_TEST_FIXED_SEED = 1; WWHD_TEST_STEP_CLOCK = 1; WWHD_AX_WALL_CLOCK = 1
    WWHD_PRESS = $presses -join ','
    WWHD_TEST_ORIGIN = $Origin; WWHD_TEST_END = $Seconds
    WWHD_TEST_STICK = $Stick; WWHD_TEST_RSTICK = $RightStick
    WWHD_DISPLAY_HZ = 0; WWHD_INTERP = 0; WWHD_T60_STEPS = 1
    WWHD_LOG_FILE = "$run\log"; WWHD_LOG_BUTTONS = 1; WWHD_TEST_INPUT_LOG = "$run\input.txt"
    WWHD_T60_STEPLOG = "$run\steps.txt"; WWHD_T60_TRACE = "$run\passes.txt"
    WWHD_FORK_MOTION_LOG = "$run\motion.txt"
    WWHD_LINK_TRACE = "$run\trace.txt"; WWHD_CAM_TRACE = "$run\cam.txt"
    WWHD_SAVEINFO_DUMP = "$run\si.bin"; WWHD_SE_TRACE = "$run\se.txt"; WWHD_RNG_TRACE = "$run\rng.txt"
    WWHD_PROC_DIGEST = "$run\digest.txt"
    WWHD_PROC_DIGEST_SKIP = "A8:64F0:98,6B:3D0:30,A8:6D9C:6,A8:713C:6,A8:71DC:6,1DC:508:8,A8:48C:168"
    WWHD_LOG_FLIP_PACING = 1; WWHD_INTERP_PASS_STATS = 1
    WWHD_TRACE_FLIPS = "$run\flips.txt"; WWHD_TRACE_STEPS = "$run\pacing.txt"
}
if ($CaptureFrames) { $options.WWHD_DUMP_FRAMES = $CaptureFrames }
if ($Hops) {
    # Hold ZL. Tap A after each change of direction.
    $options.WWHD_TEST_PRESS = '0.5-8.5:0080,1.1-1.2:8000,2.6-2.7:8000,4.1-4.2:8000,5.6-5.7:8000,7.1-7.2:8000'
}
switch ($Mode) {
    hybrid  { $options.WWHD_FORK_HYBRID_FPS = $Fps }
    # Start the original multi-step modes after the normal-speed menu boot.
    true60  { $options.WWHD_T60_STEPS = 2; $options.WWHD_T60_AT_STEP = 300 }
    true120 { $options.WWHD_T60_STEPS = 4; $options.WWHD_T60_AT_STEP = 300 }
    switch  {
        $options.WWHD_T60_STEPS = 4; $options.WWHD_TEST_HYBRID_SWITCH = 1
        $options.WWHD_T60_AT_STEP = 300 # normal-speed boot before True 120
    }
}

# --data-dir prevents the installed binary from changing back to data/ and
# writing test_done or crash captures there. NO_HOST_INPUT skips settings.ini.
$start = New-Object System.Diagnostics.ProcessStartInfo
$start.FileName = $exe
$start.WorkingDirectory = $run
$start.Arguments = '--data-dir "{0}" --game "{1}\game" --save "{0}\save" --user-dir "{2}"' -f $run, $data, $user
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
$start.WindowStyle = 'Hidden'
foreach ($key in @($start.EnvironmentVariables.Keys)) {
    if ($key -like 'WWHD_*') { $start.EnvironmentVariables.Remove($key) }
}
foreach ($key in $options.Keys) { $start.EnvironmentVariables[$key] = [string]$options[$key] }
$options | ConvertTo-Json | Set-Content -LiteralPath "$run\options.json" -Encoding UTF8

$clock = [Diagnostics.Stopwatch]::StartNew()
$child = [Diagnostics.Process]::Start($start)
try {
    if (![HybridScenarioWindow]::RespectTimers($child.Handle)) {
        Write-Warning 'Windows may throttle the hidden test clock.'
    }
    while (!$child.WaitForExit(100) -and ![IO.File]::Exists("$run\test_done") -and
           $clock.Elapsed.TotalSeconds -lt $TimeoutSeconds) {}
    $done = [IO.File]::Exists("$run\test_done")
    $timeout = !$done -and !$child.HasExited
    if (!$child.HasExited) {
        [HybridScenarioWindow]::Close($child.Id)
        if (!$child.WaitForExit(10000)) {
            $timeout = $true
            $child.Kill()
            $child.WaitForExit()
        }
    }
    $clock.Stop()
    $result = [ordered]@{
        directory = $run; mode = $label; done = $done; timeout = $timeout; exitCode = $child.ExitCode
        wallSeconds = [math]::Round($clock.Elapsed.TotalSeconds, 3)
        cpuSeconds = [math]::Round($child.TotalProcessorTime.TotalSeconds, 3)
    }
} finally {
    if (!$child.HasExited) {
        [HybridScenarioWindow]::Close($child.Id)
        if (!$child.WaitForExit(5000)) { $child.Kill() }
    }
    $child.Dispose()
}

# test_done alone can mean the scenario clock ran out in the menus.
$result | ConvertTo-Json | Set-Content -LiteralPath "$run\perf.json" -Encoding UTF8
if ($timeout) { throw "Scenario or shutdown timed out. See $run" }
if (!$done -or $result.exitCode) { throw "Incomplete scenario (exit $($result.exitCode)). See $run" }
if ($Mode -eq 'hybrid' -and !(Select-String -LiteralPath "$run\log" -Quiet -Pattern "\[hybrid\] fixed 60, output cap $Fps\b")) {
    throw "Hybrid cap $Fps was never confirmed. Check the installed decomp build and $run\log"
}
$originLine = Select-String -LiteralPath "$run\log" -Pattern '\[test\] origin.*logic step (\d+)' | Select-Object -First 1
if (!$originLine) { throw "Missing scenario origin in $run\log" }
$first = [long]$originLine.Matches[0].Groups[1].Value
$result.originStep = $first
$result.linkMovedXZ = $false
$startXZ = $null
foreach ($file in 'steps', 'passes', 'trace', 'cam') {
    $count = 0
    foreach ($line in [IO.File]::ReadLines("$run\$file.txt")) {
        if ($line -notmatch '^\d+ \d+ ') { continue }
        $fields = $line -split ' ', 10
        $step = if ($file -eq 'steps') { [long]$fields[0] } else { [long]$fields[1] }
        # WWHD_T60_TRACE uses the previous logic ID for in-between passes.
        if ($file -eq 'passes' -and $fields[2] -eq '0') { $step++ }
        if ($step -le $first -or $step -gt $first + 30 * $Seconds) { continue }
        $count++
        if ($file -eq 'trace') {
            $xz = "$($fields[6]) $($fields[8])"
            if (!$startXZ) { $startXZ = $xz }
            if ($xz -ne $startXZ) { $result.linkMovedXZ = $true }
        }
    }
    if (!$count) { throw "No scenario records in $run\$file.txt. Check entry timing and the save." }
    $result[$file + 'Rows'] = $count
}
$result | ConvertTo-Json | Set-Content -LiteralPath "$run\perf.json" -Encoding UTF8
if ($Stick -and !$result.linkMovedXZ) { Write-Warning 'No horizontal Link movement recorded. Check input.txt and entry timing.' }
[pscustomobject]$result
