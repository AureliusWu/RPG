# 烬潮 · 归钟　ASHTIDE

**八海长明　·　v0.3.0　·　Windows x64 单人动作 RPG**

钟殿的灯灭了。你带着一柄归钟长剑，去八片海域取回灯芯。盐港里少了一个名字，枫庭里多了一封没烧掉的信。最后一战时，曾经遇见的旅人会用你替他们做的选择回应你。

[**下载 Unreal Engine 5.9 试玩版**](https://github.com/AureliusWu/RPG/releases/download/v0.3.0/AshTide-UE59-Win64.zip)　·　[轻量预览版](https://github.com/AureliusWu/RPG/releases/download/v0.3.0/AshTide-Win64.zip)　·　[58 秒虚幻实机短片](https://github.com/AureliusWu/RPG/releases/download/v0.3.0/AshTide-Gameplay.mp4)　·　[发行页与校验值](https://github.com/AureliusWu/RPG/releases/tag/v0.3.0)　·　[操作手册](Docs/Play.txt)

完整解压一个 ZIP 即可。推荐版运行 `AshTide-UE59\RPG.exe`，轻量版运行 `AshTide\AshTide.exe`。保留程序旁的文件夹，无需安装编辑器。两版共用玩法，各自保存进度。

![回廊中央的守灯人](Docs/Images/Court.png)

## 第一次出航

1. **在回廊找剑士练习。** WASD 移动，J 轻斩，K 重击。金弧快合拢时按 Shift 弹反，再用重击破防追击。遇到红色热区，按空格翻滚。刚挨打时反击，能夺回血条上浅色的那一段。
2. **先取两枚潮印。** 东西两岸顺序任选。西岸解锁重锤，东岸解锁双刀。在灯火旁按 E 补给和强化。第一印到手后可以找摆渡人下地窖。
3. **在北桥星盘按 E 出海。** 每片海域有两湾，各六处挑战，打通其中五处并击败守门人，即可前进。引灯、巡火、反射弩矢、追猎和机关各有解法。解印时按 K 可以直接迎战守卫。
4. **在地图上选择路线。** M 开绘卷，点击地点标记下一站。脱战后能传到已点亮的灯台。初航灯台左侧有旅人，青色菱形是心愿线索，紫星是无灯猎场。按 B 打开武库，左右换到护符页。
5. **带八枚灯芯回钟殿。** 通关后可以留在本轮补支线、在航图重战海主，或者确认进入下一轮。下一轮保留强化属性和披风解锁。

**想轻松探索**可以在暂停页开启护航，降低所受伤害并显示防御提示。**想挑战更高风险**可以在灯火处立下燃命誓约，受到的伤害和击杀奖励都增加一半。两项都可手动关闭。若对震动或闪光敏感，可在暂停页开启「减弱动态效果」，保留攻击预警，关闭受击时的镜头震动和角色闪光。

![在绯灯枫庭弹反灯蛾姬的火羽](Docs/Images/Duel.png)

## 每一盏灯都有来处

| 海域 | 海主 | 旅人的心愿 | 完成后获得的护符 |
| --- | --- | --- | --- |
| 鲸骨盐港 | 沉锚伯 · 乌岬 | 空舱名单 | 逆浪扣，弹反回血 |
| 绯灯枫庭 | 灯蛾姬 · 朱翎 | 别烧掉那封信 | 火羽签，翻滚后散射 |
| 青苔花坞 | 负春鹿 · 木生 | 第七次春天 | 芽心，更快饮药 |
| 白瓷雪峡 | 裂釉双生 · 皎与晦 | 一杯两影 | 月白釉，减免首次受击 |
| 赤铜风炉 | 铸脊师 · 夔父 | 没有刀刃的铁 | 铜砧，强化重击破防 |
| 雨葬戏台 | 折伞魁 · 千面 | 末场戏票 | 回身面，延长翻滚无敌时间 |
| 风眼星台 | 观星使 · 砾 | 多出来的星 | 坠星仪，扩大归潮范围 |
| 玄潮龙脊 | 吞灯龙 · 玄鳞 | 腹中的灯塔 | 鲸息珠，低血量近战回血 |

每片海域有 20 个落点，包括 3 座灯台、12 处两湾挑战、1 位海主、3 条线索和 1 处猎场。八段新心愿与旧城的摆渡人合计九条支线。每段心愿都有两个答复，青灯在终战恢复生命与体力，紫灯恢复潮息。每次只能装备一枚护符。

| [从北桥选择出海的方向](Docs/Images/Atlas.png) | [初航灯台旁的纸匠阿绫](Docs/Images/Letter.png) |
| --- | --- |
| ![八海航图](Docs/Images/Atlas.png) | ![旅人心愿](Docs/Images/Letter.png) |

## 时长与存档

虚幻 Windows 发行包从标题到结算，实时自动通关用时为**主线 33 分 04 秒，全支线含猎场 51 分 25 秒**。自动操作预先知道路线和机关解法，首次探索、阅读和反复挑战会影响个人用时。详见[验收记录与原始日志](Docs/QA.md)。

| 版本 | 存档 |
| --- | --- |
| UE Windows 版 | `%LOCALAPPDATA%\RPG\Saved\SaveGames\eight-seas.sav` |
| 轻量预览版 | `AshTide\Save\eight-seas.sav` |
| 编辑器独立游戏 | 项目内 `Saved\SaveGames\eight-seas.sav` |

首次未找到新档时，会尝试读取同目录的旧档 `voyage.sav`，原文件保留。旧版已通关角色可从北桥出海。每版各一个活动存档。更换目录前请关闭游戏，保留原件并复制存档。重开旅程和下一轮都有确认页。

## 从源码构建

UE 5.9 工程随附顶点色材质、插画和音频。本机验证工具链为 UE 5.9.0、MSVC 14.44、Windows SDK 10.0.26100.0 与 .NET Framework SDK 4.8.1。需要 Visual Studio 的 C++ 游戏开发工具。引擎位置默认取 `UE_ROOT`、仓库同级的 `UE_5.9` 或 Epic 安装记录。

```powershell
.\Tools\BuildUE.ps1 -Launch
.\Tools\BuildUE.ps1 -Package -Archive .\Dist
.\Tools\BuildPreview.cmd
.\Tools\CheckVoyage.cmd
.\Intermediate\Voyage\routecheck.exe main 60
.\Intermediate\Voyage\routecheck.exe all 60
python .\Tools\PackageWindows.py ..\Deliveries\v0.3.0
```

打包脚本需要 Python 3.10 或更新版本，输出目录须为新目录。UE 工程以引擎的 Entry 空关卡启动，GameMode 根据八份手工布局生成关卡、桥、碰撞和角色。进入游戏后才能看到实际场景。轻量版用 Direct3D 11 和 XAudio2 运行相同的 C++ 逻辑。

| 目录 | 内容 |
| --- | --- |
| `Source/RPG/Core` | 战斗、地图、解谜、任务、存档及输入回放 |
| `Source/RPG/Art` | 角色网格、动作、武器、地标、场地与预警 |
| `Source/RPG/UI` | 菜单、绘卷、任务簿和战斗界面 |
| `Source/RPG/Sea*` | 虚幻相机、场景、Slate、音频与离线验证 |
| `tests`、`Tools` | 路线验证、手柄与音频检查、独立预览和打包 |

试玩版免费，无付费解锁、广告或联网进度。详见[制作记录](Docs/Art.md)和[后续发行计划](Docs/Release.md)。
