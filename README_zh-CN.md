<div align="center">

<img src="svg/%E6%89%98%E7%9B%98.svg" width="96" alt="截图吧 Linux 版图标" />

# jietuba-linux

截图吧 Linux 版，支持截图、标注、OCR、钉图、翻译和录屏。

[![English](https://img.shields.io/badge/English-555555?style=for-the-badge)](README.md)
[![简体中文（当前）](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-2563eb?style=for-the-badge)](README_zh-CN.md)
[![繁體中文](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-TW.md)
[![日本語](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-555555?style=for-the-badge)](README_JA.md)
[![한국어](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-555555?style=for-the-badge)](README_KO.md)

[Arch 安装](#install) · [桌面兼容性](#desktop-support) · [从源码构建](#build)

</div>

## 主要功能

- **截图和标注**。在冻结画面上框选，支持的桌面可吸附窗口和控件。提供画笔、箭头、文字、马赛克、聚光灯、水印和智能擦除。可复制选区或另存为文件。确认复制后选区先关闭，PNG 编码和可选的自动保存随后在后台完成。
- **钉图和屏幕绘制**。把截图或当前剪贴板内容钉在屏幕上，可以移动、缩放、标注和识别文字，也可以直接在桌面上绘制。
- **滚动长截图**。手动横向或纵向滚动时，把相邻的重叠画面拼接成长图。桌面未授权自动滚动时，仍可手动滚动。
- **GIF 和 MP4 录屏**。录制可暂停、继续，停止后先预览，也可以暂时最小化留待之后处理。GIF 可裁剪首尾，复制或选定保存位置后才开始编码。单次最长 60 秒，MP4 可录制系统声音。
- **识字、翻译和扫码**。支持离线 OCR、文字翻译、系统语音朗读。构建时启用 ZXing 后可识别二维码和条形码。

钉图可以使用当前剪贴板内容。Linux 版暂未提供剪贴板历史。

<a name="install"></a>

## 在 Arch Linux 上安装

### 安装预编译包

从 [`dev` 分支](https://github.com/qscqsc123/jietuba-linux/tree/dev)根目录下载 `x86_64` 的 `.pkg.tar.zst` 安装包，在下载目录执行安装命令。

```bash
sudo pacman -S --needed layer-shell-qt qt6-speech at-spi2-core
sudo pacman -U ./jietuba-linux-git-r*-x86_64.pkg.tar.zst
```

预编译程序和控件吸附辅助程序会链接以上三个库，虽然安装包元数据将它们列为可选依赖。

### 使用 makepkg 构建并安装

```bash
sudo pacman -S --needed base-devel git
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
makepkg -si
```

主包内含 PP-OCR 桥接库和模型，依赖 `onnxruntime-cpu`，并替换旧版独立扩展 `jietuba-linux-ppocr`。主包也会安装 Tesseract 及简中和英文语言数据、Speech Dispatcher 和 eSpeak NG。GIF 和 MP4 录屏需要 `ffmpeg`，如未安装请另行安装。依赖清单见 [PKGBUILD](PKGBUILD)。

## 快速上手

1. 在应用菜单打开「截图吧」，或运行 `jietuba-linux`。
2. 从主窗口或托盘启动截图，在冻结画面上拖动框选，再通过工具栏标注、复制、保存或钉图。
3. 从托盘菜单或截图工具栏选择 GIF/MP4 录制。停止后可先在预览中检查结果，再复制或保存。

在截图编辑器中，`Ctrl+C` 复制选区，`Ctrl+S` 保存。可在「设置 → 快捷键」修改全局和应用内快捷键。配置默认保存在 `~/.config/jietuba-linux/settings.ini`，设置了 `$XDG_CONFIG_HOME` 时会使用对应目录。

在截图设置中开启全屏十字线后，定位线会在框选时跟随鼠标。开启「包含鼠标指针」后，只有截图时鼠标指针的位置落在选区内，导出图才会包含指针。

<a name="desktop-support"></a>

## 桌面兼容性

| 环境或功能 | 使用条件 |
| --- | --- |
| X11 | 构建时启用 X11 支持后，可直接截图。 |
| KDE Plasma Wayland | 优先尝试 KWin ScreenShot2。建议从应用菜单启动已安装的程序，便于 KWin 识别桌面入口。窗口吸附使用画面冻结时记录的位置，支持分数缩放。控件吸附还依赖目标应用的 AT-SPI 支持。 |
| 其他 Wayland 桌面 | 优先使用合成器提供的截图协议，也可回退到 XDG ScreenCast 门户和 PipeWire。出现授权对话框时选择要截图的显示器。选择器或屏幕流无法使用时，检查桌面对应的门户后端和 GStreamer 的 PipeWire 插件。 |
| 全局快捷键和自动滚动 | 全局快捷键依赖桌面的 GlobalShortcuts 门户。快捷键不可用时，可从主窗口或托盘操作。自动滚动需要在门户中授权远程输入并选择长截图所在的显示器，也可手动滚动。 |
| 录屏 | GIF 和 MP4 需要 `ffmpeg`。MP4 录制系统声音需要 PulseAudio 或 PipeWire 的 PulseAudio 兼容服务，以及 GStreamer 音频插件。 |

## OCR、翻译和朗读

- **OCR**。在「设置 → 截图 → OCR」为截图和长截图选择 PP-OCR 或 Tesseract。自动模式优先使用可用的 PP-OCR。钉图识字、全局框选 OCR 和截图翻译使用 Tesseract，请安装所需的 Tesseract 语言数据。
- **翻译**。可配置 DeepL、Google Cloud Translation、有道或 LibreTranslate。「测试连接」会向当前服务发送 `Hello, world!`。OCR 在本机处理，翻译会将文字发送给所配置的服务，也可以使用自建的 LibreTranslate。
- **朗读**。可朗读 OCR 识别结果、翻译原文和译文。Speech Dispatcher 提供系统语音列表，可在设置中为原文和译文分别选择语音。

<a name="build"></a>

## 从源码构建

需要 Qt 6.8 及以上（Widgets、SVG、D-Bus、Concurrent、Network 和 Multimedia）、CMake 3.24 及以上、支持 C++20 的 C/C++ 工具链、Rust/Cargo、`pkg-config`、GStreamer 开发库（core、app 和 video），以及 Wayland 客户端开发库和 `wayland-scanner`。按需在配置 CMake 前安装 X11、Tesseract、ZXing、Speech Dispatcher、AT-SPI 或 layer-shell-qt 的开发包。

```bash
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
cargo fetch --manifest-path cpp/linux/native_smart_erase/Cargo.toml
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target jietuba_linux_ui_preview --parallel
./build/jietuba_linux_ui_preview
```

源码构建如需使用 PP-OCR，请准备 ONNX Runtime 1.24 或更新版本，再构建桥接库。

```bash
cargo build --release --locked --features load-dynamic \
  --manifest-path rust_libs/ppocr_rust/Cargo.toml --target-dir build/ppocr
install -m755 build/ppocr/release/libppocr_rust.so build/libppocr_rust.so
```

`build/` 中的程序可找到仓库的 [`models/`](models/) 目录。如果 `libonnxruntime.so` 不在 `/usr/lib` 或 `/usr/local/lib`，可将其放到模型目录中，文件名使用 `libonnxruntime.so`。

## 贡献与许可证

Linux 专用代码位于 [`cpp/linux/`](cpp/linux/)，共用 Qt 代码位于 [`cpp/src/`](cpp/src/)，Rust 库位于 [`rust_libs/`](rust_libs/)。运行 Linux 测试需要 Qt Test、Wayland 服务端开发库和 `dbus-run-session`。配置 CMake 时加上 `-DJIETUBA_LINUX_CAPTURE_TESTS=ON`，构建所有目标后运行 `ctest --test-dir build --output-on-failure`。

欢迎提交 Issue 或 Pull Request。报告截图问题时，请附上发行版、桌面环境、Wayland 或 X11 会话类型、显示缩放和复现步骤。[提交 Issue](https://github.com/qscqsc123/jietuba-linux/issues)。

本项目是基于 [jietuba](https://github.com/1003129155/jietuba) 的社区维护 Linux 移植版，采用 [MIT 许可证](LICENSE)。第三方许可见 [THIRD-PARTY-NOTICES.md](cpp/THIRD-PARTY-NOTICES.md)。