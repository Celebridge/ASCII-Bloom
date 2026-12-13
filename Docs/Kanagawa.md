# 神奈川冲浪里 · Kanagawa

[原画来源和许可](../ARTWORKS.md) · [逐帧检查](../Tests/KanagawaTests.cpp)

![神奈川冲浪里动画预览](../Preview/Kanagawa.gif)

在 ASCII Bloom 的控制窗口选择「神奈川」。桌面和屏保均可在 macOS「系统设置 → 墙纸」中的 ASCII Bloom 分类里选中。屏保和桌面的选择分开保存。

- **主浪摆幅**控制巨浪的整体起伏，不影响蓝线里的水流。0% 固定主浪，25% 为轻摆，100% 使用初版主浪的完整轨迹。三条船的颠簸和浪尖的飞沫仍单独计算。
- **原作定格**暂停在原画的字符构图。点「继续」从这一刻往后播放。
- **播放速度**同时作用于海浪、水流和船。标准速度一轮约 16.18034 秒，第 10 秒为原作定格。0.5× 下约 32.36068 秒，第 20 秒定格。以上时刻均从循环开头计算。

## 从版画到字符

原作采用大都会艺术博物馆公开的 JP1847 印本。首次加载时从高分辨率扫描件提取纸色、蓝墨、船身暖色和细线信息，渲染时使用固定字符格与有限的前景、底色组合。左上款识区采用更密的网格，保留视觉轮廓。原画右下的富士山和题签不随波浪改变位置。宽屏两侧的海面是程序延展的部分。

24 条带方向的折线近似原作里的水纹。每个蓝色字符格记录最近水纹的弧长和横向距离，通过依次替换字符形成流动的亮纹。主浪起伏时，字符仍在原位，水纹跟随浪身内部的取样位置。船以独立的起伏和俯仰运动，飞沫按抛物线落下。

每轮时长等于 10 秒除以黄金分割比例。388 帧导出保留第 240 个时间间隔处的 10 秒采样，剩下 148 个间隔均匀分配余下时间。原作定格时所有偏移归零，以静态字符化结果作为测试基准。它保留版画构图，不插入原图。缩小预览会减少能辨认的字形细节。

## 本地检查与预览

在项目根目录执行。视频导出使用 AVFoundation，已有同名视频时需更换输出文件名。

```sh
./Tests/run.sh
./Tests/native.sh
mkdir -p Preview/Kanagawa
./build.sh preview
build/preview Preview/Kanagawa/Golden.png 2400 1612 10 3
build/preview Preview/Kanagawa/Wallpaper-5K.png 5120 2880 10 3
build/preview Preview/Kanagawa/Wave.gif 840 564 0 3
build/preview Preview/Kanagawa/UnderBoat.gif 2560 1440 0 3 1184 1056 1080 380
build/preview Preview/Kanagawa/Currents.gif 2560 1440 0 3 785 277 604 530
xcrun clang++ -std=c++17 -O2 -fobjc-arc -framework Cocoa Tests/WaveProof.mm -o build/wave-proof
build/wave-proof
./build.sh movie
build/movie Preview/Kanagawa/Kanagawa.mp4 1920 1290
```

如需比较同一个时刻的不同摆幅，在预览或视频导出命令前指定 `BLOOM_SWELL=0` 至 `BLOOM_SWELL=100`。未设置时使用 25%。
