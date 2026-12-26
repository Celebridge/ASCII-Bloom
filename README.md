<p align="center">
  <img src="Preview/Icon.png" width="100" alt="ASCII Bloom pixel black hole">
</p>
<h1 align="center">ASCII Bloom</h1>
<p align="center">Seven animated ASCII wallpapers for the Mac desktop and Lock Screen. Every character stays in place.</p>
<p align="center">
  <a href="https://github.com/Celebridge/ASCII-Bloom/releases/latest"><strong>Download for Apple silicon</strong></a> ·
  <a href="README.zh-CN.md">简体中文</a> ·
  <a href="#build-from-source">Build from source</a> ·
  <a href="LICENSE">MIT</a>
</p>

| [Nine Dragons](Docs/Paper.md#nine-dragons) | [Paper Crane](Docs/Paper.md#paper-crane) |
| --- | --- |
| ![A dragon surfaces between curling waves of silver characters](Preview/Dragons.webp) | ![Light crosses the folds of an origami crane](Preview/Crane.webp) |
| **[The Starry Night](Docs/Starry.md)** | **[The Great Wave](Docs/Kanagawa.md)** |
| ![Two currents curl through Van Gogh’s night sky](Preview/Starry.gif) | ![Hokusai’s crest sways above three boats and Mount Fuji](Preview/Kanagawa.gif) |

Choose a wallpaper in **ASCII Bloom** and set its **Density**. Each of the seven scenes remembers its own setting. Try a sparse grid to see the characters or a finer one to bring out brushwork and ripples.

In The Starry Night, The Great Wave and Impression, Sunrise, select **Print frame** to see the original composition at the golden ratio of the loop, ten seconds in at normal speed.

![Orbit, an animated monochrome black hole formed by changing ASCII glyphs](Preview/Orbit.gif)

Look closely at any one character. Its position and size stay the same. As the disk rotates, the character changes from a dot to a bracket, a number or a bright `@`. From a distance, those substitutions look like light flowing around a black hole.

[See the characters up close](Preview/Orbit-detail.png) · [Full 5K frame](Preview/Orbit-5K.png)

## Install

The download is for **Apple silicon**. Earlier versions of Orbit, The Great Wave and The Starry Night were tested on the desktop with **macOS 27.2.1** and one 5K display. We tested locking and unlocking with Orbit and The Starry Night, and display wake with Orbit. All seven scenes passed extension snapshot tests on macOS 27.3. The two new scenes have not been tested through a physical lock and unlock. The native extension uses private macOS APIs and targets macOS 26 or later. Compatibility with macOS 26 remains unverified.

1. Download the **arm64 DMG** from [Releases](https://github.com/Celebridge/ASCII-Bloom/releases/latest), drag **ASCII Bloom** to **Applications** and eject the disk image.
2. Open **ASCII Bloom** from Applications. The desktop animation starts immediately. Click the Dock icon to reopen the controls, or use the black hole in the menu bar.
3. To use any of the seven wallpapers on the Lock Screen, open **System Settings → Wallpaper → ASCII Bloom** and choose a scene. Under **Screen Saver**, select **Custom** and choose the same scene. Keep the app in Applications while it is selected.

**Distribution note.** The build is signed locally (ad hoc) and has not been notarized by Apple. macOS may block a downloaded copy. You can [build locally](#build-from-source) without changing security settings. [Apple’s guidance on opening apps](https://support.apple.com/en-us/102445)

## The ninth light

On a 16:9 display, set both Wallpaper and Screen Saver to **The Starry Night**. Lock your Mac and watch the village for a few seconds. When you unlock it, follow the butterfly. She makes one wide spiral across the sky and settles on the cypress. There’s a smaller secret if you look closely.

All four density settings support the flight on a 16:9 display.

## Seven scenes

**[Nine Dragons](Docs/Paper.md#nine-dragons)** opens Chen Rong’s handscroll at the seventh dragon. Follow its whiskers to the breaking wave, then watch the eddy on the left. The chapter menu lets you stay with any of the [nine views](Docs/Paper.md#九龙图). Each one runs for 36 seconds. [Artwork and source](ARTWORKS.md#nine-dragons--九龙图)

**[Paper Crane](Docs/Paper.md#paper-crane)** is an original folded-paper model. A breeze flexes the wings and shifts the shadow on the dark table. Every 24 seconds, a strip of light crosses the folds. Three breezes make one full loop.

[Look closely at the dragon’s whiskers](Preview/Dragon-detail.png) · [5K benchmarks](Docs/Performance.md) · [Download the full motion previews](https://github.com/Celebridge/ASCII-Bloom/releases/tag/v1.9.0)

**[Mid-Autumn](Assets/Inkwell/README.md)** traces 22 characters in three columns, beginning on the right. Unlock to watch the brush push water aside. The finished scroll stays until you lock your Mac, when water rushes in from the lower right and carries the ink away. A small ink butterfly rests at the lower left after the last stroke. Toggle **Show butterfly** in the controls or menu bar to keep just the calligraphy. Select **Full scroll** to see the completed work.

![Mid-Autumn calligraphy in ivory ASCII on charcoal](Preview/Inkwell.png)

**[Impression, Sunrise](Docs/Sunrise.md)** brings Monet’s harbour to life. Watch the oar disturb the reflection of the sun as the boats drift through the mist. The public build uses no location data.

![Sunlight on the rippling harbour](Preview/Sunrise.gif)

**[The Starry Night](Docs/Starry.md)** follows Van Gogh’s brushwork in two curling currents of light. The crescent stays still as the cypress tips sway and eight small groups of windows flicker. On wide screens, the central composition comes from the original scan. AI-generated extensions continue the sky and landscape at both sides. [Artwork and source](ARTWORKS.md)

**[The Great Wave](Docs/Kanagawa.md)** translates Hokusai’s woodblock print into a fixed grid of ASCII characters. Light travels along the ink lines beneath the boats. Adjust the crest motion from 0% to 100% without changing the currents. The default is 25%. [Artwork and source](ARTWORKS.md)

**Orbit** defaults to a 720 × 252 grid on a 16:9 display. Try 0.5× and watch the outer edge of the wider disk. The renderer follows light rays through a simplified model of a non-rotating black hole. The same clock drives the native wallpaper and screen saver. The disk brightens in idle mode, leaves room for the system clock and login controls, and sends a ripple outward on wake. macOS handles authentication.

## Controls

- Orbit, Mid-Autumn, Nine Dragons and Paper Crane show column presets for 16:9 displays. The other three paintings offer Low, Standard, High and Ultra. Use the app or menu bar to change density.
- Change speed and brightness, pause, or enable **Open at login**. Login launch is opt-in.
- Closing the controls keeps the app running. Quitting removes the desktop overlay. A wallpaper chosen in System Settings can keep running independently.
- Rendering is local. The app does not need an account, network service, camera, screen recording or keystroke access. It reads the system wallpaper selection to avoid drawing twice.

## Build from source

Use a Mac with Apple Command Line Tools, Python 3 and a Metal-capable GPU. The default build uses the current Mac's architecture. No external package manager is needed.

```sh
git clone https://github.com/Celebridge/ASCII-Bloom.git
cd ASCII-Bloom
./build.sh
open .
```

Move the resulting **ASCII Bloom.app** to Applications before opening it. Keep one installed copy, including when upgrading. To build just the desktop app without the private wallpaper extension, use a separate destination.

```sh
BLOOM_NATIVE=0 BLOOM_OUTPUT="build/Desktop/ASCII Bloom.app" ./build.sh
```

Run `./Tests/run.sh` to check grid stability, loop boundaries, timing and interrupted transitions. Use `./Tests/paper.sh` to check all nine views, the crane and scene switching, or `./Tests/bench.sh` for off-screen timings. On a compatible Mac, `./Tests/native.sh` exercises the remote surface and snapshot types without locking the screen. `./Tests/icon.sh` checks the compiled icon assets. Use `./Scripts/package.sh` to make a disk image and SHA-256 file from a local build.

## Upgrade or uninstall

First change both Wallpaper and Screen Saver to other choices in System Settings. Turn off **Open at login** if enabled, then quit ASCII Bloom. Replace or remove the app in Applications. If you upgrade, open the new version and reselect the scene. If macOS keeps an old wallpaper connection, logging out and back in after saving your work can refresh it.

The cold-boot login screen, multiple users and per-Space or mixed-display assignments are outside the tested setup. If a future system update breaks the provider, use the desktop-only build.

[Report a problem](https://github.com/Celebridge/ASCII-Bloom/issues/new) · [Rendering and lifecycle notes (中文)](Docs/Architecture.md) · [Third-party notices](THIRD_PARTY_NOTICES.md)

## License

Code © 2026 Celebridge under the [MIT license](LICENSE). See [artwork sources and rights](ARTWORKS.md) for the reproductions and widescreen extension. Includes protocol declarations adapted from [Driftwood](https://github.com/iamEvanYT/driftwood). Thanks to the [Aerial developers](https://aerialscreensaver.github.io/developers/) for sharing their work on macOS screen savers.
