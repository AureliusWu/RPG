# 《烬潮 · 归钟》美术与声音

## 八海

八片海域沿用低多边形、切面金属和俯视固定镜头。每座海域以石台和桥连接，建筑用于辨认方位。盐港有巨鲸的肋骨，风炉用锤砧和熔沟，星台用星轨与仪器。海主造型、武器、骨架姿态和地面预警由 `Source/RPG/Art` 下的 C++ 程序构建。

虚幻版用程序化网格、顶点色材质、动态阴影和 Slate 绘制。轻量预览使用相同网格，在 Direct3D 11 中自行处理光照与界面。近战时若敌人遮住守灯人，两套渲染器都会沿原相机视线再绘制一次角色，保留武器位置、实体阴影与判定。

虚幻版为战斗和遮挡补绘复用网格缓冲区。粒子消散时，多余的三角面会收缩到同一顶点，避免上一帧的动作残留。中文正文和标题的字形图集按需分配，减少切换字号与阅读新段落时重复加载字体的次数。

## 港口、走马灯与桌面图标

鲸骨盐港的序幕以码头、泊船、人物、摇动的铜钟和海面反光布景。镜头、动作和听见敲击后的回应由游戏时钟驱动。八对心愿走马灯见 `Source/RPG/Art/LanternPlays.cpp`，用船模、起重臂、树枝、星仪和灯塔呈现两种回答。灯景可以提前观看，答复要由玩家回到交谈页提交。

两个 Windows 客户端都使用黄铜钟图标。源图按几何轮廓和色块绘制，`Tools/BuildBadge.ps1` 生成十种尺寸的 `Build/Windows/Application.ico`。虚幻启动程序和轻量版资源脚本分别引用同一个文件。

## 实机短片

[制作脚本](../Tools/ReleaseFilm.py) 从 `dream` 与 `study` 的输入记录中挑出 30 个动态片段和一个静止标题。UE Shipping 在 1920×1080 下逐帧取图，每两次 60 Hz 输入取一帧，保留游戏内的提示与文字。片尾叠加版本和仓库地址。全片 72 秒，30 fps，H.264 与 AAC。没有外部影片、游戏录屏或配乐素材。

声音使用游戏内的海岸声和四段器乐曲，依照输入记录中的事件时刻叠加提示音。为适应剪辑长度，重新编排了音乐段落、转场和音量。游戏游玩时的音乐由所处区域、警戒状态和个人音量选项决定。

## 声音

游戏随附 48 份 PCM16。41 份为事件音效，另有海岸环境声与 6 段原创无歌词器乐。两套前端共用 `Core/TideScore.h` 和 `SeaAudioCommon.h` 中的曲目、音量、音效变体、冷却与采样校验，分别使用虚幻 `USoundWavePCMBuffer` 和 XAudio2。切换乐段时新曲淡入约 1.6 秒，旧曲淡出约 1.1 秒。音乐静音保留预警音和海岸声。

- `Content/Audio/source/synthesize.py` 为原版音效与环境声生成脚本。`mechanisms.py` 另合成九个机关与武器提示音，包含一低一高的退潮和涨潮钟声。无需外部采样。
- 六首乐曲均用 Sound 为游戏原创生成。旧版 `duel.wav` 沿用 `loop.py`。本版其他五首 48 kHz 立体声母带由 `bell_loops.py` 重采样到 44.1 kHz，按小节交叉淡化、校正增益。干净打包只需要已处理的 `Content/Audio/samples/*.wav`。本地保管母带及生成记录，不随游戏分发。
- `Tools/CheckAudio.cmd` 逐个读回采样、拒绝截断和声道错误，并在端点存在时对静音的 XAudio2 混音器进行播放检查。UE 的离线混音和设备外放须区分。

| 文件 | 循环长度 | 主要场景与听感 |
| --- | ---: | --- |
| coast | 28 秒 | 海风与浪，保留无旋律的行走路段 |
| duel | 76.8 秒 | 守门人、无灯猎手、海主、海战和收锚人 |
| shore | 98 秒 | 回廊灯火和八海安全岛。竹笛在吉他空隙里呼应 |
| swell | 90 秒 | 驾船穿礁。低音拨弦与短弓推动，换潮不切断乐句 |
| harbor | 74.4 秒 | 船坞及奇数海域的遗迹 |
| spire | 80 秒 | 钟城及偶数海域的遗迹 |
| watch | 96 秒 | 六夜守灯。拨弦与低弦轮流应答 |

母带核对值（SHA-256，按字节长度选择输入，避免依赖私有文件名）

```text
harbor   15206444  CEA9D1BA757B6BB8B47990F9F90B4A617FAC415B099BF4B4B0E5DD6E39C0DF43
spire    15744044  36CFA85EAF5DB2FAE299BDF4D3CFBF35234D1652497BD54BEDBA1CCBEF76D33D
swell    17664044  9AFDB3F1CFD1CBFCAF7ABAAE80D2157ED09F3785836EB04548C4EAB0C05B3CB1
watch    18892844  1FD88037F131136140585625AEC956F76FD7AE2265C6CED6FB4DD2B1B765232D
shore    19200044  FF05DB4B5682D37C566109E4C9BCDEDA31ED947ED453DC2F806D9C1287DD9A6F
```

## 剧情插画

七幅场景和人物图见 [原图及完整生成提示词](Illustrations.md)。守夜的结尾插图将顶部裁切限制在源图高度的 2.6%，在 21∶9 下为灯塔留出空间。

## 标题插画

使用内置图像生成工具 image_gen 创建单幅原创标题插画，项目路径为 `Content/Illustrations/LastBell.png`。标题字、菜单和飞灰由程序叠加。实机场景、角色、武器与动画由 C++ 构建。

## 最终提示词

Use case: stylized-concept
Asset type: premium indie dark fantasy video game main menu background, widescreen 16:9 full bleed, 2048x1152
A haunting, exceptionally beautiful detailed oil and ink key art painting of a lone knight overlooking an abandoned drowned gothic bell cathedral city in an ocean of fog and turbulent black waves. Deliberately asymmetric composition. Right third hero, seen from behind at three quarters with a graceful pointed ivory angular closed helm, worn black and tarnished gold plate, a long saturated vermilion scarf and tattered cloak streaming in the wind toward the RIGHT edge, holding a long gleaming slender sword pointed down to the left on ruined wet stone stairs. Dramatic silhouette, knight fills right half from near top to bottom, not a little figure. Above and beyond him near center-right a solitary colossal suspended ancient bronze church bell with intricate engraved concentric relief, hanging from rusty chains in a broken arch among spires against a luminous silvery celadon cloudy sky. Pale turquoise mist, distant birds, sea spray, tiny embers. Leftmost 40% is very dark, low contrast, sparse, subtle blue black fog-shrouded silhouettes, generous quiet negative space for menu text that will be added later. Painterly scumbled textures, graphic heroic shapes, sublime scale, rich blacks, atmospheric perspective, bold highlights, restrained palette of petroleum teal, bone, amber, and red. Cinematic and mature original illustration. Absolutely NO writing, text, logos, frames or UI.
