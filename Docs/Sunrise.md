# 日出·印象 · Impression, Sunrise

场景名为 `sunrise`，命令行编号为 5。取样底本和授权标注见 [美术来源](../ARTWORKS.md)。应用只在建立字符网格时读取底本，Metal 接收固定字符格、字形编号与前后两种墨色。宽屏画面沿原作边缘的云带和水纹向两边延续，扩展区域是程序演绎。

标准速度下循环时长约 16.18034 秒，第 10 秒恢复原作构图。水面使用不同方向和频率的波动，船身、桨、船影和亮斑分别响应。日出使用系统日期和时间，和壁纸的播放速度分开计算。预览曝光调整只影响此场景。

## 导出与测试

在项目根目录执行，输出路径需可用。视频导出不覆盖已有文件。

```sh
./build.sh preview
build/preview build/harbour.png 5120 2880 10 5
BLOOM_SUNRISE_EV=0 build/preview build/harbour-reference.png 5120 2880 10 5
BLOOM_STAGES=1 build/preview build/harbour-morning.png 5120 2880 3.8 5
./build.sh movie
BLOOM_STAGES=1 build/movie build/harbour-visit.mp4 2560 1440 5
build/movie build/harbour.mp4 2560 1440 5
./Tests/run.sh
./Tests/native.sh
```

`BLOOM_STAGES=1` 把每日彩蛋的露面、停留和收尾放进一次试映，扇动速度保持不变。独立导出不依赖系统当前时刻。曝光默认 +0.30 EV，可用 `BLOOM_SUNRISE_EV` 调整导出。

## 本地日出时刻

制作个人版时可将 `BLOOM_SUNRISE_SITE` 指向仓库外的 plist 文件。文件根节点是字典，实数键为 `latitude` 和 `longitude`，单位为度，北纬和东经取正。脚本将该文件拷贝到主程序和系统扩展内。个人版包含所选城市坐标，仅供本地使用。省略这个变量的常规构建保留普通日轮和离线试映功能，不读取设备位置。

日出计算采用 [NOAA 的太阳位置算法说明](https://gml.noaa.gov/grad/solcalc/calcdetails.html)，按 UTC 时间戳和当地平太阳日求解，采用 90.833° 天顶角。日期跨越 UTC 零点也能连续显示。不考虑局部地形或天气。每次出现持续十分钟，首尾各十五秒渐变。屏幕唤醒后直接按当前时间取样，不补播错过的时段。

## 港内水波

[MIT 的线性水波讲义](https://ocw.mit.edu/courses/12-802-wave-motion-in-the-ocean-and-the-atmosphere-spring-2008/fca533a5edb5f5d3e975ec4c2e63019f_MIT12_802S08_lec03.pdf#page=8) 给出恒定水深下的重力波色散关系。

```math
\omega^2=gk\tanh(kh)
```

取循环时长为 T。每组波的角频率为 2πn/T，其中 n 是整数。用二分法求解波数 k，再由 2π/k 得到波长。16 组频率各叠加三条不同方向和初相位的波。投影到画面后，对远处小于字符格采样尺度的波纹衰减处理。6 米水深、视角、波向与各组权重是为了这幅画设定的参数，未经勒阿弗尔港实地测量。

以第 10 秒为参考，计算水面高度和倾角相对参考时刻的变化。长波影响相邻格的色阶取样，短波改变明暗和字符。反光在局部坡面朝向合适时增强，强弱受原画橘色笔触限制。桨边的水纹分三次扩散并衰减。这里的反光取自[水面坡度与反射的几何关系](https://userpages.umbc.edu/~martins/PHYS650/Cox%20and%20Munk%20Glint%20paper.pdf)，使用经过艺术调整的近似值。另见 [GPU Gems 关于多方向波和法线的实现](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models)。

建立网格时预先把相同频率、不同方向的空间系数相加，只在水面格缓存半精度系数。每帧共用 16 组时间相位。切换界面或唤醒时直接按时间求值，无需从第一帧重算。
