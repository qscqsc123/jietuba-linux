<div align="center">

<img src="svg/%E6%89%98%E7%9B%98.svg" width="96" alt="截圖吧 Linux 版圖示" />

# jietuba-linux

截圖吧 Linux 版，支援截圖、標註、OCR、釘圖、翻譯和螢幕錄影。

[![English](https://img.shields.io/badge/English-555555?style=for-the-badge)](README.md)
[![简体中文](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-CN.md)
[![繁體中文（目前）](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-2563eb?style=for-the-badge)](README_zh-TW.md)
[![日本語](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-555555?style=for-the-badge)](README_JA.md)
[![한국어](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-555555?style=for-the-badge)](README_KO.md)

[Arch 安裝](#install) · [桌面相容性](#desktop-support) · [從原始碼建置](#build)

</div>

## 主要功能

- **截圖和標註**。在凍結的畫面上選取範圍，支援的桌面可吸附視窗和控制項。提供畫筆、箭頭、文字、馬賽克、聚光燈、浮水印和智慧擦除工具。可以複製選取範圍或另存新檔。確認複製後會先關閉選取介面，再於背景完成 PNG 編碼和選用的自動儲存。
- **釘圖和螢幕繪圖**。將截圖或目前的剪貼簿內容釘在螢幕上，可移動、縮放、標註和辨識文字，也可以直接在桌面上繪圖。
- **捲動長截圖**。手動水平或垂直捲動時，將相鄰且重疊的畫面拼接成長圖。若桌面未授權自動捲動，仍可手動捲動。
- **GIF 和 MP4 錄影**。錄影可暫停和繼續，停止後可以先預覽，也可以先最小化，稍後再處理。GIF 可修剪開頭和結尾，複製或選定儲存位置後才開始編碼。單次最長 60 秒，MP4 可錄製系統音訊。
- **辨識文字、翻譯和掃描條碼**。支援離線 OCR、文字翻譯、系統語音朗讀。建置時啟用 ZXing 後可辨識 QR Code 和條碼。

釘圖可使用目前的剪貼簿內容。Linux 版尚未提供剪貼簿歷程記錄。

<a name="install"></a>

## 在 Arch Linux 上安裝

### 安裝預先建置的套件

從 [`dev` 分支](https://github.com/qscqsc123/jietuba-linux/tree/dev)的根目錄下載 `x86_64` 的 `.pkg.tar.zst` 套件，並在下載目錄執行安裝指令。

```bash
sudo pacman -S --needed layer-shell-qt qt6-speech at-spi2-core
sudo pacman -U ./jietuba-linux-git-r*-x86_64.pkg.tar.zst
```

套件將這三個函式庫列為選用相依套件，但預先建置的程式及控制項吸附輔助程式會連結它們。

### 使用 makepkg 建置和安裝

```bash
sudo pacman -S --needed base-devel git
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
makepkg -si
```

主套件內含 PP-OCR 橋接函式庫和模型，依賴 `onnxruntime-cpu`，並取代舊的獨立套件 `jietuba-linux-ppocr`。主套件也會安裝 Tesseract 及簡體中文和英文的語言資料、Speech Dispatcher 和 eSpeak NG。GIF 和 MP4 錄影需要 `ffmpeg`，若尚未安裝請另外安裝。相依套件清單請見 [PKGBUILD](PKGBUILD)。

## 快速上手

1. 從應用程式選單開啟「截图吧」，或執行 `jietuba-linux`。
2. 從主視窗或系統匣啟動截圖，在凍結畫面上拖曳選取範圍，再使用工具列標註、複製、儲存或釘圖。
3. 從系統匣選單或截圖工具列選擇 GIF/MP4 錄影。停止後可先預覽，再複製或儲存。

在截圖編輯器中，`Ctrl+C` 可複製選取範圍，`Ctrl+S` 可儲存。全域與應用程式內的快速鍵可在「設定 → 快速鍵」中調整。預設設定檔為 `~/.config/jietuba-linux/settings.ini`，若已設定 `$XDG_CONFIG_HOME`，就會使用對應目錄。

在截圖設定中啟用全螢幕十字線後，選取範圍時定位線會跟著滑鼠移動。啟用「包含滑鼠游標」後，只有截圖當下的游標位置在選取範圍內，匯出的影像才會包含游標。

<a name="desktop-support"></a>

## 桌面相容性

| 環境或功能 | 使用條件 |
| --- | --- |
| X11 | 建置時啟用 X11 支援即可直接擷取畫面。 |
| KDE Plasma Wayland | 優先嘗試 KWin ScreenShot2。建議從應用程式選單啟動已安裝的程式，讓 KWin 辨識桌面項目。視窗吸附使用凍結畫面時記錄的位置，支援分數縮放。控制項吸附也需要目標應用程式支援 AT-SPI。 |
| 其他 Wayland 桌面 | 優先使用合成器支援的擷取協定，也可退回 XDG ScreenCast 入口介面和 PipeWire。出現授權對話框時，請選擇要擷取的顯示器。選擇器或串流無法使用時，請檢查桌面對應的入口介面後端與 GStreamer 的 PipeWire 外掛。 |
| 全域快速鍵及自動捲動 | 全域快速鍵依賴桌面的 GlobalShortcuts 入口介面。若快速鍵無法使用，可改用主視窗或系統匣。自動捲動需要授權遠端輸入，並在對話框選擇長截圖所在的顯示器。也可手動捲動。 |
| 錄影 | GIF 和 MP4 需要 `ffmpeg`。MP4 系統音訊需要 PulseAudio 或 PipeWire 的 PulseAudio 相容服務，以及 GStreamer 音訊外掛。 |

## OCR、翻譯和朗讀

- **OCR**。在「設定 → 截圖 → OCR」為截圖和捲動長截圖選用 PP-OCR 或 Tesseract。自動模式優先使用可用的 PP-OCR。釘圖辨識、全域框選 OCR 和截圖翻譯使用 Tesseract，請安裝相應的語言資料。
- **翻譯**。可以設定 DeepL、Google Cloud Translation、有道或 LibreTranslate。「測試連線」會向目前的服務傳送 `Hello, world!`。OCR 在本機執行，翻譯會將文字傳送給你設定的服務，也可以使用自行架設的 LibreTranslate。
- **朗讀**。可以朗讀 OCR 結果、原文和譯文。Speech Dispatcher 提供系統語音清單，可分別設定原文和譯文的語音。

<a name="build"></a>

## 從原始碼建置

需要 Qt 6.8 或更新版本（Widgets、SVG、D-Bus、Concurrent、Network 和 Multimedia）、CMake 3.24 或更新版本、支援 C++20 的 C/C++ 工具鏈、Rust/Cargo、`pkg-config`、GStreamer 開發函式庫（core、app 和 video），以及 Wayland 用戶端開發函式庫與 `wayland-scanner`。可在設定 CMake 前依需求安裝 X11、Tesseract、ZXing、Speech Dispatcher、AT-SPI 或 layer-shell-qt 的開發套件。

```bash
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
cargo fetch --manifest-path cpp/linux/native_smart_erase/Cargo.toml
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target jietuba_linux_ui_preview --parallel
./build/jietuba_linux_ui_preview
```

若要在自行建置的版本中使用 PP-OCR，請準備 ONNX Runtime 1.24 或更新版本，並建置橋接函式庫。

```bash
cargo build --release --locked --features load-dynamic \
  --manifest-path rust_libs/ppocr_rust/Cargo.toml --target-dir build/ppocr
install -m755 build/ppocr/release/libppocr_rust.so build/libppocr_rust.so
```

`build/` 裡的執行檔可找到儲存庫的 [`models/`](models/) 目錄。如果 `libonnxruntime.so` 不在 `/usr/lib` 或 `/usr/local/lib`，請以 `libonnxruntime.so` 為檔名放入該模型目錄。

## 貢獻與授權

Linux 專用程式碼位於 [`cpp/linux/`](cpp/linux/)，共用 Qt 程式碼位於 [`cpp/src/`](cpp/src/)，Rust 函式庫位於 [`rust_libs/`](rust_libs/)。執行 Linux 測試需要 Qt Test、Wayland 伺服器端開發函式庫及 `dbus-run-session`。設定 CMake 時加上 `-DJIETUBA_LINUX_CAPTURE_TESTS=ON`，建置所有目標後執行 `ctest --test-dir build --output-on-failure`。

歡迎提出 Issue 或 Pull Request。回報截圖問題時，請附上發行版、桌面環境、Wayland 或 X11 工作階段類型、顯示縮放比例和重現步驟。[提出 Issue](https://github.com/qscqsc123/jietuba-linux/issues)。

本專案是基於 [jietuba](https://github.com/1003129155/jietuba) 的社群維護 Linux 移植版，採用 [MIT 授權條款](LICENSE)。第三方授權請見 [THIRD-PARTY-NOTICES.md](cpp/THIRD-PARTY-NOTICES.md)。