# Rendering cost · 渲染开销

On a ten-core GPU Apple M4 running macOS 27.3, the new Paper Crane used about **32% less GPU time per frame** after tile culling. Orbit used about **9% less** after restricting its background shading to the shadow. Nine Dragons was essentially unchanged. These results measure the renderer on one Mac, excluding WindowServer, the display and other apps. They do not measure device utilisation or battery life.

## 5K 对照

基准版本为 [dd0e0d8](https://github.com/Celebridge/ASCII-Bloom/commit/dd0e0d8)，已经包含两张新作。优化版为 [v1.9.0](https://github.com/Celebridge/ASCII-Bloom/releases/tag/v1.9.0)。两版都用同一台 M4 和 5120 × 2880 离屏纹理，在默认密度、标准亮度下，每秒提交 24 帧。先预热 24 帧，再测 144 帧。交替跑三轮，每项取三轮结果的中位数，单位均为毫秒。

| 作品及状态 | 单帧 GPU 中位数，优化前 → 后 | 单帧 GPU 第 95 百分位，优化前 → 后 | 每帧平均 CPU 时间，优化前 → 后 |
| --- | ---: | ---: | ---: |
| 黑洞，首轮 | 2.644 → 2.408 | 2.732 → 2.459 | 12.272 → 11.685 |
| 中秋帖，收笔后 | 0.766 → 0.760 | 0.868 → 0.836 | 0.513 → 0.401 |
| 九龙图，逐浪 | 0.892 → 0.878 | 0.936 → 0.921 | 0.383 → 0.400 |
| 纸鹤 | 1.105 → 0.752 | 1.121 → 0.760 | 0.412 → 0.390 |

《中秋帖》收笔后，GPU 仍会画流动的水，CPU 复用已经解压的笔锋扰动数据，平均每帧 CPU 时间下降约 22%。《九龙图》两版差距小于三轮间的波动。黑洞会缓存转过的相位，表内首轮数据不能代表缓存填满后的长期 CPU 开销。

## 切换作品

单个渲染器依次播放黑洞、神奈川、星月夜、日出、中秋帖、九龙图和纸鹤。到纸鹤时，一次对照中的进程内存占用从约 410 MiB 降到 348 MiB，仍在使用的堆分配从约 239 MiB 降到 56 MiB。这是同一进程的两种观察口径，不能相加。实际桌面还可能同时存在预览窗口及系统扩展。

切换后立即释放先前的动画帧，保留最近一幅的投影，进入第三幅时再清掉更早的投影。代价是在浏览完全部作品后回到黑洞，测试中的首帧用时约从 5 毫秒增至 134 毫秒。关闭控制窗口也会释放预览渲染器。

## Reproduce · 复测

Run these commands in separate clean checkouts of the baseline and release, one at a time. The first command compiles the tool. The arguments select width, measured frames and the first and last scene IDs. The final command uses one renderer and reports the live heap, process footprint and Metal allocations after each switch.

```sh
BLOOM_PACED=1 ./Tests/bench.sh 5120 144 2 2
BLOOM_PACED=1 build/bench 5120 144 6 8
BLOOM_TOUR=1 build/bench
```

Without `BLOOM_PACED`, submissions run back to back. The same frame timestamps are used, but GPU clock changes can make the readings quite different. The paper tests compare fixed cells, loop boundaries, scene revisits and changes in atmosphere. They run without altering the selected wallpaper.

```sh
./Tests/paper.sh
./Tests/surge.sh
./Tests/grid.sh
```
