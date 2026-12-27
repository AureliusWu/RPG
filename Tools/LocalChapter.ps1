# Builds a local convenience launcher outside the distribution. Supply the
# ASH5 profile recorded by tests/Crossing.inl in the v0.3.0 checkout.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Package,[Parameter(Mandatory)][string]$Victory,
      [string]$City, [string]$Terminal)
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
if ($City -or $Terminal) {
    if (!$City -or !$Terminal) { throw 'Supply both optional arrival records.' }
    foreach ($Pair in @(@($City,5), @($Terminal,12))) {
        $Arrival = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $Pair[0]).Path)
        if ($Arrival.Length -gt 4096 -or $Arrival -notmatch '^ASH(?:[6-9]|1[0-4]) .* BELLS (\d+) .* END$' -or
            [int]$Matches[1] -ne [int]$Pair[1]) { throw "Unexpected arrival slot for $($Pair[1])." }
    }
}
New-Item -ItemType Directory -Path $SlotDirectory|Out-Null
Copy-Item -LiteralPath $Source -Destination (Join-Path $SlotDirectory 'eight-seas.sav')
if ($City) {
    Copy-Item -LiteralPath $City -Destination (Join-Path $SlotDirectory 'bell-02.sav')
    Copy-Item -LiteralPath $Terminal -Destination (Join-Path $SlotDirectory 'bell-03.sav')
}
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
两个发行 ZIP 均不含此入口和示例档。分享游戏时请使用发行页，勿分享已有游玩进度的 LocalChapter 目录。
'@
if ($City) {
    $Guide = $Guide.Replace('首次进入后选继续，按默认选项前往鲸骨盐港，再下船。','在标题页先用左右键选择存档，再选“继续”。默认选中最近写入的档位。')
    $Guide += [Environment]::NewLine + @'

想直接进入新篇章，选一号位并按默认选项前往鲸骨盐港。以下两个档位来自新游戏输入记录。
二号位在击败收锚人后抵达水面之下。可自由选择旅人的去向，补做早期委托。
三号位从涨潮总站开始。已完成八海回访并收到三封回信。登船后可去镜海、无名港或钟庭。
'@
}
[IO.File]::WriteAllText((Join-Path $Root '章节入口说明.txt'),$Guide,[Text.UTF8Encoding]::new($true))
