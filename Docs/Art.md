# 《烬潮 · 归钟》美术与声音

## 八海

八片海域沿用低多边形、切面金属和俯视固定镜头。每座海域以石台和桥连接，建筑用于辨认方位。盐港有巨鲸的肋骨，风炉用锤砧和熔沟，星台用星轨与仪器。海主造型、武器、骨架姿态和地面预警由 `Source/RPG/Art` 下的 C++ 程序构建。

虚幻版用程序化网格、顶点色材质、动态阴影和 Slate 绘制。轻量预览使用相同网格，在 Direct3D 11 中自行处理光照与界面。近战时若敌人遮住守灯人，两套渲染器都会沿原相机视线再绘制一次角色，保留武器位置、实体阴影与判定。

## 声音

- `Content/Audio/source/synthesize.py` 生成 33 份音效与海岸环境声。轻斩、弹反、脚步等有多个采样变体。
- `Content/Audio/samples/duel.wav` 是为本作使用 Sound 生成的原创无歌词器乐，经过循环处理。原始母带为 48 kHz 立体声。`Content/Audio/source/loop.py` 降采样至 44.1 kHz，用一小节做交叉淡化，得到 76.8 秒的 32 小节循环。游戏直接加载处理后的文件，构建时无需母带。
- 守门人、无灯猎手、海主和钟殿战斗按场景淡入配乐。暂停页可以单独关闭战斗配乐。两种前端共用音量表、变体选择、冷却与 PCM16 校验，接口分别是虚幻的 `USoundWavePCMBuffer` 和原生 XAudio2。

## 标题插画

使用内置图像生成工具 image_gen 创建单幅原创标题插画，项目路径为 `Content/Illustrations/LastBell.png`。标题字、菜单和飞灰由程序叠加。实机场景、角色、武器与动画由 C++ 构建。

## 最终提示词

Use case: stylized-concept
Asset type: premium indie dark fantasy video game main menu background, widescreen 16:9 full bleed, 2048x1152
A haunting, exceptionally beautiful detailed oil and ink key art painting of a lone knight overlooking an abandoned drowned gothic bell cathedral city in an ocean of fog and turbulent black waves. Deliberately asymmetric composition. Right third hero, seen from behind at three quarters with a graceful pointed ivory angular closed helm, worn black and tarnished gold plate, a long saturated vermilion scarf and tattered cloak streaming in the wind toward the RIGHT edge, holding a long gleaming slender sword pointed down to the left on ruined wet stone stairs. Dramatic silhouette, knight fills right half from near top to bottom, not a little figure. Above and beyond him near center-right a solitary colossal suspended ancient bronze church bell with intricate engraved concentric relief, hanging from rusty chains in a broken arch among spires against a luminous silvery celadon cloudy sky. Pale turquoise mist, distant birds, sea spray, tiny embers. Leftmost 40% is very dark, low contrast, sparse, subtle blue black fog-shrouded silhouettes, generous quiet negative space for menu text that will be added later. Painterly scumbled textures, graphic heroic shapes, sublime scale, rich blacks, atmospheric perspective, bold highlights, restrained palette of petroleum teal, bone, amber, and red. Cinematic and mature original illustration. Absolutely NO writing, text, logos, frames or UI.
