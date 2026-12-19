# 烬潮 · 归钟  /  ASHTIDE

在退不去的潮水中，最后一座钟殿还亮着灯。夺回东西两岸的潮印，穿过北桥，给溺冠王敲响最后一声钟。

这是面向 Windows 的单人 3D 类魂动作 RPG 首章原型。UE 5.9 工程和 Windows 独立试玩程序共用 C++ 战斗、场景、角色动画、界面布局和存档格式。两者使用各自的渲染、声音、输入和存档目录。

## UE 5.9 打包版

首选本机项目下的 `Dist\Windows\RPG.exe`。如使用压缩包，完整解压后启动 `RPG.exe`，保留旁边的 Engine 和 RPG 文件夹。无需打开编辑器。存档默认在 `%LOCALAPPDATA%\RPG\Saved\SaveGames\voyage.sav`。测试时可用命令行 `-UserDir="绝对路径"` 隔离存档。

## 试玩

本机构建完成后，运行 `Preview\AshTide.exe`。分发包需要先完整解压，保留 Content 目录。独立试玩使用 Direct3D 11 和 XAudio2，不需要安装 Unreal Editor。请看[操作说明](Docs/Play.txt)。

- 回廊中央的剑士适合练弹反。金色光弧快要合拢时按 Shift，破防后按 K。
- M 打开地图和支线记录。取得任一潮印后，拜访回廊西南角的摆渡人，挑战潮骨地窖三波敌人。归海增加一瓶药，铸锋让轻斩三连击释放潮刃。两条路线有不同的结尾。
- B 进入武库。归钟长剑强化弹反后的追击，霜墓重锤易于破防，烬羽双刀在连段结束时恢复体力。XInput 手柄按视图键和 Y 可使用地图和武库。
- 西岸重锤可选重击强化或弹反回血，东岸弓手可选快速蓄能或快速回体。
- 归潮在潮息满后可用。它能清除身边的弹幕。第二阶段的红潮无法弹反。
- 灯火处可消费余烬强化属性。燃命誓约允许用更高的风险加快养成，立誓击败最终首领可解锁月白披风。
- 阵亡后前往遗烬位置取回未消费的余烬，途中再次阵亡会丢失上一次的遗烬。普通守卫会在休整或读档时复活。
- 单存档。独立试玩保存在 `Preview\Save\voyage.sav`，编辑器运行保存在 `Saved\SaveGames\voyage.sav`。关闭程序后可复制文件迁移，保留旧档备份。

## Unreal Engine 5.9

需要 [Unreal Engine 5.9](https://www.unrealengine.com/download)、MSVC x64 游戏开发工具、Windows SDK 和 .NET Framework SDK。已通过本机 UE 5.9.0、MSVC 14.44、Windows SDK 10.0.26100.0 和 .NET Framework SDK 4.8.1 头文件及链接库完成编译。源代码包内已包含双面顶点色材质。下方脚本自动编译 RPGEditor，仅当缺少材质时调用 Unreal Python 生成。

```powershell
.\Tools\BuildUE.ps1 -EngineRoot 'H:\CodexAI\UE_5.9' -Launch
```

可省略路径并使用同级 UE_5.9 目录、UE_ROOT 环境变量或 Epic 注册的 5.9 安装目录。运行 `-Package` 可调用 UAT，将 Win64 Shipping 版本写入 Dist。地图使用引擎的空白 Entry 入口，关卡和角色在游戏开始时由 GameMode 创建。在编辑器中请选独立游戏模式查看，编辑状态下空场景是预期行为。请先跑一次脚本生成材质，再双击 RPG.uproject。

## 本地验证

在开发者命令行里运行以下命令，可独立编译试玩版和无图形测试。

```bat
Tools\BuildPreview.cmd
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /W4 /WX /MP tests\Route.cpp Source\RPG\Core\*.cpp /FoIntermediate\Preview\ /Fe:Intermediate\Preview\routecheck.exe
Intermediate\Preview\routecheck.exe
```

测试在 30、60、120 和 144 Hz 下从标题出发，以模拟输入完成路线。另有两条经过地窖的通关测试，覆盖两种奖励。其他用例覆盖弹反箭矢、翻滚、休整、遗烬、誓约、解锁和坏档。`tests/PadTest.cpp` 可单独编译，模拟手柄输入。独立程序加 `--capture` 参数可在当前目录输出固定状态的渲染检查图，不改玩家存档。UE 编辑器的运行结果需单独验证。

## 目录

| 文件夹 | 职责 |
| --- | --- |
| Source/RPG/Core | 战斗、敌人行为、地图碰撞、经济、存档 |
| Source/RPG/Art | 模型、程序化关节动画、建筑、海面、武器和特效 |
| Source/RPG/UI | 菜单、战斗 HUD 和提示布局 |
| Source/RPG/Sea* | UE 的 GameMode、相机、网格、Slate 界面和音频适配 |
| Content | 原创插画、音效和合成脚本 |
| Tools/Preview | Win32 独立试玩和截图工具 |
| Docs | [标题画制作记录](Docs/Art.md)与[商业化和测试建议](Docs/Release.md) |

当前为单章原型。没有联网游戏、支付系统、平台成就或付费解锁。正式发行前请按[验收记录](Docs/QA.md)和[发行建议](Docs/Release.md)继续测试。
