# 夜行列车 · Night Train

![小镇与月色](../Preview/NightTrain.jpg)

打开「作品 → 夜行列车」，画面下方有三个跳转按钮。播放时跳到对应片段继续播放，暂停时停在那一刻。每轮 96 秒。

| 片段 | 起点 | 窗外与倒影 |
| --- | ---: | --- |
| 沿途灯火 | 0 秒 | 小镇的窗灯从近处掠过。约第 9 秒，树隙间的水面映出月光。 |
| 隧道倒影 | 32.5 秒 | 隧道入口从窗边扫过，玻璃里出现对面车窗、座椅和顶灯。 |
| 会车 | 55.2 秒 | 对向列车的暖色灯带和窗帘掠过。想看细节可以切换至 0.5 倍速。 |

开场从左侧靠窗座位望向河湾。月亮在画面左上方，右侧保留壁灯、金色窗帘和搭着白布的青色椅背。列车沿岸前进，草丛掠过窗台，房屋和河中倒影缓缓后移。进入隧道后，玻璃上能看见随距离缩小的座椅和灯带。

1.16.4 使用[纯文字生成的二维原画《月夜河湾》](../Assets/Train/README.md)。对向列车沿相邻轨道行驶，暖光扫过窗台和椅肩，车窗中只有灯带和帘布。

## 固定字符网格

16∶9 画幅支持 576、720、864、1008 列，默认 720 × 252。Metal 按格计算遮挡、光照和字符，画面由 Menlo 字形图集实时绘制。详见[时间同步](Architecture.md#夜景)。

在项目根目录可导出 5K 静帧或整轮视频。视频路径须未被占用。

```sh
./build.sh preview
build/preview build/Town.png 5120 2880 0 16
build/preview build/River.png 5120 2880 9 16
build/preview build/Passing.png 5120 2880 56.15 16
./build.sh movie
build/movie build/NightTrain.mp4 2560 1440 16
./Tests/nocturnes.sh
BLOOM_PACED=1 ./Tests/bench.sh 5120 240 16 16
```

## English

Choose **Artworks → Night Train**. Look slightly forward from a window seat as the train passes moonlit hills, riverside villages and another train on the adjacent track. The loop lasts 96 seconds. Use **Town**, **Tunnel** and **Passing train** below the preview to jump to a scene. Seeking while paused holds the new frame. System Settings controls the Lock Screen and screen saver separately.
