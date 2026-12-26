# Run a route recorded by tests/Route.cpp against an actual cooked executable.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameExe,
    [Parameter(Mandatory)][string]$Replay,
    [switch]$Quick,
    [switch]$Screens,
    [int]$Width=1280,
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
$Height = [int]($Width * 9 / 16)
$Options = @('-VoyageProof', '-unattended', '-RenderOffscreen', '-windowed', '-NoSplash', '-NoSound',
    '-NoVSync', '-NoCrashDialog', '-NoScreenMessages', '-ForceRes', "-ResX=$Width", "-ResY=$Height", ('-UserDir="{0}"' -f $UserDir))
if ($FrameList) {
    if ([IO.Path]::GetFileNameWithoutExtension($Binary) -ne 'UnrealEditor') { throw 'Frame lists require the UE editor in standalone mode.' }
    $Requested = @(Get-Content -LiteralPath $FrameList -Encoding ascii)
    if ($Requested.Count -lt 1 -or $Requested.Count -gt 2400) { throw 'Select between 1 and 2400 frames.' }
    $Last = -1
    foreach($Line in $Requested) {
        if ($Line -notmatch '^[0-9]{1,7}$' -or [int]$Line -le $Last) { throw 'Expected ascending input numbers in frames.txt.' }
        $Last = [int]$Line
    }
    $Requested | Set-Content -LiteralPath (Join-Path $Output.FullName 'frames.txt') -Encoding ascii
    $Options = @(('"{0}\RPG.uproject"' -f $Root),'-game','-NoLiveCoding','-NoP4','-ProofCuts') + $Options
    $Quick = $true
}
if ($Quick) { $Options += '-ProofQuick' }
if ($Screens) { $Options += '-ProofScreens' }
Write-Host "Verification report $Report"
$Game = Start-Process -FilePath $Binary -ArgumentList $Options -WorkingDirectory (Split-Path $Binary -Parent) -WindowStyle Hidden -PassThru -Wait
if (!(Test-Path -LiteralPath $Report)) { throw "No verification report. Process result $($Game.ExitCode)" }
$Lines = Get-Content -LiteralPath $Report -Encoding UTF8
$Lines | Select-Object -Last 6
if ($Game.ExitCode -ne 0 -or $Lines[-1] -notmatch '^PASS seconds=([0-9.]+) wall=([0-9.]+)') {
    throw "Cooked game check failed with exit code $($Game.ExitCode)"
}
if (!$Quick) {
    $Duration = [double]$Matches[1]
    $Wall = [double]$Matches[2]
    if ([Math]::Abs($Duration - $Wall) -gt 2) { throw "Clock divergence of $($Duration - $Wall) seconds" }
}
if ($FrameList) {
    $Taken = @(Get-ChildItem -LiteralPath $Output.FullName -Filter 'take-*.png' -File)
    if ($Taken.Count -ne $Requested.Count) { throw "Captured $($Taken.Count) of $($Requested.Count) frames." }
    foreach ($Index in $Requested) {
        if (!(Test-Path -LiteralPath (Join-Path $Output.FullName ('take-{0:D6}.png' -f [int]$Index)))) {
            throw "Frame $Index missing."
        }
    }
    Write-Host "Captured $($Taken.Count) frames."
}
if (Test-Path -LiteralPath (Join-Path $UserDir 'Saved\SaveGames\eight-seas.sav')) { throw 'Validation must not create a profile.' }
