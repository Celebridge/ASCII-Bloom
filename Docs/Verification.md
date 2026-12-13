# 验证方法

## 可重复的本地检查

在项目根目录运行这些命令。前两项不改变当前墙纸，也不会锁屏。

```sh
./Tests/run.sh
./Tests/native.sh
codesign --verify --deep --strict --verbose=2 "ASCII Bloom.app"
pluginkit -mAv -p com.apple.wallpaper -i local.asciibloom.wallpaper.orbit
```

- run.sh 检查三种屏幕比例下的网格位置、字号、字符灰度、循环首尾一致性、切换场景后的恢复、打断过渡、暂停、变速和唤醒去重。
- native.sh 在临时测试包里验证真实的系统选择器数据类型、远程图层、Metal 绘制和快照，然后清理临时构建。它不能替代系统实际调用。
- 签名通过、插件注册、系统设置中选中、以及桌面上真正呈现动画是四个独立结果。
- 第九盏灯测试逐帧核对字符格布局和墨色、飞行方向与速度、途中折返以及落在树梢后的状态。原生扩展测试还会检查锁定、解锁和归来使用的时钟。参见[本地飞行演示](Starry.md#第九盏灯)。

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

参数按顺序为文件名、绘制宽高、开始秒数、场景编号。还可以追加局部区域的起点和宽高。0 为蝶影，1 为代码雨，2 为黑洞，3 为[神奈川冲浪里](Kanagawa.md)，4 为[星月夜](Starry.md)。过渡演示的屏保、锁定、唤醒、解锁分别在第 2、6.5、8.8、11.8 秒触发。GIF 为每秒 10 帧。
