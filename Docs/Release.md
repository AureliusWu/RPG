# 《烬潮 · 归钟》v1.0.0 发行说明

空船回到盐港时，修船匠沛记得你上次的回答。船头的刻字能让人认出领航船，替学徒领回的工钱会留下收据。即便从来没见过沛，仍可以循着船板下面的敲击声走进去。

## 选择下载

| 版本 | 入口 | 内容 |
| --- | --- | --- |
| [v1.0.0 虚幻版](https://github.com/AureliusWu/RPG/releases/download/v1.0.0/AshTide-UE59-v1.0.0-Win64.zip) | `AshTide-UE59\RPG.exe` | UE 5.9 Win64 Shipping，完整游戏 |
| [v1.0.0 轻量版](https://github.com/AureliusWu/RPG/releases/download/v1.0.0/AshTide-v1.0.0-Win64.zip) | `AshTide\AshTide.exe` | Direct3D 11，独立渲染与存档，玩法和故事相同 |
| [v0.3.0 八海长明](https://github.com/AureliusWu/RPG/releases/tag/v0.3.0) | 历史发行页 | 免费试玩，包含回廊、八海和钟殿 |
| [v0.2.0 首章试玩](https://github.com/AureliusWu/RPG/releases/tag/v0.2.0) | 历史发行页 | 早期首章 |

下载其中一个游戏 ZIP，解压后双击程序。请保留同级目录。GitHub 自动生成的 Source code 压缩包用于编译，不含上述程序。

v1.0.0 在 GitHub 提供完整的离线单人旅程。无需登录、付费解锁或连接服务器。既有试玩包保持原样。没有商店 SDK、广告、内购或自动上传游玩数据的功能。商店上架、定价以及后续付费内容尚未安排。

## 先把旅程接回来

关闭旧程序，备份整个存档目录。新版解压到新文件夹。虚幻版在同一 Windows 账户下通常能找到旧进度，轻量版需要把旧 `Save` 的副本放到新程序旁。首次进入时可切换到一号位查看。继续并保存后生成 `bell-01.sav`，旧文件保留。已有多个新档会默认选择最近写入的一个。

通关后可以在钟殿进入新篇章，也可以在鲸骨盐港的初航灯台往南找船。想先练习就到试剑场，未解锁的武器也可以试。开下一周目前请确认这一轮的心愿和回信已经看完。

## 给第一次敲钟的人

1. 在安全的码头看一眼水痕和两边的浮标，再按 E。走前看看哪一边浮起了船，哪一边露出了木板。第一次从背面放下的捷径会留给下一次重试。
2. 收锚人拖链时，留意锚头和自己之间有没有礁石或浮船。手里的引潮枪弹反成功后，轻击会把小敌人拖近，重击能借力向大敌人突进。
3. 错过弹反而倒下时，有回看提示就按 M，选中命中前一刻再按 K。只练这一招就可以退出。正式旅途里的死亡和遗烬仍在原处。
4. 立体走马灯、旧梦、舱室、远航和借影灯塔都可以留到以后。暂停按 K 翻归航簿，回来的时候它会提示这一程接着做什么。

[更新日志](Changelog.txt) · [操作手册](Play.txt) · [迁移和恢复](Migration.txt) · [实机短片](https://github.com/AureliusWu/RPG/releases/download/v1.0.0/AshTide-v1.0.0-Gameplay.mp4) · [24 张实机图集](https://github.com/AureliusWu/RPG/releases/download/v1.0.0/AshTide-v1.0.0-Screenshots.zip) · [测试数据](QA.md)

图集 ZIP 解压后可打开 `AshTide-Gallery/index.html`。按左右键翻页，按 Home 或 End 到首尾，点击「看原图」可放大查看。也可直接浏览 `Pictures` 里的 24 张 1920×1080 PNG。

## 验证下载

两个客户端均未进行 Windows 代码签名。虚幻启动器和主程序的文件属性中显示的是 UE 5.9 构建号，游戏版本可看标题页右下角的 `v1.0.0`。

在下载目录保存 [SHA256SUMS.txt](https://github.com/AureliusWu/RPG/releases/download/v1.0.0/SHA256SUMS.txt)，用 PowerShell 获取本地值，再和清单中同名 ZIP 的那一行比较。只下载一个版本也可以校验。

```powershell
Get-FileHash .\AshTide-UE59-v1.0.0-Win64.zip -Algorithm SHA256
Get-Content .\SHA256SUMS.txt
```

[SHA256-Release.txt](https://github.com/AureliusWu/RPG/releases/download/v1.0.0/SHA256-Release.txt) 还列出了短片、图集、说明文件等全部其余附件的校验值。若有差异，请重新下载。请勿用旧文件替换新版目录中的引擎、音频或插画。虚幻版提示缺少 VC++ 运行库时，可查阅[微软的 x64 运行库说明](https://learn.microsoft.com/zh-cn/cpp/windows/latest-supported-vc-redist?view=msvc-170)。

## 帮忙复现问题

请记录版本、使用的客户端、海域和地点、上一处灯火、武器、触发前最后几个按键和实际看到的现象。如果是首领招式，写明阶段和潮位会很有用。可在 [Issues](https://github.com/AureliusWu/RPG/issues) 反馈。请自行保留存档副本，在公开截图中遮住个人路径和账户名。
