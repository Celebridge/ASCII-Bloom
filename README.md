<p align="center">
  <img src="Preview/Icon.png" width="100" alt="ASCII Bloom pixel black hole">
</p>
<h1 align="center">ASCII Bloom</h1>
<p align="center">Watch the sky turn, the wave rise and light bend around a black hole. The characters stay in place.</p>
<p align="center">
  <a href="https://github.com/Celebridge/ASCII-Bloom/releases/latest"><strong>Download for Apple silicon</strong></a> ·
  <a href="README.zh-CN.md">简体中文</a> ·
  <a href="#build-from-source">Build from source</a> ·
  <a href="LICENSE">MIT</a>
</p>

| [The Starry Night](Docs/Starry.md) | [The Great Wave](Docs/Kanagawa.md) |
| --- | --- |
| ![Two currents curl through Van Gogh’s night sky](Preview/Starry.gif) | ![Hokusai’s crest sways above three boats and Mount Fuji](Preview/Kanagawa.gif) |

ASCII Bloom brings animated ASCII scenes to the Mac desktop and Lock Screen. Each painting returns to its original composition in ASCII at **61.8034%** of every loop. That’s exactly ten seconds at normal speed. Select **Print frame** to pause there.

![Orbit, an animated monochrome black hole formed by changing ASCII glyphs](Preview/Orbit.gif)

Look closely at any one character. Its position and size stay the same. As the disk rotates, the character changes from a dot to a bracket, a number or a bright `@`. From a distance, those substitutions look like light flowing around a black hole.

[See the characters up close](Preview/Orbit-detail.png) · [Full 5K frame](Preview/Orbit-5K.png)

## Install

The download is for **Apple silicon**. Earlier versions of Orbit, The Great Wave and The Starry Night were tested on the desktop with **macOS 27.2.1** and one 5K display. We tested locking and unlocking with Orbit and The Starry Night, and display wake with Orbit. All four native scenes have passed extension snapshot tests. The native extension uses private macOS APIs and targets macOS 26 or later. Compatibility with macOS 26 remains unverified.

1. Download the **arm64 DMG** from [Releases](https://github.com/Celebridge/ASCII-Bloom/releases/latest), drag **ASCII Bloom** to **Applications** and eject the disk image.
2. Open **ASCII Bloom** from Applications. The desktop animation starts immediately. Click the Dock icon to reopen the controls, or use the black hole in the menu bar.
3. To use Orbit, The Great Wave, Impression, Sunrise or The Starry Night on the Lock Screen, open **System Settings → Wallpaper → ASCII Bloom** and choose a scene. Under **Screen Saver**, select **Custom** and choose the same scene. Keep the app in Applications while it is selected.

**Distribution note.** The build is signed locally (ad hoc) and has not been notarized by Apple. macOS may block a downloaded copy. You can [build locally](#build-from-source) without changing security settings. [Apple’s guidance on opening apps](https://support.apple.com/en-us/102445)

## The ninth light

On a 16:9 display, set both Wallpaper and Screen Saver to **The Starry Night**. Lock your Mac and watch the village for a few seconds. When you unlock it, follow the butterfly. She makes one wide spiral across the sky and settles on the cypress. There’s a smaller secret if you look closely.

The flight uses the 575 × 202 grid. Other grid sizes keep the original animated painting.

## Six scenes

**[Impression, Sunrise](Docs/Sunrise.md)** brings Monet’s harbour to life. Watch the oar disturb the reflection of the sun as the boats drift through the mist. The public build uses no location data.

![Sunlight on the rippling harbour](Preview/Sunrise.gif)

**[The Starry Night](Docs/Starry.md)** follows Van Gogh’s brushwork in two curling currents of light. The crescent stays still as the cypress tips sway and eight small groups of windows flicker. On wide screens, the central composition comes from the original scan. AI-generated extensions continue the sky and landscape at both sides. [Artwork and source](ARTWORKS.md)

**[The Great Wave](Docs/Kanagawa.md)** translates Hokusai’s woodblock print into a fixed grid of ASCII characters. Light travels along the ink lines beneath the boats. Adjust the crest motion from 0% to 100% without changing the currents. The default is 25%. [Artwork and source](ARTWORKS.md)

**Orbit** uses a 720 × 252 grid on a 16:9 display. Try 0.5× and watch the outer edge of the wider disk. The renderer follows light rays through a simplified model of a non-rotating black hole. The same clock drives the native wallpaper and screen saver. The disk brightens in idle mode, leaves room for the system clock and login controls, and sends a ripple outward on wake. macOS handles authentication.

| Wings | Code Rain |
| --- | --- |
| ![A butterfly made of cyan and violet code](Preview/Wings.png) | ![Columns of green ASCII text](Preview/Rain.png) |
| Characters fold into a pair of moving wings. | Layers of green code fall at different speeds. |

Wings and Code Rain are desktop-only. Selecting them leaves your system Lock Screen choice in place.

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

Run `./Tests/run.sh` to check grid stability, loop boundaries, timing and interrupted transitions. On a compatible Mac, `./Tests/native.sh` exercises the remote surface and snapshot types without locking the screen. `./Tests/icon.sh` checks the compiled icon assets. Use `./Scripts/package.sh` to make a disk image and SHA-256 file from a local build.

## Upgrade or uninstall

First change both Wallpaper and Screen Saver to other choices in System Settings. Turn off **Open at login** if enabled, then quit ASCII Bloom. Replace or remove the app in Applications. If you upgrade, open the new version and reselect the scene. If macOS keeps an old wallpaper connection, logging out and back in after saving your work can refresh it.

The cold-boot login screen, multiple users and per-Space or mixed-display assignments are outside the tested setup. If a future system update breaks the provider, use the desktop-only build.

[Report a problem](https://github.com/Celebridge/ASCII-Bloom/issues/new) · [Rendering and lifecycle notes (中文)](Docs/Architecture.md) · [Third-party notices](THIRD_PARTY_NOTICES.md)

## License

Code © 2026 Celebridge under the [MIT license](LICENSE). See [artwork sources and rights](ARTWORKS.md) for the reproductions and widescreen extension. Includes protocol declarations adapted from [Driftwood](https://github.com/iamEvanYT/driftwood). Thanks to the [Aerial developers](https://aerialscreensaver.github.io/developers/) for sharing their work on macOS screen savers.
