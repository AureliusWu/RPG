# Extract optional local practice slots from an ordinary full-route input
# recording, never from a player's profile or an edited state.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Package,[Parameter(Mandatory)][string]$Replay,[switch]$Watch,[switch]$Deck,[switch]$Tales,[switch]$Trains)
if (([int]$Watch.IsPresent + [int]$Deck.IsPresent + [int]$Tales.IsPresent + [int]$Trains.IsPresent) -gt 1) {throw 'Choose only one set of practice slots.'}
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Package).Path
$Source=(Resolve-Path -LiteralPath $Replay).Path
$Checker=Join-Path (Split-Path $PSScriptRoot -Parent) 'Intermediate\Voyage\routecheck.exe'
$Binary=Join-Path $Root 'AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe'
$Folder=if($Trains){'LocalTrains'} elseif($Tales){'LocalTales'} elseif ($Deck){'LocalDeck'} elseif ($Watch) {'LocalNight'} else {'LocalWells'}
$Entry=if($Trains){'从天尽夜车开始.cmd'} elseif($Tales){'从海主旧梦开始.cmd'} elseif ($Deck){'从候鸟号开始.cmd'} elseif ($Watch) {'从借影灯塔开始.cmd'} else {'从灯下遗迹开始.cmd'}
$Saves=Join-Path $Root ($Folder+'\Saved\SaveGames')
$Shortcut=Join-Path $Root $Entry
if (!(Test-Path -LiteralPath $Binary -PathType Leaf)) {throw 'No Shipping executable'}
if ((Test-Path -LiteralPath $Saves) -or (Test-Path -LiteralPath $Shortcut)) {throw 'Already prepared. Preserve this profile.'}
$TestSlots=if ($Trains) {'rail-0','rail-4','rail-6'} elseif ($Tales) {'tale-1','tale-6','tale-8'} elseif ($Deck) {'deck-0','deck-4','deck-8'} elseif ($Watch) {'dusk','night-3','night-6'} else {'well-1','well-4','well-8'}
$Work=(New-Item -ItemType Directory -Path (Join-Path (Split-Path $Checker -Parent) ('Wells-'+[guid]::NewGuid().ToString('N')))).FullName
for($i=0;$i -lt 3;$i++){
    $Name='bell-0'+($i+1)+'.sav'
    Push-Location -LiteralPath $Work
    try {
        & $Checker waypoint $Source $TestSlots[$i] $Name
        if ($LASTEXITCODE -ne 0) { throw 'Route did not reach the requested checkpoint.' }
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
$Command=$Command.Replace('LocalWells',$Folder)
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
$Name='遗迹入口说明.txt'
if($Watch){
    $Name='守夜入口说明.txt'
    $Note=@'
《烬潮 · 归钟》    借影灯塔

双击“从借影灯塔开始.cmd”，标题页用左右键选择示例档，按回车继续旅途。
靠近灯台左手边的青灯，按 E 换乘，在右列最下方选“借影灯塔 / 守夜”。
三个存档都来自一条从头开始的输入记录，已经打完钟庭终战。

一号位    第一夜    借火堤。先站进一枚灯印，按 E，把影子留在这里。
                    自己跑进另一枚灯印，等灯线变成金色，按 J 一起出刀。
二号位    第三夜    潮线织坊。让灯线穿过红结，再挥刀。先前两夜已解锁风暴。
三号位    第六夜    鲸背上的灯塔。钟声响起时远离红线，鲸腹上锁后先解赤索。

守夜航图可用左右键试不同的武器，用 M 更换灯芯，已通过的夜晚可用 K 开启风暴。
进入关卡后用 M 查看手册。普通难度失手可从本更重试，风暴从初更重新开始。
只保存已完成的夜晚、最佳时间和灯的选择。离开时装备、余烬和药剂都会还原。
结尾选灯后回到航图，按 Esc 离开，再退出换乘菜单，走到安静的地方看它跟着你。

本入口独立保存在 LocalNight\Saved\SaveGames。再次从这里启动可继续，不会覆盖日常存档。
本地体验入口和示例档仅供内测，不在两个 ZIP 内。
'@
}
if ($Deck) {
    $Name='候鸟号入口说明.txt'
    $Note=@'
双击“从候鸟号开始.cmd”，进入后用左右键选择存档。三份进度均来自自动按键通关录像。
一号位和二号位在八海的灯台旁。直接按 E 休整，再按 M 登船。一号位可先建补帆台，二号位已修建四间。
三号位在第十七声钟的灯台，八间舱已完成精制。往右上走到暖色灯旁按 E，按 M 登船。
在船上再按一次 M 选舱，按 Enter 到柜台，按 E 查看。第一间建好后伙伴会主动随行。
Esc 离开柜台，回到甲板再按 Esc 返回灯火。切回日常档请关闭游戏并直接启动 RPG.exe。
本入口的进度只保存在旁边的 LocalDeck\Saved\SaveGames 中。示例档不在发行 ZIP 内。
'@
}
if ($Tales) {
    $Name='旧梦入口说明.txt'
    $Note=@'
双击“从海主旧梦开始.cmd”，标题画面按左右键选档。三份进度分别在盐港、戏台、龙脊的海门灯台。
按 E 休整，按 K 照镜，确认进入海主的往事。白环表示出招位置，金环是需要触及的目标。
在旧街按 M 选路。刃路多得一瓶药，巧路延长破印后敌人的硬直，可两条都走。也可以去第八处找信物。
按 Esc 最后一项返回海门，镜中进度独立保留。击败该海海主后，可在武库左页装备相应身躯。
此入口只使用旁边的 LocalTales\Saved\SaveGames 存档，每份进度均从正常输入回放中取得。
'@
}
if ($Trains) {
    $Name='夜车入口说明.txt'
    $Note=@'
双击“从天尽夜车开始.cmd”，在标题画面用左右键选档。按回车继续，再按回车上车。
一号位在“沉在水里的站台”。按 E 跃到北车，捡起左端的粉笔盒，踩亮灯后向右走。
二号位在“昨天开来的车”。小心暗房的底片，留影客会把你的站位印到另一班车上。
三号位在“天尽线”。试着在横梁扫到之前一瞬跃轨，让追兵替你吃下这一击。
每站五节车厢，每趟车四站。金色行李可以选择不拿。落下的行李可以捡回。
按 M 看手册，按 Esc 可重试或下车。托运全部四件后可领取纪念章。重玩不重复发放奖励。
本入口从完整游戏的正常按键记录提取，存档只在 LocalTrains\Saved\SaveGames 内。日常游玩请从 RPG.exe 启动。
'@
}
[IO.File]::WriteAllText((Join-Path $Root $Name),$Note,[Text.UTF8Encoding]::new($true))
