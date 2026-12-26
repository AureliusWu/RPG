[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ROOT,
    [string]$Archive,
    [switch]$Launch,
    [switch]$Package
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Project = Join-Path $Root 'RPG.uproject'
if (-not $EngineRoot) {
    $EngineRoot = Join-Path (Split-Path $Root -Parent) 'UE_5.9'
    if (-not (Test-Path -LiteralPath (Join-Path $EngineRoot 'Engine\Build\Build.version'))) {
        $Entry = Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9' -ErrorAction SilentlyContinue
        if ($Entry) { $EngineRoot = $Entry.InstalledDirectory }
    }
}
$Engine = Join-Path $EngineRoot 'Engine'
$Editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor.exe'
$Commandlet = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Build = Join-Path $Engine 'Build\BatchFiles\Build.bat'
$Uat = Join-Path $Engine 'Build\BatchFiles\RunUAT.bat'
foreach ($Required in @($Editor,$Build,$Commandlet,$Project)) {
    if (-not (Test-Path -LiteralPath $Required -PathType Leaf)) {
        throw "Missing $Required. Install Unreal Engine 5.9 or specify -EngineRoot."
    }
}
$Version = Get-Content -LiteralPath (Join-Path $Engine 'Build\Build.version') -Raw | ConvertFrom-Json
if ($Version.MajorVersion -ne 5 -or $Version.MinorVersion -ne 9) { throw 'This target expects UE 5.9.x.' }
& $Build RPGEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3
if ($LASTEXITCODE -ne 0) { throw "Editor build failed: $LASTEXITCODE" }
$Material = Join-Path $Root 'Content\Foundry\M_Tide.uasset'
if (-not (Test-Path -LiteralPath $Material)) {
    & $Commandlet $Project -run=pythonscript "-script=$PSScriptRoot\Forge.py" -nullrhi -unattended -nop4 -nosound -stdout
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $Material)) { throw 'Material preparation failed. Check Saved\Logs.' }
}
if ($Package) {
    if (!$Archive) { $Archive = Join-Path $Root 'Dist' }
    $Archive = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Archive)
    & $Build RPG Win64 Shipping "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=3
    if ($LASTEXITCODE -ne 0) { throw "Game build failed: $LASTEXITCODE" }
    & $Uat -WaitForUATMutex BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Shipping -skipbuildeditor -cook -stage -pak -compressed -package -archive "-archivedirectory=$Archive" -nodebuginfo -utf8output -unattended
    if ($LASTEXITCODE -ne 0) { throw "Packaging failed: $LASTEXITCODE" }
}
if ($Launch) {
    Start-Process -FilePath $Editor -ArgumentList ('"{0}" -game -windowed -ResX=1440 -ResY=810' -f $Project)
}
