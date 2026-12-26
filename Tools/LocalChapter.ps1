# Builds a local convenience launcher outside the distribution. Supply the
# ASH5 profile recorded by tests/Crossing.inl in the v0.3.0 checkout.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Package,[Parameter(Mandatory)][string]$Victory)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Package).Path
$Source=(Resolve-Path -LiteralPath $Victory).Path
$Binary=Join-Path $Root 'AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe'
if (!(Test-Path -LiteralPath $Binary -PathType Leaf)) {throw 'No Shipping executable'}
$Data = [IO.File]::ReadAllText($Source)
if ($Data.Length -gt 2048 -or $Data -notmatch '^ASH5 1 3 [0-9 .-]+(STEADY )?END$' -or $Data.Split(' ')[16] -ne '1') {throw 'Expected the demo test victory file'}
$SlotDirectory=Join-Path $Root 'LocalChapter\Saved\SaveGames'
$Shortcut=Join-Path $Root '从第十七声钟开始.cmd'
if ((Test-Path -LiteralPath $SlotDirectory) -or (Test-Path -LiteralPath $Shortcut)) {throw 'Already prepared. The game may be in progress.'}
New-Item -ItemType Directory -Path $SlotDirectory|Out-Null
Copy-Item -LiteralPath $Source -Destination (Join-Path $SlotDirectory 'eight-seas.sav')
$Launcher=@'
@echo off
setlocal
cd /d "%~dp0"
if not exist "LocalChapter\Saved\SaveGames\eight-seas.sav" exit /b 2
start "" "%~dp0AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe" -UserDir="%~dp0LocalChapter"
'@
[IO.File]::WriteAllText($Shortcut,$Launcher.Replace([string][char]13,'').Replace([string][char]10,[Environment]::NewLine)+[Environment]::NewLine,[Text.Encoding]::ASCII)
$Guide=@'
【仅限本机的章节试玩入口】

双击“从第十七声钟开始.cmd”。首次进入后选继续，按默认选项前往鲸骨盐港，再下船。
一号位从 v0.3.0 测试程序正常走完八海生成的通关档开始，继承技能、装备和心愿。
此入口的进度写入旁边的 LocalChapter\Saved\SaveGames，不使用日常游戏目录。
再次启动这个脚本即可继续。请保留整个 LocalChapter 目录。
想从头玩，直接打开 AshTide-UE59\RPG.exe 并选空存档。
两个 ZIP 都不包括此入口和测试档。请勿公开分发完整游戏。
'@
[IO.File]::WriteAllText((Join-Path $Root '章节入口说明.txt'),$Guide,[Text.UTF8Encoding]::new($true))
