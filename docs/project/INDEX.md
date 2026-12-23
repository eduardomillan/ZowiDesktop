# docs/project — Documentation Index

## Table of contents

- [Quick start](#quick-start)
- [Files](#files)
- [Related navigation](#related-navigation)

This directory documents the architecture, building, releasing and day-to-day
operation of Zowi Desktop. Start here, then follow the links. All documents are
in English.

## Quick start

- New to the project? Read [ARCHITECTURE.md](ARCHITECTURE.md) first, then [PLANNING.md](PLANNING.md).
- Working on the CLI? See [ZOWI_CLI_HOWTO.md](ZOWI_CLI_HOWTO.md) and [ZOWI_CLI_SHELL.md](ZOWI_CLI_SHELL.md).
- Building or packaging? See [BUILD.md](BUILD.md) and [RELEASE.md](RELEASE.md).
- Working with the Zowi robot's firmware? See [FW_LOADING_HOWTO.md](../firmware/FW_LOADING_HOWTO.md), [ZOWILIBS.md](ZOWILIBS.md) and [../firmware/](../firmware/) ([PROTOCOL.md](../firmware/PROTOCOL.md), [FW_DESKTOP.md](../firmware/FW_DESKTOP.md) — the planned project firmware `ZOWI_DESKTOP_FW`).

## Files

| File | Summary |
|------|---------|
| [MVVM.md](MVVM.md) | Primer comparing MVC, MVP and MVVM, why Qt/QML fits MVVM naturally, and the restaurant analogy. Background for the current architecture choice. |
| [ARCHITECTURE.md](ARCHITECTURE.md) | High-level design: **API + CLI + Frontend** layout, layers (`zowi_core`, backends, GUI controllers, CLI), build targets, data flow, dependencies, QML navigation/hot-reload, testing, and the evolution from the original MVVM design. |
| [UPGRADING_TO_QT6.md](UPGRADING_TO_QT6.md) | The migration notes from Qt 5.15 to Qt 6.5.2, including API changes and dependency changes. |
| [DOWNGRADING_TO_QT5.md](DOWNGRADING_TO_QT5.md) | Building with Qt 5.15 instead of Qt 6.5: dependency swap and the changes required in the GUI and Bluetooth backend. |
| [CONNECTION_CONTROLLER.md](CONNECTION_CONTROLLER.md) | The Qt-free robot connection orchestration (`zowi::ConnectionController`) shared by the desktop GUI and the Android app: interfaces the host provides, threading, firmware restore, JNI notes, tests. |
| [TRANSPORT_HOWTO.md](TRANSPORT_HOWTO.md) | Transport management (Bluetooth SPP / USB serial): situation state machine, registration flows, re-registration behavior, test checklist, persistence keys, UI integration, and CLI integration. |
| [FW_LOADING_HOWTO.md](../firmware/FW_LOADING_HOWTO.md) | How firmware upload works: bootloader protocol implemented in-app (STK500v1/Optiboot and raw-HEX modes), no PlatformIO/avrdude, over Bluetooth and USB, plus Arduino Nano boards and `scripts/flash_nano.sh`. |
| [ZOWI_CLI_HOWTO.md](ZOWI_CLI_HOWTO.md) | User guide for `zowi_cli`: every subcommand (connect/session/config/translate/firmware/ports/behaviours…), examples, hardware notes and privileges. |
| [ZOWI_CLI_SHELL.md](ZOWI_CLI_SHELL.md) | Design document for the CLI **shell** (interactive mode): motivation, UX spec, command set, technical design, limitations and the future daemon mode. |
| [win/WIN_HOWTO.md](win/WIN_HOWTO.md) | Windows support: the native backends (`bt_native` WinRT Bluetooth, `bt_serial_win` Win32 serial), CMake/runtime backend selection, and how to build on Windows. |
| [PROJECTS_HOWTO.md](PROJECTS_HOWTO.md) | Implementation guide for the **Projects system**: core Qt-free module (`ProjectsStore`, `ProjectsPreferencesStore`), GUI controller (`ProjectsController`), reusable `QuizComponent`, adding new projects, i18n, persistence, and CLI integration notes. |
| [COLORS_HOWTO.md](COLORS_HOWTO.md) | How the **colors** work: every color is a `color_*` key of `config.json`, read through the `Theme` module, with a check that keeps literal colors out of the QML; the base for themes |
| [ACHIEVEMENTS_HOWTO.md](ACHIEVEMENTS_HOWTO.md) | How the **achievements layer** works: the 17 achievements, how each is earned, what they lock (five gamepad movements, the Mouths Editor), the `achievements_*` config switches, storage (`ZowiAchievements.json`) and the `zowi_cli achievements` admin command. |
| [STATUSBAR_HOWTO.md](STATUSBAR_HOWTO.md) | How the **top status bar** works: original face icons, states, chips (battery, MAC, transport, firmware), responsive hiding, detail panel, the `StatusBar` / `StatusBarView` split and its preview. |
| [RANKING_HOWTO.md](RANKING_HOWTO.md) | How the **game ranking** works: one global ranking of `Player-NNN` players that every game adds to (`RankingStore`, own `ZowiRanking.json`), normalised scores, GUI flow (`RankingController`, `RankingDialog`), Timeline score, admin-only deletion (`zowi_cli ranking`), and the designed online ranking (top 100, 30-day expiry). |
| [PRIVACY.md](PRIVACY.md) | **Privacy policy** (Spanish and English, *draft pending review*): what is stored locally, what the app does not do, how to delete data, and the prepared text for the future online ranking. |
| [CONFIG_HOWTO.md](CONFIG_HOWTO.md) | **Configuration**: the compiled `config.json`, the optional override layers (system file `/etc/ZowiDesktop/config.json`, environment variables, user file), the `allow_*` switches, and every key with its function and possible values. |
| [ZOWILIBS.md](ZOWILIBS.md) | Relationship with the external **zowiLibs** repo: which components come from it (firmware HEX files, protocol, libraries), the sync script, the simulator and privileges. |
| [PLANNING.md](PLANNING.md) | Living roadmap: release plan, current architecture thumbnail, implemented milestones (M1–M11), the current one (M12, achievements and renaming) and future ideas, plus testing strategy and technical notes. |
| [BUILD.md](BUILD.md) | Building from source on Linux and Windows: prerequisites, Git settings, quick start, build targets, CMake options, platform builds (AppImage, `.deb`), CI workflows, `windeployqt`, Qt 5 vs Qt 6 notes. |
| [RELEASE.md](RELEASE.md) | End-to-end release guide: manual CI workflows (Linux CI, Windows CI), artifact production (local or CI), `create-gh-release.sh`, and publishing the signed apt repository to `gh-pages`. |
| [WEBSITE_HOWTO.md](WEBSITE_HOWTO.md) | The **website** (user guide on `gh-pages`, nine languages): how its pages are generated from the app's own translations (`site-src/build.py`), how to regenerate and publish it (`scripts/update_website.sh`), change its text, take screenshots without personal data and add a language. |
| [WORKFLOWS_HOWTO.md](WORKFLOWS_HOWTO.md) | Usage guide for every GitHub Actions workflow in the repository (Linux CI, Windows CI, Tests, Tests (Windows), Release): how to run each one, the inputs it accepts, what it does, and usage examples. |
| [TESTING.md](TESTING.md) | How the project is tested: running the suites, what each core unit test covers, the fakes (backend, virtual clock), CLI black-box and hardware tests, CI, GUI checks, a manual checklist with a robot (incl. simulating low battery) and what an AI assistant can test. |
| [ANIMATIONS.md](ANIMATIONS.md) | Animation formats supported in QML (GIF, sprite sheets, frames, SVG, WEBP, Lottie) and recommended approaches for the splash screen. |
| [ANDROID_VERSION.md](ANDROID_VERSION.md) | Reusing the `zowi_core` business logic in Android/Flutter: what is portable, the Qt-free refactor (injectable translation loader, config-dir injection), and integration routes via NDK/JNI or dart:ffi. |
| [WEB_VERSION.md](WEB_VERSION.md) | Design document for a **web frontend**: feasibility of `zowi_core` → WASM, the Bluetooth Classic browser constraint, and a phased roadmap (core-to-WASM, hardware-free demo, real hardware). |
| [MBOT_DESKTOP.md](MBOT_DESKTOP.md) | Feasibility and v1 plan for a companion app for Makeblock **mBot v1.1** robots, decided as a separate repository. |
| [OTTO_DESKTOP.md](OTTO_DESKTOP.md) | Feasibility and v1 plan for a companion app for **Otto DIY** robots (Arduino Nano based), decided as a separate repository. |
| [EXTRA_GAMES.md](EXTRA_GAMES.md) | Catalogue of ten proposed extra games that do not overlap with the existing ones. Design only; nothing implemented. |
| [EXTRA_SOUNDS.md](EXTRA_SOUNDS.md) | Plan for two extra sound screens (a melody player and a note piano), with ordered implementation tasks. |

## Related navigation

- Per-screen documentation lives in [screens/](screens/INDEX.md) (`SCREEN_*.md`, one file per QML screen).
- The signed apt repository, the website (`gh-pages`) and release artefacts *do not* belong to this directory; see [RELEASE.md](RELEASE.md) and, for the website, [WEBSITE_HOWTO.md](WEBSITE_HOWTO.md).