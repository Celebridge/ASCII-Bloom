# 验证方法

## 可重复的本地检查

在项目根目录运行这些命令。这些检查不改变当前墙纸，也不会锁屏。

```sh
./Tests/run.sh
./Tests/aquariums.sh
./Tests/studio.sh
./Tests/grid.sh
./Tests/native.sh
./Tests/paper.sh
./Tests/nocturnes.sh
./Tests/surge.sh
./Tests/handoff.sh
codesign --verify --deep --strict --verbose=2 "ASCII Bloom.app"
pluginkit -mAv -p com.apple.wallpaper -i local.asciibloom.wallpaper.orbit
```

- [nocturnes.sh](../Tests/nocturnes.sh) 检验《夜行列车》的四档网格、字形编号、时间回绕、首尾帧变化、亮度、锁屏明暗、片段取样、宽窄画幅和切回重绘。另见[片段与导出](Nocturnes.md)。
- [aquariums.sh](../Tests/aquariums.sh) 在五座预设缸和自选缸里检验六档密度、切换、暂停、重新定位、激活与悬停、敲击、光线、唤醒和不同比例。另见[水族缸渲染与测试](Aquariums.md)。
- [studio.sh](../Tests/studio.sh) 覆盖 17 处造景的 22 份布置、49 个鱼虾条目、老存档和斗鱼构图与灯光、物种准入、草稿重开、清空、撤销、首次应用、未启用的养护接口、转向连续性和四档字符水面的折射。22 个方案各验六档字符密度，斗鱼另验大时间值下的动作连续性，晴汀、林泉分别抽查水面、水中与底砂亮纹。窗口测试使用隐藏视图，实际 Metal 渲染另由 aquariums.sh 检查。
- [ReefVolumeTests.cpp](../Tests/ReefVolumeTests.cpp) 检查石拱下的通道、薄枝、前后两层之间的空间和距离梯度。[ReefInkTests.cpp](../Tests/ReefInkTests.cpp) 检查近处的鱼、后方的鱼和只遮半格的鱼鳍。
- [ReefCourseTests.cpp](../Tests/ReefCourseTests.cpp) 在蓝水岬、外礁坡、珊瑚水道分别抽样两种群游鱼，每秒 24 次，覆盖 816 秒和带鼠标与敲击的 84 秒。另对其他可用居民的游动轨迹抽样 180 秒。测试从尾柄到鼻尖取七个点，检查鱼身中轴和近似外轮廓与障碍的距离。该测试只检查采样到的位置，细鳍另由绘制测试检查。
- [PassageTests.cpp](../Tests/PassageTests.cpp) 检查自选濠梁、蓝水岬、珊瑚水道的鱼群。核对鱼头与速度的方向、从两档密度恢复的同一姿态、添鱼时的位置、惊散后的归队和混养。
- 运行 `BLOOM_SURVEY=1 BLOOM_PACED=1 ./Tests/bench.sh 5120 72 9 14`，可在同一个 5K 离屏目标上比较每座缸的 720、864、1008 和 1152 列。每档预热 16 帧，随后用固定的时刻序列采样。CSV 分开给出进程 CPU 用时、Metal 命令用时、等到 GPU 完成的实耗和超过 1/24 秒的次数。它不测系统合成耗时和整机功耗。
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

参数按顺序为文件名、绘制宽高、开始秒数、场景编号。还可以追加局部区域的起点和宽高。2 为黑洞，3 为[神奈川冲浪里](Kanagawa.md)，4 为[星月夜](Starry.md)，5 为[日出·印象](Sunrise.md)，6 为《中秋帖》，7 为[《九龙图》](Paper.md#九龙图)，8 为[《纸鹤》](Paper.md#纸鹤)。9 至 13 依次为旧缸、浅溪、青谷、裸缸·龙鱼、濠梁·黑尾大勾。14 是「我的鱼缸」，用 `BLOOM_HABITAT` 指定布置编号，示例见[水族馆检查](Aquariums.md#本机检查)。过渡演示的屏保、锁定、唤醒、解锁分别在第 2、6.5、8.8、11.8 秒触发。GIF 为每秒 10 帧。

### 字符密度与《中秋帖》

- 在控制窗口依次给 14 个场景选择不同密度，切换场景、退出并重新打开应用，确认各自的档位已保存。将同一幅作品设为系统墙纸和屏保，核对系统扩展和预览。场景编号 0 和 1 已退役，旧配置回退到黑洞。
- `BLOOM_DENSITY=3 build/preview build/dense.png 1920 1080 10 4` 可检查《星月夜》最高密度。四档依次为 0 到 3。用 `./Tests/grid.sh` 对比绘制路径，用 `./Tests/surge.sh` 检查冲洗中重新创建图层时的画面。
- `build/preview build/ink.png 1920 1080 78 6` 可检查全卷。设置 `BLOOM_STAGES=1` 和 `BLOOM_PARTIAL=1` 可排练半卷时锁屏和提前解锁。

## 自选鱼缸

- [鼠标与鱼群](../Tests/SchoolResponseTests.cpp) 重放慢移、停留、快划、折返、离开、重新进入和敲击。检查 60 Hz 下的速度、转角和加速度，以及同一时刻重绘、暂停、换密度、添加个体和 72 条鱼靠近缸壁时的行为。
- [窗口与预览](../Tests/StudioEditor.mm) 在隐藏窗口内直接给预览控件传入 AppKit 事件，检查指针坐标、快划次数、返回键、每缸草稿和预览隔离。实际系统鼠标事件、窗口焦点及桌面扩展仍需在 Mac 上检验。
- [鱼体光照](../Tests/FishLightTests.cpp) 在固定姿态下切换入射光强，再固定光照改变侧向角度。重复姿态的输出必须一致。测试仅检查画面的响应，不把艺术参数当作鱼体的实测反射率。
- [水草](../Tests/PlantMotionTests.cpp) 检查根部位置、叶尖位移、时间连续性、硬景遮挡、缓存与重复渲染。

## 造景、选景和纵深

- StudioEditor.mm 在两种窗口尺寸逐张检查 17 张场景卡。每张卡取 19 × 9 个位置，分别核对视图命中、首次点击和 AppKit 实际跟踪区域。随后向隐藏测试窗口的每个卡片送入 6 组鼠标按下和松开事件，起始状态都先切至另一座缸。另测先显示、后获得焦点的首帧以及连续选择。
- AquariumTests.mm 在六档字符密度检查浅溪空缸。对相邻时刻的暗水区分块求平均亮度，限制大面积色移，并要求水纹仍有变化。龙鱼在预设和布置页各跑三种颜色，比较巡游中有无鼠标与敲击时的帧。
- FishDepthTests.cpp 固定鱼的种类、朝向、入射光和体长，比较远、中、近三处的投影宽度。另测同一条鱼游动时的景深跨度、石前石后遮挡和鼠鱼贴底约束。
