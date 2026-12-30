# Artwork sources · 美术作品来源

## Night Train · 夜行列车

The source for Night Train is [River Bend](Assets/Train/RiverBend.png), an original 2D background generated with the built-in image tool from [text alone](Assets/Train/RiverBend.prompt.txt). The character renderer samples separate carriage, mountain, riverbank and grass layers. Water, glints, track movement, tunnels and the passing train are animated in Metal.

《夜行列车》采用纯文字生成的二维背景画《月夜河湾》。构建时从原画分出车厢、远山、河岸与草丛。水波、倒影、轨道、隧道和会车由场景代码实时计算。

## Aquarium studio · 水族馆

The five new layouts are original programs, drawn with fixed character cells. We studied the intersecting slopes in [ADA’s Iwagumi notes](https://www.adana.co.jp/en/aquajournal/suikeiwords01/), the planted rocks in [Geoffrey Defaye’s layout](https://showcase.aquatic-gardeners.org/2014/show124.html), and the layers of submerged roots in [Wang Peng’s biotope](https://showcase.aquatic-gardeners.org/2019/show563.html). Reef silhouettes draw on the tiered colonies in [MantisReef’s peninsula](https://www.reef2reef.com/ams/reef-of-the-month-february-2023-mantisreefs-amazing-peninsula-reef.911/), the passage below [a shallow reef](https://www.nano-reef.com/gallery/image/42953-mikeymikemikes-shallow-reef-iwagumi-sps-edition-july-update-after-the-great-tank-spill-of-2016/) and the low coastal planting in [Brad908’s tank](https://www.nano-reef.com/featured/2016/brad908-r114/). Reference photos remain with their respective owners. No photo pixels are used in these layouts.

石原、黑水林、珊瑚潟湖、外礁坡、海草湾都由程序绘制。参考作品启发了草坡的交错、林下留白、岩礁下的通道和海草的高低分布。鱼的游姿经过艺术化简化，虚拟缸的限制只用于画面编排。

For the lighting, see the [neon tetra study on variable structural colour](https://pmc.ncbi.nlm.nih.gov/articles/PMC3024824/) and [Schooling of light reflecting fish](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0289026). The renderer uses a simplified, art-directed surface response. It computes a light direction on the curved body, a view-dependent band of colour and a small moving reflection on the gill and shoulder. The timing and brightness are artistic choices.

### Open-water schools · 近海群游

Blue Cape and Coral Channel are original character drawings. References for the silver school and the changing direction of the yellow tails include the Fishes of Australia entries for [bigeye scad](https://fishesofaustralia.net.au/home/species/2988) and [blue fusilier](https://fishesofaustralia.net.au/Home/species/1233). No reference photographs are bundled.

《蓝水岬》的石拱、海扇和《珊瑚水道》的浅砂、珊瑚台都由程序绘制。两种新鱼的背色、眼睛和尾鳍取材于[大眼鲹](https://australian.museum/learn/animals/fishes/bigeye-scad-selar-crumenophthalmus-bloch-1793/)和[黄蓝背梅鲷](https://australian.museum/learn/animals/fishes/yellow-and-blueback-fusilier-caesio-teres-seale-1906/)。鱼群的数量、游速与转向节奏按壁纸构图设定。

The headland at Blue Cape is an original procedural sculpture. A ray through an eroded solid finds the stone surface and the opening in the arch. The sea fans have tapering round branches, and each table coral has an underside and a base. Separate distance fields guide fish near the rock in Blue Cape, Coral Channel and Reef Slope.

《蓝水岬》由起伏的岩体切出斜向石拱。海扇的分枝有前后和粗细之分，桌珊瑚有冠缘、下表面和分叉底座。《珊瑚水道》《外礁坡》和《珊瑚潟湖》也各有独立的地形与珊瑚造型。

### Riverbeds, stone and depth · 河床与景深

The new stream studies the coarse banks of [Yin Qi’s Lagu Lagu Creek](https://showcase.aquatic-gardeners.org/2019/show471.html) and the open water over pebbles in [Varvara Kozmenko’s mountain stream](https://showcase.aquatic-gardeners.org/2017/show703.html). For the stones, we studied [ADA’s natural materials](https://www.adana.co.jp/en/aquajournal/ada-layout-material-ishi/) and the layered slopes of [Nguyen Minh Toan’s Ripple](https://aqualibs.com/aquascaping-guide/aquascaping-steps-iaplc-2023-rank-133-ripple-nguyen-minh-toan-vietnam/). The driftwood and leaf litter in [José Antonio Dos Reis’s Paraná Atauí river](https://showcase.aquatic-gardeners.org/2018/show423.html) and the scale of [Kyle Verry’s shallow marine tank](https://www.practicalfishkeeping.co.uk/readers-visits/your-tanks-kyle-verry/) informed the other settings.

石原的石体由程序生成，裂纹、矿脉、草被和投影在同一视角下计算。浅溪的卵石、旧缸的树结、海湾的碎珊瑚和贝壳也都由几何形状与字符绘成。上述造景仅供观察，不随应用分发。

## Five aquariums · 五座水族箱

Amber, Shallow Stream, Green Valley and Arowana grew out of observations of the creator’s own aquarium and studies of aquascaping. In Haoliang, a simulated school of blackline tail tetras swims past driftwood in shafts of light. The terrain, plants, fish, shrimp and water were drawn by hand in code. The app and previews render those scenes on a fixed grid of characters. The original aquarium photographs and reference images are excluded from the distribution. The project’s MIT license covers the code.

旧缸、浅溪、青谷和裸缸·龙鱼从对自有水族箱的观察和造景参考出发。濠梁·黑尾大勾用程序模拟鱼群从沉木旁游过、穿入光束的姿态。底床、水草、鱼虾和水流都由手工编写的程序在固定字符网格上重画。应用和预览采用程序绘制的画面，原始照片及参考图不随项目分发。MIT 许可适用于项目代码。

Shallow Stream draws on the spacing of pebbles and open water in the AGA showcase. Green Valley studies the height of planted slopes and the channels between them.

浅溪参考了 AGA 造景作品中浅水、卵石与水道的布局，青谷则着眼于草坡高差与坡间留白。

- [AGA 2019 · Shallow stream reference](https://showcase.aquatic-gardeners.org/2019/show472.html)
- [AGA 2023 · Evergreen Valley](https://showcase.aquatic-gardeners.org/2023/show391.html) · [Through the Forest](https://showcase.aquatic-gardeners.org/2023/show719.html)

## The Great Wave · 神奈川冲浪里

Katsushika Hokusai (葛饰北斋, 1760–1849), *Under the Wave off Kanagawa*, from *Thirty-six Views of Mount Fuji*, circa 1830–32. Woodblock print, ink and color on paper.

The Metropolitan Museum of Art, H. O. Havemeyer Collection, Bequest of Mrs. H. O. Havemeyer, 1929. Accession JP1847, object 45434.

- [Museum record](https://www.metmuseum.org/art/collection/search/45434) · [Open Access policy](https://www.metmuseum.org/policies/image-resources) · [CC0](https://creativecommons.org/publicdomain/zero/1.0/)
- [Full scan DP130155.jpg](https://images.metmuseum.org/CRDImages/as/original/DP130155.jpg) · [Museum web preview](https://images.metmuseum.org/CRDImages/as/web-large/DP130155.jpg)
- SHA-256 of the unmodified full scan: `cbb9988f2f18b9180a1cc0cf5dbb0e3bbf8f2e85d17930cf6ca9ab36fac36303`

The museum identifies the print as public domain. The two files in Assets/Kanagawa are the museum's unmodified Open Access image and web preview under CC0. The project's MIT license covers its own code. The motion, character mapping, color choices and extended sea outside the print are an interpretation by ASCII Bloom. The museum does not endorse this project.

原作是葛饰北斋《富岳三十六景》中的《神奈川冲浪里》。参考底本为大都会艺术博物馆藏 JP1847。字符造型、色彩取舍、浪与船的运动以及宽屏两侧的延展由 ASCII Bloom 制作。题签通过细密字符保留轮廓，不作文字转录。每轮在约 61.8034% 处回到原作取样时的构图。

## The Starry Night · 星月夜

Vincent van Gogh (1853–1890), *The Starry Night*, Saint-Rémy, June 1889. Oil on canvas. The Museum of Modern Art, New York. Acquired through the Lillie P. Bliss Bequest (by exchange), 472.1941.

- [MoMA collection record](https://www.moma.org/collection/works/79802)
- [Wikimedia Commons file page and rights statement](https://commons.wikimedia.org/wiki/File:Vincent_van_Gogh_Starry_Night.jpg) · [JPEG, 1879 × 1500](https://upload.wikimedia.org/wikipedia/commons/d/de/Vincent_van_Gogh_Starry_Night.jpg)
- SHA-256 of Assets/Starry/StarryNight.jpg, stored unchanged under a shorter name, is `61198f7d116b41358711306144fcaa4050bf8e485451d9d4f000b4cb96d78d65`.

Commons marks this reproduction as PD-Art and describes it as public domain in the United States. Other jurisdictions can treat reproductions differently. The project uses the Commons file for pigment sampling and brush direction. ASCII Bloom supplies the cropping of the unpainted border, ASCII palettes, directional motion, tree and window details and the landscape continuing beyond the sides. The MIT license applies to the project code. No endorsement by MoMA is implied.

底本取自维基共享资源的上述文件，保留原文件内容。该页面以 PD-Art 标注图像，并说明不同地区可能对复制品有不同规定。MoMA 馆藏页面用于核对作品信息。应用在本地取样。

### Widescreen extension · 宽屏延展

The file `Assets/Starry/StarryWide.png` (1774 × 887) is an AI outpainting made for this project with OpenAI image generation from the Commons JPEG above. Its SHA-256 is `1f3f6268fd6efb554dd166e07985eab4fd9698099eea23f60d6a6fe4bdd31010`. The renderer takes the central composition from the original scan and samples the generated artwork only along the sides, including a narrow overlap for alignment. The new landscape is an interpretation by ASCII Bloom.

宽屏版以原图为底本，使用 OpenAI 图像工具补画左右两侧。原画主体沿用原图，补画区域仅在两侧及狭窄的过渡区参与字符取样。新增的云带、山脊和村庄属于现代演绎。

## Impression, Sunrise · 日出·印象

Claude Monet (1840–1926), *Impression, soleil levant*, 1872. Oil on canvas. Musée Marmottan Monet, Paris, inventory 4014.

- [Museum record](https://www.marmottan.fr/notice/4014/) · [Wikimedia Commons reproduction and rights statement](https://commons.wikimedia.org/wiki/File:Monet_-_Impression,_Sunrise.jpg) · [Original JPEG, 5773 × 4478](https://upload.wikimedia.org/wikipedia/commons/5/59/Monet_-_Impression%2C_Sunrise.jpg)
- SHA-256 of the unchanged scan stored as `Assets/Sunrise/Impression.jpg` is `c373a57866b89a161e130bfe58f94608bc7eacb4591c4a3315ef29ecde51151e`.

Wikimedia Commons identifies this reproduction with the Public Domain Mark. The ASCII palette, widescreen continuation, motion of the boats, morning mist and reflections are interpretations by ASCII Bloom. The MIT license covers the project code.

取样底本是维基共享资源的原始文件。字符配色、宽屏两侧的延展、船只和晨雾的运动以及水面反光均为 ASCII Bloom 的演绎。

## Mid-Autumn · 中秋帖

The three columns of the Mid-Autumn scroll, traditionally attributed to Wang Xianzhi, are sampled from the [public-domain reproduction](https://commons.wikimedia.org/wiki/File:ZhongQiuTie.jpg). See the [Palace Museum record](https://www.dpm.org.cn/collection/handwriting/228204.html) for the text and the attribution of the surviving copy. The four grid tables contain coverage and timing data. The stroke sequence, timing, brush pressure and water simulation are interpretations by ASCII Bloom.

《中秋帖》取样自传为王献之所书的故宫藏本。笔顺、提按和快慢按临写方式演绎，未复原历史书写过程。安装包仅含字符取样表与水波数据。

Source JPEG SHA-256 `8f5d0e9f81b484574e3ca83ea85134d44df58a1bd3401bdec9a161e1a991f8b4`.

## Nine Dragons · 九龙图

Chen Rong (陈容), *Nine dragons*, dated 1244. Handscroll, ink and colour on paper. Museum of Fine Arts, Boston, Francis Gardner Curtis Fund, accession 17.1697.

- [Museum record](https://collections.mfa.org/objects/28526) · [Wikimedia Commons file and rights statement](https://commons.wikimedia.org/wiki/File:Chen_Rong_-_Nine_Dragons.jpg) · [Original JPEG, 30020 × 1116](https://upload.wikimedia.org/wikipedia/commons/1/1c/Chen_Rong_-_Nine_Dragons.jpg)
- The unmodified file in `Assets/Dragons/NineDragons.jpg` has SHA-256 `cf6f374b978be55d8d1327b2e275cf1a9c6c608dfe43c03c89f22dcb5cc1b339`.

Wikimedia Commons marks this reproduction PD-Art and notes that rules for reproductions vary by jurisdiction. The build samples the scroll in nine overlapping windows. Their titles, crops, monochrome character mapping and motion are interpretations by ASCII Bloom. The museum does not endorse this project.

底本为波士顿美术博物馆藏南宋陈容《九龙图卷》的维基共享资源复制图。取景依手卷从右至左排列，九个景名为本次改编所拟。纹理随屏幕比例延展或裁切，云气、鳞光、水纹与龙须的动态均属现代演绎。

## Paper Crane · 纸鹤

The three-dimensional paper model, lighting and character design were created for ASCII Bloom. The geometry and renderer in `Source/Crane.metal` are covered by the project’s MIT license.

《纸鹤》为 ASCII Bloom 原创。折面、投影和纸纹由代码生成。
## Sunlit aquariums · 晴天水草缸与斗鱼

Sunlit Shoal, Spring Grove, Celadon Moon, Vermilion and Glasshouse are original code drawings in `Assets/Aquarium/Sunlit`. The eight solo fish use a curved spine, articulated membranes and procedurally painted markings. Their silhouettes and fin gestures are interpretations for the wallpaper. The movements of the sunbeams and the patterns on the sand both come from the animated surface of the water.

《晴汀》《林泉》《月白》《朱漆》和《玻璃花房》由程序构图。八尾斗鱼的姿态、鳍形与配色为壁纸演绎。水面与水底共享一套波动计算，所有字符都留在固定的网格上。
