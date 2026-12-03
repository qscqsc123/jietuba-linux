<div align="center">

<img src="svg/%E6%89%98%E7%9B%98.svg" width="96" alt="jietuba-linux のロゴ" />

# jietuba-linux

Linux 向けのスクリーンショット、注釈、OCR、ピン留め、翻訳、画面録画ツールです。

[![English](https://img.shields.io/badge/English-555555?style=for-the-badge)](README.md)
[![简体中文](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-CN.md)
[![繁體中文](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-TW.md)
[![日本語（表示中）](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-2563eb?style=for-the-badge)](README_JA.md)
[![한국어](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-555555?style=for-the-badge)](README_KO.md)

[Arch Linux へのインストール](#install) · [デスクトップの互換性](#desktop-support) · [ソースからビルド](#build)

</div>

## 主な機能

- **スクリーンショットと注釈**。静止した画面上で範囲を選択できます。対応する環境ではウィンドウやコントロールにスナップします。ペン、矢印、テキスト、モザイク、スポットライト、透かし、スマート消去を使えます。選択範囲はコピーまたはファイルに保存できます。コピーを確定すると選択画面が閉じ、PNG のエンコードと任意の自動保存がバックグラウンドで行われます。
- **ピン留めと画面描画**。スクリーンショットや現在のクリップボードの内容を画面に固定できます。固定した画像は移動、拡大・縮小、注釈、OCR が可能です。デスクトップに直接描画することもできます。
- **スクロールキャプチャ**。縦または横にスクロールして、重なりのある画像を結合します。自動スクロールが許可されないときは手動でスクロールできます。
- **GIF と MP4 の録画**。一時停止と再開ができ、停止後はプレビューで確認できます。プレビューを最小化して後から作業を再開することもできます。GIF は前後をトリミングできます。コピーするか保存先を確定するとエンコードが始まります。1 回の録画は最長 60 秒で、MP4 ではシステム音声も収録できます。
- **文字認識、翻訳、コード読み取り**。ローカル OCR、テキスト翻訳、システム音声による読み上げに対応します。ZXing が利用できる場合は QR コードやバーコードも読み取れます。

現在のクリップボードの内容はピン留めできます。Linux 版ではクリップボード履歴はまだ利用できません。

<a name="install"></a>

## Arch Linux へのインストール

### ビルド済みパッケージを使う

[`dev` ブランチ](https://github.com/qscqsc123/jietuba-linux/tree/dev)のルートから `x86_64` 用の `.pkg.tar.zst` をダウンロードし、ダウンロード先で実行します。

```bash
sudo pacman -S --needed layer-shell-qt qt6-speech at-spi2-core
sudo pacman -U ./jietuba-linux-git-r*-x86_64.pkg.tar.zst
```

パッケージでは上記 3 つが任意の依存関係として記載されていますが、ビルド済みの実行ファイルとコントロールへのスナップを行う補助プログラムはこれらのライブラリにリンクしています。

### makepkg でビルドしてインストールする

```bash
sudo pacman -S --needed base-devel git
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
makepkg -si
```

パッケージには PP-OCR のブリッジライブラリとモデルが含まれます。`onnxruntime-cpu` に依存し、旧追加パッケージ `jietuba-linux-ppocr` を置き換えます。Tesseract と英語・簡体字中国語の言語データ、Speech Dispatcher、eSpeak NG もインストールされます。GIF と MP4 の録画には `ffmpeg` が必要です。依存関係は [PKGBUILD](PKGBUILD) を参照してください。

## 使い始める

1. アプリケーションメニューから「截图吧」を開くか、`jietuba-linux` を実行します。
2. メインウィンドウまたはトレイアイコンからキャプチャを開始します。静止した画面上でドラッグして範囲を選び、ツールバーで注釈、コピー、保存、ピン留めを行います。
3. 録画するには、トレイメニューまたはキャプチャ用ツールバーから GIF/MP4 録画を選択します。停止後にプレビューで確認してから、コピーまたは保存できます。

キャプチャ編集画面では `Ctrl+C` で選択範囲をコピーし、`Ctrl+S` で保存します。グローバルおよびアプリ内のキー割り当ては「設定 → ショートカット」で変更できます。設定ファイルの既定の場所は `~/.config/jietuba-linux/settings.ini` です。`$XDG_CONFIG_HOME` が設定されている場合は、そのディレクトリが使われます。

スクリーンショットの設定で全画面十字線を有効にすると、範囲を選択する間、十字線がポインターを追従します。マウスカーソルを含める設定では、キャプチャ時のカーソル位置が選択範囲内にある場合に限り、出力画像にカーソルが含まれます。

<a name="desktop-support"></a>

## デスクトップの互換性

| 環境または機能 | 確認事項 |
| --- | --- |
| X11 | X11 サポートを有効にしてビルドすると、X11 から直接キャプチャできます。 |
| KDE Plasma の Wayland セッション | 最初に KWin ScreenShot2 を試します。KWin がデスクトップエントリを識別できるよう、インストールしたアプリをアプリケーションメニューから起動してください。ウィンドウへのスナップには画面を静止した時点の位置を使い、分数スケーリングにも対応します。コントロールへのスナップには対象アプリの AT-SPI 対応も必要です。 |
| その他の Wayland デスクトップ | コンポジターが対応していればそのキャプチャプロトコルを使い、利用できない場合は XDG ScreenCast ポータルと PipeWire に切り替えます。許可画面が出たら対象のディスプレイを選びます。選択画面やストリームが動作しない場合は、使用中のデスクトップ向けのポータルバックエンドと GStreamer の PipeWire プラグインを確認してください。 |
| グローバルショートカットと自動スクロール | グローバルショートカットにはデスクトップの GlobalShortcuts ポータルが必要です。使えない場合はメインウィンドウまたはトレイから操作できます。自動スクロールにはポータルでのリモート入力の許可と、対象ディスプレイの選択が必要です。手動スクロールも利用できます。 |
| 画面録画 | GIF と MP4 には `ffmpeg` が必要です。MP4 のシステム音声を収録するには、PulseAudio または PipeWire の PulseAudio 互換サービスと、GStreamer の音声プラグインが必要です。 |

## OCR、翻訳、読み上げ

- **OCR**。「設定 → キャプチャ → OCR」でスクリーンショットとスクロールキャプチャに使う PP-OCR または Tesseract を選べます。自動モードでは利用可能な PP-OCR が優先されます。ピン留め画像の OCR、グローバルショートカットからの範囲 OCR、スクリーンショット翻訳には Tesseract を使用します。認識したい言語の Tesseract データをインストールしてください。
- **翻訳**。DeepL、Google Cloud Translation、Youdao、LibreTranslate を設定できます。接続テストは設定済みのサービスに `Hello, world!` を送信します。OCR はローカルで実行され、翻訳時には設定したサービスへテキストが送信されます。自分で運用する LibreTranslate も利用できます。
- **読み上げ**。OCR の結果、翻訳の原文と訳文を読み上げられます。Speech Dispatcher がシステム音声の一覧を取得し、原文と訳文には別々の音声を設定できます。

<a name="build"></a>

## ソースからビルド

Qt 6.8 以降（Widgets、SVG、D-Bus、Concurrent、Network、Multimedia）、CMake 3.24 以降、C++20 対応の C/C++ ツールチェーン、Rust/Cargo、`pkg-config`、GStreamer の開発ライブラリ（core、app、video）、Wayland クライアントの開発ライブラリと `wayland-scanner` が必要です。X11、Tesseract、ZXing、Speech Dispatcher、AT-SPI、layer-shell-qt の開発パッケージは、必要に応じて CMake の構成前にインストールしてください。

```bash
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
cargo fetch --manifest-path cpp/linux/native_smart_erase/Cargo.toml
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target jietuba_linux_ui_preview --parallel
./build/jietuba_linux_ui_preview
```

ソースからビルドしたアプリで PP-OCR を使う場合は、ONNX Runtime 1.24 以降を用意し、ブリッジライブラリをビルドします。

```bash
cargo build --release --locked --features load-dynamic \
  --manifest-path rust_libs/ppocr_rust/Cargo.toml --target-dir build/ppocr
install -m755 build/ppocr/release/libppocr_rust.so build/libppocr_rust.so
```

`build/` の実行ファイルはリポジトリの [`models/`](models/) を参照できます。`libonnxruntime.so` が `/usr/lib` と `/usr/local/lib` のどちらにもない場合は、`libonnxruntime.so` の名前でモデルディレクトリに配置してください。

## コントリビューションとライセンス

Linux 固有のコードは [`cpp/linux/`](cpp/linux/)、共通の Qt コードは [`cpp/src/`](cpp/src/)、Rust ライブラリは [`rust_libs/`](rust_libs/) にあります。Linux 用のテストには Qt Test、Wayland サーバーの開発ライブラリ、`dbus-run-session` が必要です。CMake に `-DJIETUBA_LINUX_CAPTURE_TESTS=ON` を指定し、すべてのターゲットをビルドしてから `ctest --test-dir build --output-on-failure` を実行します。

Issue と Pull Request を歓迎します。キャプチャの問題を報告する際は、ディストリビューション、デスクトップ環境、Wayland または X11 のセッション種別、表示倍率、再現手順を記載してください。[Issue を作成する](https://github.com/qscqsc123/jietuba-linux/issues)。

このプロジェクトは、コミュニティが保守する [jietuba](https://github.com/1003129155/jietuba) の Linux 移植版です。[MIT ライセンス](LICENSE)で公開されています。サードパーティのライセンス情報は [THIRD-PARTY-NOTICES.md](cpp/THIRD-PARTY-NOTICES.md) を参照してください。