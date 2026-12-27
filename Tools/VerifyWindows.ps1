# Run a route recorded by tests/Route.cpp against an actual cooked executable.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameExe,
    [Parameter(Mandatory)][string]$Replay,
    [switch]$Quick,
    [switch]$Screens,
    [ValidateRange(640,7680)][int]$Width=1280,
    [ValidateRange(360,4320)][int]$Height,
    [ValidateRange(30,240)][int]$Fps=60,
    [switch]$WithAudio,
    [switch]$IsolatedWindow,
    [int]$Focus=-1,
    [int]$Span=0,
    [string]$Work,
    [string]$FrameList
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Binary = (Resolve-Path -LiteralPath $GameExe).Path
$Source = (Resolve-Path -LiteralPath $Replay).Path
if ((Get-Item -LiteralPath $Source).Length -gt 40MB) { throw 'Unexpectedly large input trace.' }
if (!$Work) { $Work = Join-Path $Root 'Intermediate\Voyage' }
$Tag = (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + [IO.Path]::GetFileNameWithoutExtension($Source)
$UserDir = (New-Item -ItemType Directory -Path (Join-Path $Work "proof-$Tag")).FullName
$Output = New-Item -ItemType Directory -Path (Join-Path $UserDir 'Saved\VoyageProof') -Force
$Report = Join-Path $Output.FullName 'proof.log'
Copy-Item -LiteralPath $Source -Destination (Join-Path $Output.FullName 'controls.replay')
if (!$PSBoundParameters.ContainsKey('Height')) { $Height = [int]($Width * 9 / 16) }
$Options = @('-VoyageProof', '-unattended', '-RenderOffscreen', '-windowed', '-NoSplash', "-ProofFPS=$Fps",
    '-NoVSync', '-NoCrashDialog', '-NoScreenMessages', '-ForceRes', "-ResX=$Width", "-ResY=$Height", ('-UserDir="{0}"' -f $UserDir))
if ($WithAudio) { $Options += '-NonRealtimeAudio','-ProofSound' }
else { $Options += '-NoSound' }
if ([IO.Path]::GetFileNameWithoutExtension($Binary) -eq 'UnrealEditor') {
    $Options = @(('"{0}\RPG.uproject"' -f $Root),'-game','-NoLiveCoding','-NoP4') + $Options
}
if ($Focus -ge 0 -or $Span) {
    if ($FrameList -or $Focus -lt 0 -or $Span -lt 1) { throw 'Select one real-time range using -Focus and -Span without -FrameList.' }
    $Options += "-ProofFocus=$Focus", "-ProofSpan=$Span"
    $Quick = $true
}
if ($FrameList) {
    $Requested = @(Get-Content -LiteralPath $FrameList -Encoding ascii)
    if ($Requested.Count -lt 1 -or $Requested.Count -gt 2400) { throw 'Select between 1 and 2400 frames.' }
    $Last = -1
    foreach($Line in $Requested) {
        if ($Line -notmatch '^[0-9]{1,7}$' -or [int]$Line -le $Last) { throw 'Expected ascending input numbers in frames.txt.' }
        $Last = [int]$Line
    }
    $Requested | Set-Content -LiteralPath (Join-Path $Output.FullName 'frames.txt') -Encoding ascii
    $Options += '-ProofCuts'
    $Quick = $true
}
if ($Quick) { $Options += '-ProofQuick' }
if ($Screens) { $Options += '-ProofScreens' }
Write-Host "Verification report $Report"
$Launch = [Diagnostics.Stopwatch]::StartNew()
if ($IsolatedWindow) {
    if (!$IsWindows -or [IO.Path]::GetFileName($Binary) -ine 'RPG-Win64-Shipping.exe') {
        throw 'Pass the Win64 Shipping executable under RPG\Binaries\Win64 for a windowed run.'
    }
    $Runner = Join-Path $Root 'Intermediate\Voyage\windowroute.exe'
    if (!(Test-Path -LiteralPath $Runner -PathType Leaf)) {
        throw 'Build the desktop test runner with Tools\BuildWindowRoute.cmd first.'
    }
    $Options = @($Options | Where-Object { $_ -ne '-RenderOffscreen' })
    $Options = @('-ProofWindow') + $Options
    & $Runner $Binary ($Options -join ' ') $Width $Height
    $Status = $LASTEXITCODE
} else {
    $Game = Start-Process -FilePath $Binary -ArgumentList $Options -WorkingDirectory (Split-Path $Binary -Parent) -WindowStyle Hidden -PassThru -Wait
    $Status = $Game.ExitCode
}
if (!(Test-Path -LiteralPath $Report)) { throw "No verification report. Process result $Status" }
$Launch.Stop()
$Lines = Get-Content -LiteralPath $Report -Encoding UTF8
$Lines | Select-Object -Last 6
if ($IsolatedWindow -and $Lines -notcontains "WINDOW mode=windowed") { throw "Expected windowed measurements." }
if ($Status -ne 0 -or $Lines[-1] -notmatch '^PASS seconds=([0-9.]+) wall=([0-9.]+)') {
    throw "Cooked game check failed with exit code $Status"
}
if (!$Quick) {
    $Duration = [double]$Matches[1]
    $Wall = [double]$Matches[2]
    if ([Math]::Abs($Duration - $Wall) -gt 2) { throw "Clock divergence of $($Duration - $Wall) seconds" }
}
if ($Focus -ge 0) {
    $Line = $Lines | Where-Object { $_ -match '^END_FOCUS ' } | Select-Object -First 1
    if ($Line -notmatch 'seconds=([0-9.]+) wall=([0-9.]+)' -or [Math]::Abs([double]$Matches[1]-[double]$Matches[2]) -gt 1.0) {
        throw 'Invalid clock in real-time sample.'
    }
}
if ($WithAudio) {
    $Meter = $Lines | Where-Object { $_ -match '^AUDIO ' } | Select-Object -First 1
    if ($Meter -notmatch 'audible=([1-9][0-9]*) .*rms=([0-9.]+)' -or [double]$Matches[2] -le 0) {
        throw 'No signal reached the game master submix.'
    }
    if ($Lines -contains 'MIXER clock=monotonic') {
        if ($Meter -notmatch 'seconds=([0-9.]+)' ) {throw 'No total submix duration'}
        $Mixed = [double]$Matches[1]
        if ($Lines[-1] -notmatch 'wall=([0-9.]+)' -or [Math]::Abs([double]$Matches[1] - $Mixed) -gt .25) {
            throw 'The offline audio and render clocks drifted apart'
        }
    }
    Write-Host $Meter
}
$Lines | Where-Object { $_ -match '^FRAMES group=(overall|crowd|tide|boss) ' }
Write-Host ('Process duration {0:F3} seconds' -f $Launch.Elapsed.TotalSeconds)
if ($FrameList) {
    $Taken = @(Get-ChildItem -LiteralPath $Output.FullName -Filter 'take-*.png' -File)
    if ($Taken.Count -ne $Requested.Count) { throw "Captured $($Taken.Count) of $($Requested.Count) frames." }
    foreach ($Index in $Requested) {
        $Shot = Join-Path $Output.FullName ('take-{0:D6}.png' -f [int]$Index)
        if (!(Test-Path -LiteralPath $Shot -PathType Leaf)) {
            throw "Frame $Index missing."
        }
        $Reader = [IO.BinaryReader]::new([IO.File]::OpenRead($Shot))
        try {
            if ($Reader.ReadUInt32() -ne 0x474E5089) { throw "Bad PNG file at frame $Index" }
            $Reader.BaseStream.Position = 16
            $ActualWidth = [Net.IPAddress]::NetworkToHostOrder($Reader.ReadInt32())
            $ActualHeight = [Net.IPAddress]::NetworkToHostOrder($Reader.ReadInt32())
            if ($ActualWidth -ne $Width -or $ActualHeight -ne $Height) {
                throw "Frame $Index is ${ActualWidth}x${ActualHeight}, expected ${Width}x${Height}"
            }
        } finally { $Reader.Dispose() }
    }
    Write-Host "Captured $($Taken.Count) frames."
}
$Saves = Join-Path $UserDir 'Saved\SaveGames'
if ((Test-Path -LiteralPath $Saves) -and (Get-ChildItem -LiteralPath $Saves -File -Filter '*.sav*')) {
    throw 'Validation must not create a profile.'
}
