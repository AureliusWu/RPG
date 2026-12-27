# 从源码到 Windows 发行包

在仓库根目录打开 PowerShell 7。主程序用 Unreal Engine 5.9、MSVC x64 和 Windows SDK。发行构建机使用 UE 5.9.0、Visual Studio C++ 工具集 14.44、Windows SDK 10.0.26100.0。另备 Python 3.11 或以上。两个客户端共用 `Source/RPG/Core`、`Art`、`UI` 与 `Content` 下的采样和插画。只构建轻量版时无需安装 UE。

## 构建与校验

在全新检出目录执行。以下命令为每次运行分配不同的产物目录。默认在仓库同级找 `UE_5.9`，也可指定 `-EngineRoot`。打包所需的 48 个 PCM、8 张插图、程序图标和材质已入库。材质缺失时 `BuildUE.ps1` 可调用编辑器脚本重建。

```powershell
$ErrorActionPreference = 'Stop'
$out = (New-Item -ItemType Directory -Path (Join-Path $PWD ('Dist/test-' + (Get-Date -Format yyyyMMdd-HHmmss)))).FullName
$client = Join-Path $out 'WindowsBuild'
$native = Join-Path $out 'NativeBuild'
$package = Join-Path $out 'v1.0.0'
$unzip = Join-Path $out 'Unpacked'
.\Tools\BuildUE.ps1 -Package -Archive $client
.\Tools\BuildPreview.cmd $native
if ($LASTEXITCODE) { throw 'Native build failed' }
.\Tools\CheckAudio.cmd "$native\Content\Audio\samples"
if ($LASTEXITCODE) { throw 'PCM check failed' }
python -B .\Tools\PackageWindows.py $package --cooked "$client\Windows" --preview $native
if ($LASTEXITCODE) { throw 'Packaging failed' }
python -B .\Tools\VerifyArchive.py $package $unzip
if ($LASTEXITCODE) { throw 'Archive verification failed' }
```

`PackageWindows.py` 对比本次 Shipping 可执行文件及打包清单，检查轻量版资源，排除存档、符号和临时文件。它生成两个独立产品目录、两个 ZIP 和只含这两个 ZIP 的 `SHA256SUMS.txt`。`VerifyArchive.py` 还会将 ZIP 解到新目录，核对所有文件的名称、大小和 SHA-256。请在第一次玩之前执行，轻量版会在可执行文件旁建档。

## 复现通关与故障恢复

```powershell
.\Tools\CheckVoyage.cmd
if ($LASTEXITCODE) { throw 'Core regression failed' }
$results = Join-Path $out 'Routes'
.\Tools\VerifyRoutes.ps1 -Results $results -Record -Extra
$check = '.\Intermediate\Voyage\routecheck.exe'
python -B .\Tools\CompareSteel.py $results "$results\steel.csv"
python -B .\Tools\CompareFaces.py $results
foreach ($route in 'main','study','dream','rain') {
    $base = Join-Path $results $route
    & $check inspect "$base.replay" > "$base.csv"
    if ($LASTEXITCODE) { throw "Trace failed $route" }
    python -B .\Tools\FrameList.py "$base.csv"
    python -B .\Tools\RouteTimes.py "$base.csv" "$base-times.csv"
}
```

`CheckVoyage.cmd` 检查存档格式、判定、操作和前段路线，另编译手柄映射测试。`VerifyRoutes.ps1` 在指定新目录中模拟中断写入，运行 69 条路线并为其中 16 条记录控制输入。每次运行按步比对状态。位置、装备、生命及任务都由实际游戏逻辑推进。详细 CSV 和回放占用数 GB，不要放进交付目录。

| 记录名 | 路线 |
| --- | --- |
| main | 从标题开始，经过八海、钟殿、船坞和钟城，走完一条终曲 |
| study | 先故意落败，回看并接手练习，带着真实的死亡记录继续 |
| dream | 补齐心愿、猎场、旧梦、船舱、灯下遗迹、旗帜、行李和普通守夜，走第一条终曲 |
| rain | 换一批答复和终曲，加入风暴守夜 |

在安装了 MSVC AddressSanitizer 组件的环境中，还可检查摄像机、三角面、界面文字和视口。它对每条记录执行每次输入，在模式与地点变化、指定间隔和结束时检查画面构造。

