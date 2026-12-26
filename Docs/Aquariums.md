# Five aquariums · 五座水族箱

[![濠梁、裸缸、旧缸、浅溪与青谷](../Preview/Aquariums.jpg)](../Preview/Aquariums.jpg)

A school of 72 penguin tetras shares a current in **Haoliang**. Each fish uses the positions and velocities of its neighbours to turn, separate and regroup. In **Arowana**, pause and switch between Super Red, Crossback Gold and Silver to see how the markings and fin shapes differ in the same pose. A faint reflection follows the fish across the bare glass floor.

**Amber** and **Green Valley** have a pair of blue-eyes that flare their fins. **Shallow Stream** lets you strengthen the current. These three tanks also have a shrimp close-up. All five respond to a tap in the controls. Optional pointer guidance is off by default and only runs on an active, unlocked desktop. The preview, screen saver and Lock Screen do not sample the pointer.

## 场景与操作

| 编号 | 场景 | 留意这些细节 |
| --- | --- | --- |
| 9 | 旧缸 | 红虾会从拱洞里探头。燕子靠近时，背鳍和臀鳍一同张开。 |
| 10 | 浅溪 | 点「水流加急」，银鱼逆流调整朝向，石滩上的小虾继续爬行。 |
| 11 | 青谷 | 细砂从草坡之间穿过。近景里，几只虾趴在宽叶上。 |
| 12 | 裸缸·龙鱼 | 每次只养一条。暂停后切换品种，鱼会保持在同一处。 |
| 13 | 濠梁·黑尾大勾 | 72 条鱼各自转向。黑纹在尾柄处折向上叶，转身时会随鱼体一起变窄。 |

应用控制窗口和菜单栏都有「水族缸」。五座缸都能轻敲缸壁。桌面上的「鼠标引鱼」默认关闭，开启后慢移指针会吸引附近的鱼，快速划过会让它们散开。坐标只用于当前显示器的动画，不写入偏好，也不通过播放通知发送。需要锁屏时继续欣赏同一座缸，请在系统墙纸和自定义屏幕保护程序里分别选它。

## 渲染和时间

- 每座缸单独保存密度。432、576、720、864 列分别对应 151、202、252、302 行。标准档是 576 列。鱼体先投影到每格 2 × 3 个采样点，再由固定位置上的字符、颜色和亮度表现运动。黑尾大勾使用双墨色和五种色调。
- 构建时，系统 JavaScriptCore 运行 [造景程序](../Assets/Aquarium/land.js)。主程序和扩展读取按密度压缩的场景数据，运行时只解码当前视图。场景中没有视频、相机或网络输入。
- 群游按每秒 60 步演算。构建时每 3 秒保存一次运动状态，渲染器按需恢复后再推演零头。鱼群的基础路径长 12 分钟，交界处用 12 秒融合姿态。光影、摆鳍和水草沿连续时间推进，敲击、展鳍与鼠标会临时影响鱼群。龙鱼按弧长直接求姿势。
- 播放采用双精度时间。0.5×、1× 和 1.5× 都以每秒 24 帧显示，系统设置的缩略预览另行限频。静态快照、锁屏和唤醒不等待长时间模拟。换景会释放上一缸的几何缓冲区。

## 本机检查

在项目根目录运行。样片和静帧全部由同一个渲染器离屏生成。

```sh
./Tests/aquariums.sh
./Tests/native.sh
./Tests/bench.sh 5120 120 9 13
./build.sh preview
build/preview build/Haoliang.png 5120 2880 1.4 13
BLOOM_SHRIMP=1 build/preview build/Leaf.png 1920 1080 1.7 11
BLOOM_AROWANA=2 build/preview build/Silver.png 1920 1080 .4 12
BLOOM_DISPLAY=1 build/preview build/Fins.png 1920 1080 3.5 9
./build.sh gallery
./build.sh movie
BLOOM_AQUARIUM_REEL=1 build/movie build/Aquariums-1080p.mp4 1920 1080 13
```

`BLOOM_AROWANA` 取 0、1、2，依次为超级红龙、过背金龙、银龙。`BLOOM_DENSITY` 取 0 至 3。`BLOOM_TAP` 是敲击发生的媒体秒数。离屏工具使用这些参数，应用通过控制窗口和菜单栏选择。

参见[作品来源](../ARTWORKS.md#five-aquariums--五座水族箱)与[测试说明](Verification.md)。
