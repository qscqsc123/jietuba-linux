<div align="center">

<img src="svg/%E6%89%98%E7%9B%98.svg" width="96" alt="jietuba-linux 로고" />

# jietuba-linux

Linux용 화면 캡처, 주석, OCR, 이미지 고정, 번역, 화면 녹화 도구입니다.

[![English](https://img.shields.io/badge/English-555555?style=for-the-badge)](README.md)
[![简体中文](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-CN.md)
[![繁體中文](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-555555?style=for-the-badge)](README_zh-TW.md)
[![日本語](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-555555?style=for-the-badge)](README_JA.md)
[![한국어(현재)](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-2563eb?style=for-the-badge)](README_KO.md)

[Arch Linux에 설치](#install) · [데스크톱 호환성](#desktop-support) · [소스에서 빌드](#build)

</div>

## 주요 기능

- **화면 캡처 및 주석**. 정지된 화면에서 영역을 선택하고, 지원되는 환경에서는 창이나 UI 요소의 경계에 맞춰 선택할 수 있습니다. 펜, 화살표, 텍스트, 모자이크, 스포트라이트, 워터마크, 스마트 지우기를 사용할 수 있습니다. 선택 영역을 복사하거나 파일로 저장할 수 있습니다. 복사를 확정하면 선택 화면이 먼저 닫히고 PNG 인코딩과 선택적 자동 저장은 백그라운드에서 처리됩니다.
- **이미지 고정 및 화면 그리기**. 스크린샷이나 현재 클립보드 내용을 화면에 고정할 수 있습니다. 고정한 이미지를 이동하거나 크기를 조정하고, 주석을 달거나 OCR을 실행할 수 있습니다. 데스크톱 위에 직접 그리는 기능도 제공합니다.
- **스크롤 캡처**. 가로 또는 세로로 스크롤하면서 겹치는 화면을 이어 붙입니다. 데스크톱이 자동 입력을 허용하지 않으면 수동으로 스크롤할 수 있습니다.
- **GIF 및 MP4 녹화**. 일시 정지와 다시 시작을 지원합니다. 녹화를 멈춘 뒤 결과를 미리 보거나, 미리보기를 최소화해 나중에 작업할 수 있습니다. GIF는 앞뒤를 잘라낼 수 있습니다. 복사하거나 저장 위치를 확정하면 인코딩이 시작됩니다. 한 번에 최대 60초까지 녹화할 수 있으며 MP4에는 시스템 소리도 담을 수 있습니다.
- **문자 인식, 번역, 코드 판독**. 로컬 OCR, 텍스트 번역, 시스템 음성을 이용한 읽어주기를 지원합니다. ZXing을 사용할 수 있으면 QR 코드와 바코드도 인식할 수 있습니다.

현재 클립보드 내용은 화면에 고정할 수 있습니다. Linux 버전에서는 클립보드 기록을 아직 지원하지 않습니다.

<a name="install"></a>

## Arch Linux에 설치

### 빌드된 패키지 사용

[`dev` 브랜치](https://github.com/qscqsc123/jietuba-linux/tree/dev)의 루트에서 `x86_64`용 `.pkg.tar.zst` 파일을 내려받고 다운로드 디렉터리에서 다음 명령을 실행합니다.

```bash
sudo pacman -S --needed layer-shell-qt qt6-speech at-spi2-core
sudo pacman -U ./jietuba-linux-git-r*-x86_64.pkg.tar.zst
```

패키지에는 위 세 라이브러리가 선택 의존성으로 표시되지만, 빌드된 실행 파일과 UI 요소에 맞추기 위한 보조 프로그램은 이 라이브러리에 링크되어 있습니다.

### makepkg로 빌드 및 설치

```bash
sudo pacman -S --needed base-devel git
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
makepkg -si
```

패키지에는 PP-OCR 브리지 라이브러리와 모델이 포함되며, `onnxruntime-cpu`가 필요합니다. 기존의 별도 패키지인 `jietuba-linux-ppocr`를 대체하며 Tesseract, 영어와 중국어 간체 언어 데이터, Speech Dispatcher, eSpeak NG도 설치합니다. GIF 및 MP4 녹화에는 `ffmpeg`가 필요합니다. 의존성 목록은 [PKGBUILD](PKGBUILD)를 참조하세요.

## 처음 사용하기

1. 애플리케이션 메뉴에서 ‘截图吧’를 열거나 `jietuba-linux`를 실행합니다.
2. 기본 창이나 트레이 아이콘에서 캡처를 시작합니다. 정지된 화면에서 드래그하여 영역을 선택한 뒤 도구 모음에서 주석, 복사, 저장, 고정 기능을 사용합니다.
3. 녹화하려면 트레이 메뉴나 캡처 도구 모음에서 GIF/MP4 녹화를 선택합니다. 녹화를 멈춘 뒤 결과를 확인하고 복사하거나 저장할 수 있습니다.

캡처 편집기에서 `Ctrl+C`로 선택 영역을 복사하고 `Ctrl+S`로 저장할 수 있습니다. ‘설정 → 단축키’에서 전역 및 앱 내 단축키를 변경할 수 있습니다. 기본 설정 파일은 `~/.config/jietuba-linux/settings.ini`에 있으며, `$XDG_CONFIG_HOME`이 설정되어 있으면 해당 디렉터리를 사용합니다.

스크린샷 설정에서 전체 화면 십자선을 켜면 영역을 선택하는 동안 십자선이 포인터를 따라 움직입니다. 마우스 포인터 포함 옵션을 켜면 캡처 시점의 포인터 위치가 선택 영역 안에 있을 때 그 포인터가 내보낸 이미지에 포함됩니다.

<a name="desktop-support"></a>

## 데스크톱 호환성

| 환경 또는 기능 | 확인 사항 |
| --- | --- |
| X11 | X11 지원을 포함하여 빌드하면 X11에서 화면을 직접 캡처합니다. |
| KDE Plasma의 Wayland 세션 | KWin ScreenShot2를 먼저 사용합니다. KWin이 데스크톱 항목을 식별할 수 있도록 설치된 앱을 애플리케이션 메뉴에서 실행하세요. 창 경계 맞춤에는 화면이 정지된 시점의 창 위치를 사용하며, 분수 배율도 지원합니다. UI 요소에 맞추려면 대상 앱이 AT-SPI를 지원해야 합니다. |
| 기타 Wayland 데스크톱 | 컴포지터가 지원하는 캡처 프로토콜을 우선 사용하고, 사용할 수 없으면 XDG ScreenCast 포털과 PipeWire로 전환합니다. 권한 요청이 표시되면 캡처할 디스플레이를 선택하세요. 선택창이나 스트림이 동작하지 않으면 데스크톱에 맞는 포털 백엔드와 GStreamer PipeWire 플러그인을 확인하세요. |
| 전역 단축키 및 자동 스크롤 | 전역 단축키는 데스크톱의 GlobalShortcuts 포털에 의존합니다. 사용할 수 없으면 기본 창이나 트레이에서 해당 기능을 실행할 수 있습니다. 자동 스크롤에는 포털의 원격 입력 권한이 필요하며, 대화상자에서 대상 디스플레이를 선택해야 합니다. 수동 스크롤도 가능합니다. |
| 화면 녹화 | GIF와 MP4에는 `ffmpeg`가 필요합니다. MP4에 시스템 소리를 녹음하려면 PulseAudio 또는 PipeWire의 PulseAudio 호환 서비스와 GStreamer 오디오 플러그인이 필요합니다. |

## OCR, 번역 및 읽어주기

- **OCR**. ‘설정 → 캡처 → OCR’에서 스크린샷과 스크롤 캡처에 사용할 PP-OCR 또는 Tesseract를 선택할 수 있습니다. 자동 모드에서는 PP-OCR을 사용할 수 있을 때 우선 선택합니다. 고정 이미지의 OCR, 전역 영역 OCR, 스크린샷 번역에는 Tesseract가 사용됩니다. 인식하려는 언어에 맞는 Tesseract 데이터를 설치하세요.
- **번역**. DeepL, Google Cloud Translation, Youdao, LibreTranslate를 설정할 수 있습니다. 연결 테스트는 설정한 서비스로 `Hello, world!`를 보냅니다. OCR은 로컬에서 처리하며 번역할 때는 설정한 서비스에 텍스트를 전송합니다. 직접 운영하는 LibreTranslate도 사용할 수 있습니다.
- **읽어주기**. OCR 결과와 번역 원문 및 번역문을 읽어줄 수 있습니다. Speech Dispatcher에서 시스템 음성 목록을 가져오며, 원문과 번역문의 음성을 따로 설정할 수 있습니다.

<a name="build"></a>

## 소스에서 빌드

Qt 6.8 이상(Widgets, SVG, D-Bus, Concurrent, Network, Multimedia), CMake 3.24 이상, C++20을 지원하는 C/C++ 도구 모음, Rust/Cargo, `pkg-config`, GStreamer 개발 라이브러리(core, app, video), Wayland 클라이언트 개발 라이브러리와 `wayland-scanner`가 필요합니다. X11, Tesseract, ZXing, Speech Dispatcher, AT-SPI, layer-shell-qt의 개발 패키지는 필요한 경우 CMake 구성 전에 설치하세요.

```bash
git clone --branch dev https://github.com/qscqsc123/jietuba-linux.git
cd jietuba-linux
cargo fetch --manifest-path cpp/linux/native_smart_erase/Cargo.toml
cmake -S cpp -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target jietuba_linux_ui_preview --parallel
./build/jietuba_linux_ui_preview
```

소스에서 빌드한 앱에서 PP-OCR을 사용하려면 ONNX Runtime 1.24 이상을 준비하고 브리지 라이브러리를 빌드합니다.

```bash
cargo build --release --locked --features load-dynamic \
  --manifest-path rust_libs/ppocr_rust/Cargo.toml --target-dir build/ppocr
install -m755 build/ppocr/release/libppocr_rust.so build/libppocr_rust.so
```

`build/`의 실행 파일은 저장소의 [`models/`](models/) 디렉터리를 찾을 수 있습니다. `libonnxruntime.so`가 `/usr/lib` 또는 `/usr/local/lib`에 없으면 모델 디렉터리에 `libonnxruntime.so`라는 이름으로 배치하세요.

## 기여 및 라이선스

Linux 전용 코드는 [`cpp/linux/`](cpp/linux/), 공용 Qt 코드는 [`cpp/src/`](cpp/src/), Rust 라이브러리는 [`rust_libs/`](rust_libs/)에 있습니다. Linux 테스트를 실행하려면 Qt Test, Wayland 서버 개발 라이브러리, `dbus-run-session`이 필요합니다. CMake 구성 시 `-DJIETUBA_LINUX_CAPTURE_TESTS=ON`을 지정하고 모든 대상을 빌드한 뒤 `ctest --test-dir build --output-on-failure`를 실행하세요.

Issue와 Pull Request를 환영합니다. 캡처 문제를 보고할 때 배포판, 데스크톱 환경, Wayland 또는 X11 세션 종류, 디스플레이 배율, 재현 절차를 알려주세요. [Issue 등록](https://github.com/qscqsc123/jietuba-linux/issues).

이 프로젝트는 커뮤니티에서 유지 관리하는 [jietuba](https://github.com/1003129155/jietuba)의 Linux 이식판입니다. [MIT 라이선스](LICENSE)를 적용합니다. 서드파티 라이선스는 [THIRD-PARTY-NOTICES.md](cpp/THIRD-PARTY-NOTICES.md)를 참조하세요.