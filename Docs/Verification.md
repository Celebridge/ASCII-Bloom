# 验证方法

## 可重复的本地检查

在项目根目录运行这些命令。这些检查不改变当前墙纸，也不会锁屏。

```sh
./Tests/run.sh
./Tests/aquariums.sh
./Tests/grid.sh
./Tests/native.sh
./Tests/paper.sh
./Tests/surge.sh
./Tests/handoff.sh
codesign --verify --deep --strict --verbose=2 "ASCII Bloom.app"
pluginkit -mAv -p com.apple.wallpaper -i local.asciibloom.wallpaper.orbit
```

- [aquariums.sh](../Tests/aquariums.sh) 在五座缸里检验四档密度、切换、暂停、重新定位、激活与悬停、敲击、光线、唤醒和不同比例。另见[水族缸渲染与测试](Aquariums.md)。
- run.sh 检查三种屏幕比例下的网格位置、字号、字符灰度、循环首尾一致性、切换场景后的恢复、打断过渡、暂停、变速和唤醒去重。
- grid.sh 使用离屏 Metal 纹理，对照《神奈川冲浪里》《星月夜》和《日出·印象》的逐格矩形与按像素查格两种画法，检查细分窗格、日轮、字符边缘和其他画幅的兼容路径。需要支持 Metal 的 Mac。该测试不录屏。
- 黑洞在 0.5×、1× 和 1.5× 下均以每秒 24 帧为目标。半速时每帧推进 1/48 秒，32 秒完成一轮。三幅画在半速桌面常规播放时以每秒 12 帧为目标。《星月夜》飞行途中、锁屏及唤醒后的 2.5 秒仍以每秒 24 帧为目标。两种频率共用同一动画时钟。计时测试在 run.sh 中，不能用于推断显卡的实际功耗。
- paper.sh 检查九个取景、纸鹤、四档密度、循环接缝、亮度、暂停时的稳定性、锁屏明暗、唤醒、清理缓存后重访和不同屏幕比例。两幅新作在三档速度下均以每秒 24 帧为目标。另见[5K 性能对照](Performance.md)。
- surge.sh 验证中秋帖的冲洗、墨蝶开关和中途重建图层。handoff.sh 验证桌面扩展未响应、过期和恢复等情况下的桌面接管。
- native.sh 在临时测试包里验证真实的系统选择器数据类型、远程图层、Metal 绘制和快照，然后清理临时构建。它不能替代系统实际调用。
- 签名通过、插件注册、系统设置中选中、以及桌面上真正呈现动画是四个独立结果。
- 第九盏灯测试逐帧核对字符格布局和墨色、飞行方向与速度、途中折返以及落在树梢后的状态。原生扩展测试还会检查锁定、解锁和归来使用的时钟。参见[本地飞行演示](Starry.md#第九盏灯)。

黑洞在 16:9 下默认使用 720 × 252 网格。run.sh 也会运行 ProjectionTests.cpp，检查轨道两侧的转向、投影步长和光线反算误差。离线导出可用以下命令。第一段覆盖吸积盘的循环，第二段包含一次完整飞行。

```sh
./build.sh movie
BLOOM_DISC_ONLY=1 build/movie build/disc.mp4 3840 2160 2
build/movie build/flight.mp4 3840 2160 2
```

## 图标与菜单栏

编译后运行 `./Tests/icon.sh`，从应用的 ICNS 解包检查尺寸，读取两个菜单栏模板并生成 [浅色和深色对照图](../Preview/Icon-sizes.png)。如需校验定格参数，安装 Node.js 后可以运行 `node Design/Orbit-Pixels-03/bake-icon.cjs --check`。普通应用构建直接使用已保存的灰阶网格，无须 Node.js。

## 在真实 Mac 上复查

选择墙纸和屏保后，检查系统设置上方的缩略图和选中名称。以下命令只显示该扩展的诊断事件。

```sh
/usr/bin/log show --last 10m --style compact --predicate 'subsystem == "local.asciibloom.wallpaper"'
```

真实显示器的日志含有 `preview=0`，选择器的小预览含有 `preview=1`。真实桌面应当出现像素尺寸、首帧和后续绘制记录。手动锁定时留意 `mode=locked`，解锁后留意 `mode=default`。熄屏和唤醒可能只报告 `suspended=1`、`suspended=0`。只在本人方便时进行这些操作。系统不提供密码框显示与输入过程的逐项事件，视觉连续性需由使用者观察。

## 导出预览

```sh
./build.sh preview
mkdir -p Preview
build/preview Preview/BlackHole-5K.png 5120 2880 1 2
build/preview Preview/BlackHole.gif 1280 720 0 2
build/preview Preview/BlackHole-Detail.gif 5120 2880 0 2 2720 1200 960 400
BLOOM_STAGES=1 build/preview Preview/Transitions.gif 960 540 0 2
```

参数按顺序为文件名、绘制宽高、开始秒数、场景编号。还可以追加局部区域的起点和宽高。2 为黑洞，3 为[神奈川冲浪里](Kanagawa.md)，4 为[星月夜](Starry.md)，5 为[日出·印象](Sunrise.md)，6 为《中秋帖》，7 为[《九龙图》](Paper.md#九龙图)，8 为[《纸鹤》](Paper.md#纸鹤)。9 至 13 依次为旧缸、浅溪、青谷、裸缸·龙鱼、濠梁·黑尾大勾。过渡演示的屏保、锁定、唤醒、解锁分别在第 2、6.5、8.8、11.8 秒触发。GIF 为每秒 10 帧。

### 字符密度与《中秋帖》

- 在控制窗口依次给十二幅作品选择不同密度，切换场景、退出并重新打开应用，确认各自的档位已保存。将同一幅作品设为系统墙纸和屏保，核对系统扩展和预览。场景编号 0 和 1 已退役，旧配置回退到黑洞。
- `BLOOM_DENSITY=3 build/preview build/dense.png 1920 1080 10 4` 可检查《星月夜》最高密度。四档依次为 0 到 3。用 `./Tests/grid.sh` 对比绘制路径，用 `./Tests/surge.sh` 检查冲洗中重新创建图层时的画面。
- `build/preview build/ink.png 1920 1080 78 6` 可检查全卷。设置 `BLOOM_STAGES=1` 和 `BLOOM_PARTIAL=1` 可排练半卷时锁屏和提前解锁。
