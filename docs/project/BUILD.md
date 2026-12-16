# Building Zowi Desktop

## Table of contents

- [Prerequisites](#prerequisites)
  - [Game controller library (SDL2)](#game-controller-library-sdl2)
- [Quick start (native Linux)](#quick-start-native-linux)
- [Running](#running)
  - [Linux](#linux)
  - [Windows](#windows)
  - [Environment variables](#environment-variables)
- [Manual CMake invocations](#manual-cmake-invocations)
- [Build targets](#build-targets)
- [Cleaning project](#cleaning-project)
- [Platform builds](#platform-builds)
- [Linux AppImage](#linux-appimage)
- [Linux Debian packages](#linux-debian-packages)
- [Linux CI (GitHub Actions)](#linux-ci-github-actions)
- [GitHub Releases](#github-releases)
- [Windows builds](#windows-builds)
  - [On a Windows machine (MSVC)](#on-a-windows-machine-msvc)
  - [Windows installer (.exe, Inno Setup)](#windows-installer-exe-inno-setup)
  - [Windows portable .zip (MSVC)](#windows-portable-zip-msvc)
- [Windows CI (GitHub Actions + MSVC)](#windows-ci-github-actions--msvc)
- [Windows native Bluetooth (bt_native)](#windows-native-bluetooth-bt_native)

## Prerequisites

- CMake 3.16+
- Qt 5.15+ or Qt 6.2+ (Core, Quick, QuickControls2, Bluetooth)
- C++17 compiler for Qt 5, C++20 for Qt 6 (g++ or clang++)

```bash
# Lliurex 23 / Ubuntu Jammy
sudo apt install cmake g++ qt6-base-dev qt6-declarative-dev qt6-connectivity-dev \
    libbluetooth-dev libgl1-mesa-dev libxkbcommon-dev nlohmann-json3-dev libcli11-dev \
    libsdl2-dev
```

The above also installs `nlohmann-json3-dev` and `libcli11-dev` so the build
resolves them from the system instead of fetching them over the network during
configuration. If your CMake logs `Looking for nlohmann_json library... NOT
FOUND` / `Looking for CLI11 library... NOT FOUND` or cannot find `Qt6`, run
this `apt install` and configure again.

`libsdl2-dev` gives the GUI its **game controller** support; see
[Game controller library (SDL2)](#game-controller-library-sdl2) below.

> **USB serial access**: to connect a Zowi robot over USB the user needs `dialout`
> membership to open `/dev/ttyUSB0`. See [INSTALL.md](../../INSTALL.md) — on
> Lliurex this is set up by the `lliurex-robotics` package.

### Game controller library (SDL2)

The GUI reads game controllers with SDL2 (only its game controller part; see
[GAMEPAD_HOWTO.md](GAMEPAD_HOWTO.md)). SDL2 is **optional**: without it CMake
prints `SDL2 not found: the GUI is built without game controller support` and the
GUI builds anyway, with no controller and no "from any screen" controller option
in Settings. The CLI never uses it.

**Building vs running:** `libsdl2-dev` (headers, CMake files) is needed **only to
build**. Running the app needs just the runtime library, `libsdl2-2.0-0`, which
the distributions ship natively (LliureX 23 / Ubuntu jammy: 2.0.20, often already
installed because ffmpeg, wine and other packages use it). Users never install
anything by hand: the `.deb` declares it as a dependency (`${shlibs:Depends}`), so
apt installs it when missing; the AppImage bundles it; on Windows `SDL2.dll` ships
next to `ZowiDesktop.exe`. The dependency clash described below only affects the
`-dev` packages on a development machine, not the runtime library.

**Linux (Ubuntu / LliureX):**

```bash
sudo apt install libsdl2-dev
pkg-config --modversion sdl2     # check: prints the version (2.0.20 on jammy)
```

Then configure again (or `./build.sh --clean --gui`): CMake logs
`Looking for SDL2 library... FOUND! (game controller support on)`. It finds
`/usr/lib/x86_64-linux-gnu/cmake/SDL2/sdl2-config.cmake` by itself; nothing to
pass.

**LliureX 23 (jammy) with Ubuntu updates enabled:** `apt install libsdl2-dev` may
fail with `unmet dependencies` / `held broken packages` on `libglib2.0-dev`,
`libudev-dev` and friends. LliureX's repositories have a higher priority (666) than
Ubuntu's (500) and offer older `-dev` packages than the libraries already
installed from Ubuntu's `jammy-updates`, so apt cannot match them (an
`apt-get update` does not help). Pin each clashing `-dev` package to the version
of the library that is installed:

1. See which packages clash and which version they need:

   ```bash
   apt-get install -s libsdl2-dev     # simulation, installs nothing
   ```

   Each line `X-dev : Depends: libX (= OLD) but NEW is to be installed` asks for
   `X-dev=NEW`. `apt-cache policy <package>` shows the versions on offer.
2. Add the pins and simulate again until it lists only `Inst` lines (no `Remv`,
   no error). Pinning one package can bring up the next one (on 2026-12-16 it took
   glib, udev, libmount, libblkid and pcre2).
3. Run the same line for real with `sudo apt install` (or `pkexec apt-get
   install -y …`).

The line that worked on 2026-12-16 (versions change with every Ubuntu update,
so check them first with step 1):

```bash
G=2.72.4-0ubuntu2.11; U=249.11-0ubuntu3.23; M=2.37.2-4ubuntu3.6; P=10.39-3ubuntu0.2
sudo apt install libsdl2-dev \
    libglib2.0-dev=$G libglib2.0-bin=$G libglib2.0-dev-bin=$G \
    libudev-dev=$U libmount-dev=$M libblkid-dev=$M \
    libpcre2-dev=$P libpcre2-32-0=$P libpcre2-posix3=$P
```

`libdrm-dev` and `libwayland-dev` need no pin: their default candidate (KDE neon's,
from LliureX) already matches the installed libraries. A plain Ubuntu does not
have this clash; LliureX 25 (noble) has not been checked.

**Windows:** nothing to install. When SDL2 is not found and `FETCHLIBRARIES` is on,
CMake downloads the official prebuilt `SDL2-devel-<version>-VC.zip` and copies
`SDL2.dll` next to `ZowiDesktop.exe`; `build-portable.bat` and the Windows
workflow put it in the package.

**Leaving it out:** `-DZOWI_WITH_GAMEPAD=OFF` skips SDL2 and silences the warning.

## Quick start (native Linux)

```bash
./build.sh               # build everything (GUI + CLI) with Qt 6
./build/src/gui/ZowiDesktop      # run the GUI
```

For **CLI only**:

```bash
./build.sh --cli
./build/src/cli/zowi_cli --help
```

For **GUI only** (no CLI):

```bash
./build.sh --gui
./build/src/gui/ZowiDesktop
```

To build with **Qt 5** instead of Qt 6:

```bash
./build.sh -5            # everything with Qt 5
./build.sh -5 --cli      # CLI only with Qt 5
```

## Running

`./gui.sh` is the development loop: it clears the QML disk cache, rebuilds the GUI and
runs it. Use it after changing QML, because a rebuild with the same version can keep
running the old QML otherwise.

### Linux

**GUI (ZowiDesktop)**:

```bash
./build.sh --gui
./build/src/gui/ZowiDesktop
```

**CLI (zowi_cli)**:

```bash
./build.sh --cli
./build/src/cli/zowi_cli --help
./build/src/cli/zowi_cli calibrate        # interactive servo calibration
./build/src/cli/zowi_cli scan              # scan for nearby Zowis
```

> **Bluetooth permissions**: the CLI needs `cap_net_admin` to open Bluetooth
> sockets without root. After every rebuild:
> ```bash
> sudo setcap cap_net_admin+ep build/src/cli/zowi_cli
> ```
> A helper script is provided: `sudo ./scripts/grant_bluetooth_cap.sh`

**Both (GUI + CLI)**:

```bash
./build.sh
./build/src/gui/ZowiDesktop               # launch the GUI
./build/src/cli/zowi_cli --help            # or use the CLI
```

### Windows

Open a **x64 Native Tools Command Prompt for VS 2022** (search "x64" in the
Start menu). This sets up the MSVC compiler and Windows SDK environment.

**GUI (ZowiDesktop)**:

```bat
build.bat --gui
build\src\gui\Release\ZowiDesktop.exe
```

**CLI (zowi_cli)**:

```bat
build.bat --cli
build\src\cli\Release\zowi_cli.exe --help
build\src\cli\Release\zowi_cli.exe calibrate
build\src\cli\Release\zowi_cli.exe scan
```

**Both (GUI + CLI)**:

```bat
build.bat
build\src\gui\Release\ZowiDesktop.exe
build\src\cli\Release\zowi_cli.exe --help
```

`windeployqt` runs automatically after the GUI build to copy Qt DLLs and QML
files alongside the executable. If you need to run it manually (e.g. after
moving the executable or to refresh the deployed files):

```bat
windeployqt --qmldir src\views build\src\gui\Release\ZowiDesktop.exe
```

> **Tip**: `build.bat --demo` compiles the CLI and runs a quick demo of the
> most common commands (session, config, translate, scan).

### Environment variables

The following environment variables can be set at runtime to influence
application behavior for testing:

| Variable | Accepted values | Effect |
|---|---|---|
| `DEV_MODE` | `1`, `true`, `on` (case-insensitive) | Enables dev mode and shows the dev overlay on the GUI. Overrides the `dev_mode` value in `src/config.json`. |

**Examples:**

Linux:
```bash
DEV_MODE=1 ./build/src/gui/ZowiDesktop          # dev mode on
DEV_MODE=true ./build/src/gui/ZowiDesktop       # same
```

Windows (cmd):
```bat
set DEV_MODE=1 && build\src\gui\Release\ZowiDesktop.exe
```

Windows (PowerShell):
```powershell
$env:DEV_MODE="1"; build\src\gui\Release\ZowiDesktop.exe
```

Additionally, the **screen preview tool** (`zowi_screen_preview`) accepts:

| Variable | Effect |
|---|---|
| `PREVIEW_GRAB_DIR` | When set, captures a headless screenshot of the preview window to `<dir>/<ScreenName>_step<N>.png` and exits. Useful for iterating on QML layouts without a display. |

```bash
PREVIEW_GRAB_DIR=/tmp/grabs build/src/gui/zowi_screen_preview src/views/screens/SettingsScreen.qml
```

## Manual CMake invocations

```bash
# Everything (GUI + CLI) with Qt 6
cmake -B build -DZOWI_BUILD_GUI=ON -DZOWI_BUILD_CLI=ON
cmake --build build

# GUI only
cmake -B build -DZOWI_BUILD_GUI=ON -DZOWI_BUILD_CLI=OFF
cmake --build build

# CLI only
cmake -B build -DZOWI_BUILD_GUI=OFF -DZOWI_BUILD_CLI=ON
cmake --build build --target zowi_cli

# With Qt 5
cmake -B build -DZOWI_QT_VERSION=5 -DZOWI_BUILD_GUI=ON -DZOWI_BUILD_CLI=ON
cmake --build build

# Disable tests
cmake -B build -DBUILD_TESTS=OFF
cmake --build build

# Core only (no Qt needed — zowi::core is 100 % Qt-free)
cmake -B build -DZOWI_BUILD_GUI=OFF -DZOWI_BUILD_CLI=OFF
cmake --build build
```

## Build targets

| Target | Type | CMake option |
|--------|------|-------------|
| `ZowiDesktop` | Executable (Qt GUI) | `ZOWI_BUILD_GUI=ON` |
| `zowi_screen_preview` | Executable (screen preview tool) | `ZOWI_BUILD_GUI=ON` |
| `zowi_cli` | Executable (terminal) | `ZOWI_BUILD_CLI=ON` |
| `zowi_core` | Static library | Always built |
| `zowi_firmware` | Static library (STK500v1/Optiboot) | Always built |
| `zowi_bt_qt` | Static library (Qt Bluetooth SPP) | `ZOWI_BUILD_GUI=ON` or `ZOWI_BUILD_CLI=ON` |
| `zowi_bt_serial` | Static library (RFCOMM TTY + USB serial, POSIX only) | `ZOWI_BUILD_GUI=ON` or `ZOWI_BUILD_CLI=ON` (excluded on Windows) |
| `test_*` | Test executables | `BUILD_TESTS=ON` |

## Cleaning project

`--clean` removes the `build/` directory before configuring and building. It
is combinable with any other flag, in any order:

```bash
./build.sh --clean                 # wipe build/ and build GUI + CLI
./build.sh --clean --gui           # wipe and build only the GUI
./build.sh -5 --clean --cli        # wipe and build the CLI with Qt 5
```

```bat
build.bat --clean                  :: wipe build\ and build GUI + CLI
build.bat --clean --cli            :: wipe and build only the CLI
```

Manual alternatives when a full wipe is not wanted:

| Goal | Linux | Windows (MSVC prompt) |
|---|---|---|
| Remove compiled objects, keep CMake cache | `cmake --build build --target clean` | `cmake --build build --target clean` |
| Full reset (same as `--clean`) | `rm -rf build` | `rd /s /q build` |
| Remove release artifacts | `rm -rf dist` | `rd /s /q dist` |

Notes:

- `--clean` never touches `dist/`; release artifacts are removed manually.
- `--target clean` keeps the CMake cache, so the next build reconfigures
  instantly; use it for a cheap rebuild after touching sources or headers.
- Switching Qt major version (`./build.sh` vs `./build.sh -5`) or toolchain in
  the same `build/` directory is not reliable: use `--clean` (or a full reset)
  first.
- Test binaries and `ctest` state live inside `build/`, so every option above
  covers them.
- A rebuilt `zowi_cli` loses `cap_net_admin`: re-run
  `sudo ./scripts/grant_bluetooth_cap.sh` after any rebuild (see
  [Running](#linux)).

## Platform builds

| Platform | Output | How to build |
|---|---|---|
| **Linux (native)** | `build/src/gui/ZowiDesktop` | `./build.sh` |
| **Linux (AppImage)** | `dist/ZowiDesktop-<version>-x86_64.AppImage` | `./packaging/linux/create-appimage.sh` |
| **Linux (.deb)** | `dist/zowi-desktop_<version>-1+<distro>_amd64.deb` | `./packaging/linux/create-deb.sh` |
| **Windows (zip + installer)** | `dist/` | Windows machine (`build.bat`, `build-installer.bat`) or GitHub Actions (`windows.yml`) |
| **Linux (AppImage + .deb, CI)** | `dist/` (workflow artifacts) | GitHub Actions — [Linux CI](#linux-ci-github-actions) (`linux.yml`) |

## Linux AppImage

The script downloads `linuxdeploy` and its Qt plugin automatically, then
bundles the application and all dependencies into a portable AppImage.

No special privileges required. The resulting file can be run on any
Linux distribution without installing Qt.

```bash
./packaging/linux/create-appimage.sh
```

The version is read from the `VERSION` file. Resources are compiled without
zstd compression (`--no-zstd`) to ensure compatibility with older Qt versions.
The resource files `views.qrc`, `images.qrc`, `projects.qrc` and `fonts.qrc` (the
bundled Noto Sans, `fonts/*.ttf`) are generated by CMake at configure time; adding a
file only needs a rebuild.

The AppImage also carries `zowi_cli`: linuxdeploy deploys it with `--executable`, and the
custom `packaging/linux/AppRun` starts it when the first argument is `cli`, or when started through a link whose name begins with
`zowi_cli` (otherwise it starts the app). The first `cli` from a terminal offers the link
(`~/.local/bin/zowi_cli_img` by default, remembered in `~/.config/ZowiDesktop/appimage_link`;
`cli-link` asks again). Check after building: `cli version`, `cli-link`, the link and the app itself.

## Linux Debian packages

The script builds `.deb` packages for Ubuntu/Lliurex distributions. The version
is read from the `VERSION` file and release notes are extracted from `CHANGELOG.md`.

```bash
# Build for Ubuntu 22.04 (jammy)
DISTRO_SUFFIX=jammy ./packaging/linux/create-deb.sh

# Build for Ubuntu 24.04 (noble)
DISTRO_SUFFIX=noble ./packaging/linux/create-deb.sh
```

The resulting `.deb` files are placed in `dist/`.

## Linux CI (GitHub Actions)

The **Linux CI** workflow (`.github/workflows/linux.yml`) builds the Linux
release artifacts (AppImage + jammy/noble `.deb`) on GitHub-hosted runners
with Qt 6.8. It is manual (`workflow_dispatch`) and accepts inputs to select
which artifacts to build. Full details and examples:
**[WORKFLOWS_HOWTO.md](WORKFLOWS_HOWTO.md#linux-ci)**.

## GitHub Releases

Releases are created **manually** via the **Release** workflow
(`.github/workflows/release.yml`), which builds all platform artifacts and
creates the GitHub Release in a single run. For full details, inputs, and
examples: **[WORKFLOWS_HOWTO.md](WORKFLOWS_HOWTO.md#release)**.

You can also create releases locally:

```bash
./packaging/create-gh-release.sh            # GitHub Release with artifacts in dist/
```

Requires the `gh` CLI authenticated (`gh auth login`).

## Windows builds

Windows requires the **MSVC toolchain + Windows SDK** (the native WinRT
`bt_native` backend and the Win32 `bt_serial_win` backend do not compile with
MinGW). There is no cross-compile from Linux — build on a real Windows machine
or use GitHub Actions.

### On a Windows machine (MSVC)

From a **x64 Native Tools Command Prompt for VS 2022**:

```bat
build.bat --gui          :: GUI only
build.bat --cli          :: CLI only
build.bat                :: GUI + CLI
```

`windeployqt --qmldir src\views` runs automatically to bundle Qt DLLs/QML.

### Windows installer (.exe, Inno Setup)

From the same MSVC prompt, with Inno Setup 6 installed:

```bat
packaging\windows\installer\build-installer.bat
```

Produces `dist\ZowiDesktop-<version>-setup-x64.exe` from
everything in `dist\`.

### Windows portable .zip (MSVC)

`packaging/windows/build-portable.bat` builds `ZowiDesktop.exe` and
`zowi_cli.exe` and packs them (with Qt DLLs/QML via `windeployqt`) into
`dist\ZowiDesktop-<version>-windows-x86_64.zip`.

> The old `create-portable-zip.sh` MinGW cross-compile script has been removed:
> the WinRT `bt_native` backend requires the Windows SDK and does not build with
> MinGW, so it never produced a functional Bluetooth build.

## Windows CI (GitHub Actions + MSVC)

The **Windows CI** workflow (`.github/workflows/windows.yml`) builds the Windows
release artifacts (portable `.zip` + Inno Setup installer) on a `windows-2022`
runner with MSVC 2022 + Qt 6.8. It is manual (`workflow_dispatch`) and accepts
inputs to select which artifacts to build. Full details and examples:
**[WORKFLOWS_HOWTO.md](WORKFLOWS_HOWTO.md#windows-ci)**.

## Windows native Bluetooth (bt_native)

For full Bluetooth support on Windows, a native DLL can be compiled on a Windows
machine with Visual Studio and placed next to `ZowiDesktop.exe`. The app
auto-detects it at startup.

See: [packaging/windows/bt_native/README.md](packaging/windows/bt_native/README.md)
