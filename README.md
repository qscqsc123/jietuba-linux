<div align="center">

<img src="svg/%E6%89%98%E7%9B%98.svg" width="96" alt="jietuba-linux logo" />

# jietuba-linux

Screenshot, annotation, OCR, pinning, translation, and screen recording for Linux.

[![English (current)](https://img.shields.io/badge/English-2563eb?style=for-the-badge)](README.md)
[![简体中文](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-CN.md)
[![繁體中文](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-TW.md)
[![日本語](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-555555?style=for-the-badge)](README_JA.md)
[![한국어](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-555555?style=for-the-badge)](README_KO.md)

[Install on Arch](#install) · [Desktop compatibility](#desktop-support) · [Build from source](#build)

</div>

## Features

- **Capture and annotate** with a frozen selection, window and control snapping where supported, and tools for drawing, arrows, text, mosaic, spotlight, watermarks, and smart erase. Copy a selection or save it to a file. Copying a screenshot closes the selection before PNG encoding and optional auto-save finish in the background.
- **Pin images and draw on screen**. Keep a screenshot or the current clipboard content visible while you work. Move, resize, annotate, or run OCR on a pin. Use screen annotation to draw over the desktop.
- **Scroll capture** stitches overlapping views as you scroll vertically or horizontally. Switch to manual scrolling if the desktop denies automatic input.
- **Record GIF or MP4** with pause and resume. Stop to preview the recording and optionally minimize it for later. GIF previews support trimming. Encoding starts when you copy or choose a save location. Recordings are capped at 60 seconds, and MP4 can include system audio.
- **Extract text, translate, or scan codes**. Use local OCR, translate selected text, read it aloud with system voices, or detect QR codes and barcodes when ZXing is available.

Pinning works with the current clipboard contents. Clipboard history is not available in the Linux port yet.

<a name="install"></a>

## Install on Arch Linux

### Use the prebuilt package

Download the `x86_64` `.pkg.tar.zst` file from the root of the [`dev` branch](https://github.com/qscqsc123/jietuba-linux/tree/dev) and install it from the download directory.

```bash
sudo pacman -S --needed layer-shell-qt qt6-speech at-spi2-core
sudo pacman -U ./jietuba-linux-git-r*-x86_64.pkg.tar.zst
```

The prebuilt binary and its control-snapping helper link against these three libraries, even though the package metadata lists them as optional.

### Build and install with makepkg

```bash
sudo pacman -S --needed base-devel git
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
makepkg -si
```

The package includes the PP-OCR bridge and models, depends on `onnxruntime-cpu`, and replaces the old `jietuba-linux-ppocr` add-on. It also installs Tesseract with English and Simplified Chinese data, Speech Dispatcher, and eSpeak NG. For GIF and MP4 recording, install `ffmpeg` if it is missing. The [PKGBUILD](PKGBUILD) lists package dependencies.

## First capture

1. Launch **截图吧** from the application menu or run `jietuba-linux`.
2. Start a screenshot from the main window or the tray icon. Drag over the frozen screen to select a region, then annotate, copy, save, or pin it from the toolbar.
3. To record, choose GIF/MP4 from the tray menu or the capture toolbar. After stopping, use the preview to check the result before copying or saving it.

In the capture editor, `Ctrl+C` copies the selection and `Ctrl+S` saves it. Change global and in-app bindings in **Settings → Shortcuts**. Settings are stored in `~/.config/jietuba-linux/settings.ini` by default, under `$XDG_CONFIG_HOME` when set.

In screenshot settings, enable full-screen crosshairs to follow the pointer while selecting. With **Include mouse cursor** enabled, the exported image includes the pointer only if its position at capture time falls inside the selection.

<a name="desktop-support"></a>

## Desktop compatibility

| Environment or feature | What to check |
| --- | --- |
| X11 | Capture uses X11 directly when the build includes X11 support. |
| KDE Plasma on Wayland | Capture first tries KWin ScreenShot2. Launch the packaged app from the application menu so KWin can identify its desktop entry. Window snapping uses window positions captured when the screen was frozen, including fractional scaling. Control snapping also needs AT-SPI support from the target app. |
| Other Wayland desktops | Capture uses supported compositor protocols when available, then falls back to the XDG ScreenCast portal with PipeWire. If prompted, choose the display to capture. Install the portal backend for your desktop and the GStreamer PipeWire plugin if the picker or stream fails. |
| Global shortcuts and automatic scrolling | Global bindings depend on the desktop's GlobalShortcuts portal. Use the main window or tray when a binding is unavailable. Automatic scrolling needs remote input permission and the correct display selected in the portal dialog. Manual scrolling is also available. |
| Recording | Install `ffmpeg` for GIF and MP4. MP4 system audio needs PulseAudio or PipeWire's PulseAudio compatibility service and the GStreamer audio plugins. |

## OCR, translation, and speech

- **OCR**. Choose PP-OCR or Tesseract for screenshots and scroll captures in the **Screenshot** settings under **OCR**. Auto mode prefers PP-OCR when available. Pin OCR, the global region OCR action, and screenshot translation use Tesseract. Install the relevant Tesseract language data for the text you need to read.
- **Translation**. Configure DeepL, Google Cloud Translation, Youdao, or LibreTranslate. Connection testing sends `Hello, world!` to the configured service. OCR runs locally. Translation sends the text to the configured service, which can also be a self-hosted LibreTranslate instance.
- **Speech**. OCR and translation results can be read aloud. Speech Dispatcher enumerates system voices, and speech settings let you choose voices for the source and translation separately.

<a name="build"></a>

## Build from source

Install Qt 6.8 or newer (Widgets, SVG, D-Bus, Concurrent, Network, and Multimedia), CMake 3.24 or newer, a C/C++ toolchain with C++20 support, Rust/Cargo, `pkg-config`, GStreamer development libraries (core, app, and video), and Wayland client development libraries with `wayland-scanner`. Install development packages for X11, Tesseract, ZXing, Speech Dispatcher, AT-SPI, or layer-shell-qt as needed before configuring CMake.

```bash
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
cargo fetch --manifest-path cpp/linux/native_smart_erase/Cargo.toml
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target jietuba_linux_ui_preview --parallel
./build/jietuba_linux_ui_preview
```

To enable PP-OCR in a source build, install ONNX Runtime 1.24 or newer and build the bridge.

```bash
cargo build --release --locked --features load-dynamic \
  --manifest-path rust_libs/ppocr_rust/Cargo.toml --target-dir build/ppocr
install -m755 build/ppocr/release/libppocr_rust.so build/libppocr_rust.so
```

The executable in `build/` can find the repository's [`models/`](models/) directory. If `libonnxruntime.so` is outside `/usr/lib` and `/usr/local/lib`, make it available in that model directory as `libonnxruntime.so`.

## Contributing and license

Linux-specific code is in [`cpp/linux/`](cpp/linux/), the shared Qt code is in [`cpp/src/`](cpp/src/), and the Rust libraries are in [`rust_libs/`](rust_libs/). To enable Linux tests, install Qt Test and the Wayland server development library, make sure `dbus-run-session` is available, and configure CMake with `-DJIETUBA_LINUX_CAPTURE_TESTS=ON`. Build all targets and run `ctest --test-dir build --output-on-failure`.

Issues and pull requests are welcome. When reporting a capture issue, include your distribution, desktop environment, Wayland or X11 session type, display scaling, and steps to reproduce it. [Open an issue](https://github.com/qscqsc123/jietuba-linux/issues).

This community-maintained Linux port is based on [jietuba](https://github.com/1003129155/jietuba). The project is licensed under the [MIT License](LICENSE). Third-party notices are listed in [THIRD-PARTY-NOTICES.md](cpp/THIRD-PARTY-NOTICES.md).