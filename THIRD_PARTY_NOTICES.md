# Third-party notices

The protocol declarations in Native/WallpaperProtocol.h are adapted from [Driftwood](https://github.com/iamEvanYT/driftwood/tree/17565db7fb208bb5094ca49e79d07e6181fce1a1/DriftwoodWallpaperExtension). Its implementation was also a reference for the settings wire format, layer hosting and context lifecycle.

MIT License

Copyright (c) 2026 iamEvan

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.


## Implementation references

- [Aerial](https://github.com/AerialScreensaver/Aerial/tree/main/WallpaperExtension) and its [developer notes](https://aerialscreensaver.github.io/developers/) informed the distinction between a screen saver, a remote wallpaper surface, and the macOS wallpaper picker. No Aerial binaries or media are included.
- [ExtensionFoundation](https://developer.apple.com/documentation/extensionfoundation) describes Apple's app extension hosting model. The wallpaper-specific integration is private and can change across OS releases.
- The [CodexBar widget build discussion](https://github.com/steipete/CodexBar/issues/1095) and the [limit-monitor build notes](https://github.com/DjentieY/limit-monitor/blob/main/research/widget.md) were useful for diagnosing command-line extension packaging.