```powershell
$env:ASHTIDE_ASAN='1'
.\Tools\CheckLandscape.cmd "$results\main.replay" "$results\study.replay" "$results\dream.replay" "$results\rain.replay"
if ($LASTEXITCODE) { throw 'Scene checks failed' }
```

## 从解压的虚幻版运行

```powershell
$game = Join-Path $unzip 'AshTide-UE59\RPG.exe'
$base = @{GameExe=$game; Work=(Join-Path $out 'Proof'); Width=1920; Height=1080}
.\Tools\VerifyWindows.ps1 @base -Replay "$results\main.replay" -Quick -WithAudio
foreach ($clip in @(@{Focus=160170;Span=3900},@{Focus=164170;Span=4800})) {
    foreach ($cap in 30,60,120) {
        .\Tools\VerifyWindows.ps1 @base @clip -Replay "$results\main.replay" -WithAudio -Fps $cap
    }
    .\Tools\VerifyWindows.ps1 -GameExe $game -Work "$out\Proof" -Replay "$results\main.replay" -WithAudio -Fps 60 -Width 3440 -Height 1440 @clip
}
.\Tools\VerifyWindows.ps1 @base -Replay "$results\dream.replay" -FrameList "$results\dream-quick.txt"
foreach ($route in 'main','dream') {
    .\Tools\VerifyWindows.ps1 @base -Replay "$results\$route.replay" -Fps 60 -WithAudio
}
```

每次调用创建独立的 `-UserDir`，从空旅程开始。进度和终局结果写入这个目录的 `Saved/VoyageProof/proof.log`。验证模式要求显式的隔离目录和无人值守，默认离屏渲染，跳过正式档的导入和写入。

- 第一组 `-Focus` 片段复现封港堤的收锚人战斗，第二组单独复现水面之下的六次切潮。另可用 `-Focus 169485 -Span 8620` 复查过渡场景。要复测整个加速集，对每个 `.replay` 依次执行上面的 `-Quick -WithAudio`。
- 不传加速参数会按单调时钟投递控制输入，显示帧和输入步数可以不同。`-Fps` 设定渲染上限。完整实时测试需要数小时。
- `-WithAudio` 让 UE 离线渲染主混音，检查信号和时钟。这不依赖扬声器，也不录制麦克风或桌面声音。
- `-Quick` 合并相邻步骤的渲染。`-Focus` 和 `-Span` 仅在选段内按墙钟运行。`-FrameList` 会在列出的输入号取无损 PNG。截图和加速期间的耗时不用于评估正常帧率。
- 不要把回放、测试用档和构建日志提交进仓库。

## 用独立桌面的游戏窗口复测

Windows 下可以将同一份输入送入正常的游戏窗口，比较窗口呈现和离屏渲染。先编译测试程序，再传入解压目录下的 Shipping 本体。测试程序创建独立的 Windows 桌面，核对窗口可见性和客户区尺寸。运行期间不会切换你正在使用的桌面。测量仍然取游戏更新之间的间隔，未测量显示器输出延迟。

```powershell
.\Tools\BuildWindowRoute.cmd
if ($LASTEXITCODE) { throw 'Window test build failed' }
$binary = Join-Path $unzip 'AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe'
$window = @{GameExe=$binary; Work=(Join-Path $out 'WindowRoute'); Width=1920; Height=1080; Fps=60; IsolatedWindow=$true; WithAudio=$true}
.\Tools\VerifyWindows.ps1 @window -Replay "$results\main.replay" -Focus 0 -Span 93600
.\Tools\VerifyWindows.ps1 @window -Replay "$results\dream.replay" -Focus 423600 -Span 6000
foreach ($route in 'main','dream') {
    .\Tools\VerifyWindows.ps1 @window -Replay "$results\$route.replay"
}
```

第一段从标题开始运行 26 分钟。第二段复测无针表楼 100 秒。最后两次从头走完整条路线。可以从参数表去掉 `IsolatedWindow`，对相同输入运行默认的离屏测试。需要复测个别慢帧时，可在对应记录里找 `HITCH` 的输入号，从它前面约 360 步开始，选取 900 步。每次回放结束时最多逐条写出 256 个超过 50 毫秒的间隔，分类统计覆盖整个计时区间。

