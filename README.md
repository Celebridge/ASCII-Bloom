<p align="center">
  <img src="Preview/Icon.png" width="100" alt="ASCII Bloom pixel black hole">
</p>
<h1 align="center">ASCII Bloom</h1>
<p align="center">A black hole drawn with stationary characters on your Mac desktop and Lock Screen.</p>
<p align="center">
  <a href="https://github.com/Celebridge/ASCII-Bloom/releases/latest"><strong>Download for Apple silicon</strong></a> ·
  <a href="README.zh-CN.md">简体中文</a> ·
  <a href="#build-from-source">Build from source</a> ·
  <a href="LICENSE">MIT</a>
</p>

![Orbit, an animated monochrome black hole formed by changing ASCII glyphs](Preview/Orbit.gif)

Look closely at any one character. Its position and size stay the same. As the disk rotates, the character changes from a dot to a bracket, a number or a bright `@`. From a distance, those substitutions look like light flowing around a black hole.

[See the characters up close](Preview/Orbit-detail.png) · [Full 5K frame](Preview/Orbit-5K.png)

## Install

The first public build targets **Apple silicon**. The full desktop and Lock Screen experience was tested on **macOS 27.2.1**, on one 5K display. The native extension uses private macOS APIs. It also targets macOS 26, which has not been tested.

1. Download the **arm64 DMG** from [Releases](https://github.com/Celebridge/ASCII-Bloom/releases/latest), drag **ASCII Bloom** to **Applications** and eject the disk image.
2. Open **ASCII Bloom** from Applications. The desktop animation starts immediately. Click the Dock icon to reopen the controls, or use the black hole in the menu bar.
3. To use Orbit on the Lock Screen, open **System Settings → Wallpaper → ASCII Bloom** and choose **Orbit**. Under **Screen Saver**, select **Custom** and choose the same scene. Keep the app in Applications while it is selected.

**Distribution note.** The build is signed locally (ad hoc) and has not been notarized by Apple. macOS may block a downloaded copy. You can [build locally](#build-from-source) without changing security settings. [Apple’s guidance on opening apps](https://support.apple.com/en-us/102445)

## Three scenes

**Orbit** follows light rays through a simplified model of a non-rotating black hole. The same clock drives the native wallpaper and screen saver. The disk brightens in idle mode, leaves room for the system clock and login controls, and sends a ripple outward on wake. macOS handles authentication.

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

First change both Wallpaper and Screen Saver to other choices in System Settings. Turn off **Open at login** if enabled, then quit ASCII Bloom. Replace or remove the app in Applications. If you upgrade, open the new version and reselect Orbit. If macOS keeps an old wallpaper connection, logging out and back in after saving your work can refresh it.

The cold-boot login screen, multiple users and per-Space or mixed-display assignments are outside the tested setup. If a future system update breaks the provider, use the desktop-only build.

[Report a problem](https://github.com/Celebridge/ASCII-Bloom/issues/new) · [Rendering and lifecycle notes (中文)](Docs/Architecture.md) · [Third-party notices](THIRD_PARTY_NOTICES.md)

## License

[MIT](LICENSE) © 2026 Celebridge. Includes protocol declarations adapted from [Driftwood](https://github.com/iamEvanYT/driftwood). Thanks to the [Aerial developers](https://aerialscreensaver.github.io/developers/) for sharing their work on macOS screen savers.
