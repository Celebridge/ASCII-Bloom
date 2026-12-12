<p align="center"><img src="Preview/Icon.png" width="100" alt="ASCII Bloom 像素黑洞"></p>
<h1 align="center">ASCII Bloom</h1>
<p align="center">字符留在原地，光绕着黑洞流动。</p>
<p align="center">
  <a href="https://github.com/Celebridge/ASCII-Bloom/releases/latest"><strong>下载 Apple 芯片版</strong></a> ·
  <a href="README.md">English</a> ·
  <a href="#从源码编译">从源码编译</a> ·
  <a href="LICENSE">MIT</a>
</p>

![黑洞动态墙纸](Preview/Orbit.gif)

试着盯住某一个字符格。光带经过时，格子里的点号会变成括号、数字或明亮的 `@`。位置和字号始终不变。退远一点看，整条吸积盘就转动起来了。

[放大看字符](Preview/Orbit-detail.png) · [5K 静帧](Preview/Orbit-5K.png)

## 安装与启用

首个公开版本面向 Apple 芯片 Mac，在 macOS 27.2.1 和一台 5K 显示器上完成实测。原生墙纸扩展使用 macOS 私有接口，也面向 macOS 26 构建，但尚未在 26 上验证。系统更新可能影响兼容性。

1. 从 [Releases](https://github.com/Celebridge/ASCII-Bloom/releases/latest) 下载 arm64 版 DMG，打开后把 **ASCII Bloom** 拖到 **Applications**，然后推出磁盘映像。
2. 从「应用程序」打开应用，桌面即可播放。点 Dock 图标重新打开控制窗口，也可以点菜单栏中的小黑洞。
3. 若要让锁屏也播放黑洞，前往「系统设置 → 墙纸 → ASCII Bloom」选择「黑洞」。再点「屏幕保护程序 → 自定义」，选择同一张黑洞。使用期间请把应用留在「应用程序」中。

**关于签名**　当前安装包使用本地签名，未经 Apple 公证。系统可能阻止下载版运行。可以保留系统安全设置，按下方说明在本机编译。[Apple 的说明](https://support.apple.com/zh-cn/102445)

## 三种场景

**黑洞**使用简化的非旋转黑洞模型计算光线弯曲。桌面和锁屏使用同一时间基准，屏保时光带增强，锁屏时给时钟与账户区域留出暗部，唤醒时亮纹向外扩散。密码验证由 macOS 处理。

| 蝶影 | 代码雨 |
| --- | --- |
| ![字符蝴蝶](Preview/Wings.png) | ![绿色代码雨](Preview/Rain.png) |
| 蓝紫色字符随翅膀在空间中折叠。 | 深浅不同的绿色字符分层下落。 |

蝶影和代码雨仅在桌面播放，锁屏保留系统选择的墙纸。

- 控制窗口可以切换场景、调整速度和亮度、暂停播放。登录启动默认不主动开启，由你决定。
- 关闭窗口后应用继续运行。退出应用会移除它绘制的桌面窗口，已在系统设置中选定的黑洞仍可以由系统继续播放。
- 动画在本机生成，无需账号、联网服务、摄像头、录屏或键盘监听。应用只读检查系统墙纸选择，避免重复绘制。

## 从源码编译

需要 Apple Command Line Tools、Python 3 和支持 Metal 的 Mac。默认按当前 Mac 的架构编译，无须额外包管理器。

```sh
git clone https://github.com/Celebridge/ASCII-Bloom.git
cd ASCII-Bloom
./build.sh
open .
```

把编译出的 **ASCII Bloom.app** 移到「应用程序」后再启动。请只保留一份有效安装。若只想使用桌面模式，可在新的目录中单独编译不含墙纸扩展的版本。

```sh
BLOOM_NATIVE=0 BLOOM_OUTPUT="build/Desktop/ASCII Bloom.app" ./build.sh
```

[架构与新增动画](Docs/Architecture.md) · [测试说明](Docs/Verification.md) · [图标尺寸对照](Preview/Icon-sizes.png)

## 更新或移除

先在系统设置里分别换回其他墙纸和屏保，关闭已开启的「登录时启动」，退出应用，再替换或移除「应用程序」中的旧版本。更新完成后，打开新版并重新选择黑洞。如果系统仍保留旧画面，可以保存工作后退出登录再重新登录。

尚未验证冷启动后的首次登录画面、多用户切换和多台显示器分别配置墙纸的情况。若遇到问题，欢迎[提交反馈](https://github.com/Celebridge/ASCII-Bloom/issues/new)。

[MIT 许可](LICENSE) © 2026 Celebridge。部分通信协议声明改编自 [Driftwood](https://github.com/iamEvanYT/driftwood)，感谢 [Aerial](https://aerialscreensaver.github.io/developers/) 分享的技术资料。详见[第三方许可](THIRD_PARTY_NOTICES.md)。
