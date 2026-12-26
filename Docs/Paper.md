# Nine Dragons and Paper Crane · 九龙图与纸鹤

[English](#two-ways-to-read-the-paper) · [简体中文](#纸上的两种风)

## 纸上的两种风

### 九龙图

在控制窗口选「九龙图」，点下方的「七 · 逐浪」就能换景。菜单栏也有「九龙图取景」。应用会记住你选的这一景。想在锁屏继续看同一条龙，请在系统墙纸和屏幕保护程序中都选「九龙图」。

长卷从右往左读。下表按这个方向排，每行先看最右格。景名由 ASCII Bloom 为这次改编所拟。

| 三 · 俯岩 | 二 · 听风 | 一 · 出岫 |
| :---: | :---: | :---: |
| ![俯岩](../Preview/Scroll/3.webp) | ![听风](../Preview/Scroll/2.webp) | ![出岫](../Preview/Scroll/1.webp) |
| **六 · 白霓** | **五 · 回澜** | **四 · 抱珠** |
| ![白霓](../Preview/Scroll/6.webp) | ![回澜](../Preview/Scroll/5.webp) | ![抱珠](../Preview/Scroll/4.webp) |
| **九 · 归云** | **八 · 行雨** | **七 · 逐浪** |
| ![归云](../Preview/Scroll/9.webp) | ![行雨](../Preview/Scroll/8.webp) | ![逐浪](../Preview/Scroll/7.webp) |

第七景里有三处可以慢慢看。左下的水线旋入涡心，浪尖从龙须旁掠过，一线光沿着鳞片走。试试把速度调到 0.5×，再按「原作定格」。默认速度下，36 秒里第 22.249 秒的浪脊、涡心和龙须回到取样位置。

![第七景的字符细节](../Preview/Dragon-detail.png)

### 纸鹤

这只纸鹤由 26 个空间顶点和 35 个三角形折面组成。光从斜上方照进来，翅尖受风轻动，近处的纸边遮住远处的折角。桌面上的影子和翅膀使用同一组顶点。每隔 24 秒，一道光沿折痕经过，三阵风合成 72 秒的完整循环。点「折光定格」停在第二阵风里。

两幅作品都藏了一句短诗。只有把它们放在一起，才能读出下一层意思。

## Two ways to read the paper

### Nine Dragons

Choose **Dragons**, then open **7 · Surfacing** below the scene picker. The menu bar also offers **Choose a Chapter**. A chapter stays selected until you change it. Choose Nine Dragons for both Wallpaper and Screen Saver in System Settings to keep that view on your Lock Screen.

Read the [nine views above](#九龙图) from right to left, one row at a time. The chapter titles are our own. In the seventh view a current turns to the left of the dragon, the whisker tips lift and light runs down the scales. Select **Print frame** to return the strokes to their source positions at 61.8034% of the 36-second cycle. See the [artwork record](../ARTWORKS.md#nine-dragons--九龙图) for the scan and attribution.

### Paper Crane

A mesh of 26 vertices and 35 triangular faces casts a shadow on a charcoal table. The light travels along the folds once every 24 seconds. **Still light** stops the 72-second cycle during the second breeze. Each of the two new works holds one line of a poem.

### Rendering and export

Both scenes use the same fixed grid at 24 frames per second at all three playback speeds. On a 16:9 display the four presets are 576 × 202, 720 × 252, 864 × 302 and 1008 × 353. Other aspect ratios adjust the column count. The scroll opens farther on wide screens and centres on the head in portrait. The crane scales to fit.

The build extracts nine independent luminance fields. Only the selected section is uploaded to Metal. For the crane, each 16 × 16 tile projects the mesh once and discards faces that cannot reach it. The full-screen pass sees only a character and two tones per site.

```sh
./build.sh preview
BLOOM_DRAGON=4 build/preview build/pearl.png 2560 1440 22.249224 7
BLOOM_DENSITY=3 build/preview build/crane.png 2560 1440 44.498447 8
./build.sh movie
build/movie build/surfacing.mp4 1920 1080 7
build/movie build/crane.mp4 1920 1080 8
```

`BLOOM_DRAGON` takes 1 through 9. Missing or out-of-range values select 7. `BLOOM_DENSITY` takes 0 through 3. The movie exporter requires a new destination path. Neither tool records the display.
