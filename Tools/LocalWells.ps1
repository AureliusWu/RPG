# Extract optional local practice slots from an ordinary full-route input
# recording, never from a player's profile or an edited state.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Package,[Parameter(Mandatory)][string]$Replay)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Package).Path
$Source=(Resolve-Path -LiteralPath $Replay).Path
$Checker=Join-Path (Split-Path $PSScriptRoot -Parent) 'Intermediate\Voyage\routecheck.exe'
$Binary=Join-Path $Root 'AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe'
$Saves=Join-Path $Root 'LocalWells\Saved\SaveGames'
$Shortcut=Join-Path $Root '从灯下遗迹开始.cmd'
if (!(Test-Path -LiteralPath $Binary -PathType Leaf)) {throw 'No Shipping executable'}
if ((Test-Path -LiteralPath $Saves) -or (Test-Path -LiteralPath $Shortcut)) {throw 'Already prepared. Preserve this profile.'}
$TestSlots=@(1,4,8)
$Work=(New-Item -ItemType Directory -Path (Join-Path (Split-Path $Checker -Parent) ('Wells-'+[guid]::NewGuid().ToString('N')))).FullName
for($i=0;$i -lt 3;$i++){
    $Name='bell-0'+($i+1)+'.sav'
    Push-Location -LiteralPath $Work
    try {
        & $Checker waypoint $Source ('well-'+$TestSlots[$i]) $Name
        if ($LASTEXITCODE -ne 0) { throw 'Route did not reach the requested vault.' }
    } finally {
        Pop-Location
    }
}
New-Item -ItemType Directory -Path $Saves|Out-Null
for($i=3;$i -gt 0;$i--){
    $Name='bell-0'+$i+'.sav'
    $Slot=Join-Path $Saves $Name
    $From=Join-Path $Work $Name
    [IO.File]::Copy($From,$Slot,$false)
    if ((Get-FileHash -LiteralPath $From).Hash -ne (Get-FileHash -LiteralPath $Slot).Hash) {throw 'Practice profile mismatch'}
    [IO.File]::SetLastWriteTimeUtc($Slot,[datetime]::UtcNow.AddSeconds(-10*$i))
}
$Scratch=(Resolve-Path -LiteralPath $Work).ProviderPath
if ((Split-Path -LiteralPath $Scratch) -ne (Split-Path $Checker -Parent) -or
        (Split-Path -Path $Scratch -Leaf) -notmatch '^Wells-[0-9a-f]{32}$') {throw 'Unknown temporary folder.'}
foreach ($i in 1..3) {
    $File=(Resolve-Path -LiteralPath (Join-Path $Scratch ('bell-0'+$i+'.sav'))).ProviderPath
    if ((Split-Path -LiteralPath $File) -ne $Scratch) {throw 'Unexpected practice file.'}
    Remove-Item -LiteralPath $File
}
if (@(Get-ChildItem -LiteralPath $Scratch -Force).Count -eq 0) {Remove-Item -LiteralPath $Scratch}
$Command=@'
@echo off
cd /d "%~dp0"
start "" "%~dp0AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe" -UserDir="%~dp0LocalWells"
'@
[IO.File]::WriteAllText($Shortcut,$Command.Replace([string][char]13,'').Replace([string][char]10,[Environment]::NewLine)+[Environment]::NewLine,[Text.Encoding]::ASCII)
$Note=@'
双击“从灯下遗迹开始.cmd”，在标题页用左右键选择存档，再按回车继续。
这三个存档来自同一趟从头开始的旅途，分别停在第一、第四和第八片海的井下灯火。

一号位  负重者的盐井    踩上绞盘旁的光圈，按 E 飞渡。半空轻击，落地震敌。
二号位  瓷窑倒井        踩住金印后按 E 转动镜面，让白影压住另一侧。
三号位  黑鲸的梦        追上两道心跳，逼近守灯者内圈，躲过第二道鲸浪。

按 M 在地形图上查看路径、更换已学刻印或返回地面。未完成的考验会封住出口。
这个入口独立保存到 LocalWells\Saved\SaveGames。下次从这里启动可继续，不会覆盖日常存档。
本地体验入口和示例档仅供内测，不在两个 ZIP 内。
'@
[IO.File]::WriteAllText((Join-Path $Root '遗迹入口说明.txt'),$Note,[Text.UTF8Encoding]::new($true))