## 在 Windows 私有桌面操作两个客户端

需要含 v0.3.0 历史的 Git 克隆。`LegacyVictory.ps1` 在新目录中导出固定提交的旧测试程序，增加一处输出，让八海全支线自动操作在验证胜利时留下 `victory.test`。不要提供私人存档。下列各测试会新建隔离目录，向自己启动的进程发送窗口消息。测试进程不会切换用户正在使用的桌面。

```powershell
$legacy = Join-Path $out 'Legacy'
.\Tools\LegacyVictory.ps1 -Output $legacy
$old = Join-Path $legacy 'victory.test'
$binary = Join-Path $unzip 'AshTide-UE59\RPG\Binaries\Win64\RPG-Win64-Shipping.exe'
foreach ($item in @(@('all','5'),@('all','night-6'),@('dream','tale-1'),@('dream','rail-0'))) {
    & $check waypoint "$results\$($item[0]).replay" $item[1] "$out\$($item[1]).test"
    if ($LASTEXITCODE) { throw 'No matching stop' }
}
.\Tools\CheckInput.cmd $binary $old "$out\中文 验收\正常旅程" extended "$out\night-6.test" "$out\tale-1.test" "$out\rail-0.test"
if ($LASTEXITCODE) { throw 'Windows route input failed' }
.\Tools\CheckInput.cmd $binary $old "$out\中文 验收\异常恢复" recovery "$out\5.test"
if ($LASTEXITCODE) { throw 'Windows recovery failed' }
.\Tools\CheckPreview.cmd "$unzip\AshTide" $old "$out\中文 验收\轻量版"
if ($LASTEXITCODE) { throw 'Native input failed' }
```

`extended` 覆盖从旧通关页下船、涨落潮、换锋、伙伴、夜车和战败回看等场景。`recovery` 在三个测试档中分别制造坏主档、无有效备份的档位和仅剩写入暂存文件的情况，再次启动检查恢复结果。窗口输入测试依赖真实时间和分辨率，适合在没有其他重负载的机器上单独运行。

## 还原实机短片

从上面的 `dream` 和 `study` 详细 CSV 生成。额外依赖 NumPy、带 drawtext 和 libx264 的 FFmpeg、Windows 微软雅黑。片尾有标题定格和文字，音乐及事件提示在剪辑时重新混合。

```powershell
$reel = Join-Path $out 'Reel'
python -B .\Tools\ReleaseFilm.py prepare $results $reel
$dirs = @{}
foreach ($route in 'dream','study') {
    $capture = Join-Path $reel $route
    .\Tools\VerifyWindows.ps1 -GameExe $game -Width 1920 -Replay "$results\$route.replay" -Work $capture -FrameList "$reel\$route.txt"
    $dirs[$route] = (Get-ChildItem $capture -Filter proof.log -Recurse | Select-Object -First 1).Directory.FullName
}
python -B .\Tools\ReleaseFilm.py render $reel $dirs.dream $dirs.study "$reel\AshTide-v1.0.0-Gameplay.mp4"
```

## 还原 24 张实机图集

`Tools/Gallery/Build.py` 使用 Python 标准库。短片的 `prepare` 跑完后，在截图前生成一份合并取景表，还能用同一次抓取生成短片。这里的 `$dirs` 使用下面两次抓取的位置。打包前会检查图片头和哈希，确保 24 张都是不同的原始 1920×1080 PNG。离线查看时解压图集，在浏览器里打开 `index.html`，也可直接查看 `Pictures` 文件夹。

```powershell
python -B .\Tools\Gallery\Build.py plan $results $reel
$dirs = @{}
foreach ($route in 'dream','study') {
    $gallery = Join-Path $reel "gallery-$route"
    .\Tools\VerifyWindows.ps1 -GameExe $game -Width 1920 -Replay "$results\$route.replay" -Work $gallery -FrameList "$reel\$route-gallery.txt"
    $dirs[$route] = (Get-ChildItem $gallery -Filter proof.log -Recurse | Select-Object -First 1).Directory.FullName
}
python -B .\Tools\Gallery\Build.py pack $results $dirs.dream $dirs.study "$out\Gallery" "$out\AshTide-v1.0.0-Screenshots.zip"
```
