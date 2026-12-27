cmake_minimum_required(VERSION 3.16)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" ZOWI_VERSION_STRING)
string(STRIP "${ZOWI_VERSION_STRING}" ZOWI_VERSION_STRING)

project(ZowiDesktop VERSION ${ZOWI_VERSION_STRING} LANGUAGES CXX)

# Version shown in the GUI window title. Empty: the VERSION file. `gui.sh` sets it
# to the next patch plus "-dev" (e.g. 0.14.2-dev) so a development run can be told
# apart from the installed app; build.sh passes it every time, so a plain build
# goes back to VERSION. Only the title changes: the update check, the packages and
# `zowi_cli --version` keep VERSION.
set(ZOWI_VERSION_LABEL "" CACHE STRING "Version shown in the GUI window title (empty: VERSION)")
if(ZOWI_VERSION_LABEL STREQUAL "")
    set(ZOWI_TITLE_VERSION "${PROJECT_VERSION}")
else()
    set(ZOWI_TITLE_VERSION "${ZOWI_VERSION_LABEL}")
endif()

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
option(FETCHLIBRARIES "Fetch nlohmann_json and CLI11 from GitHub when not found in the system" ON)

# ── Qt version selection ──────────────────────────────────────────
set(ZOWI_QT_VERSION 6 CACHE STRING "Qt version to build against (5 or 6)")
if(NOT ZOWI_QT_VERSION MATCHES "^[56]$")
    message(FATAL_ERROR "ZOWI_QT_VERSION must be 5 or 6, got: ${ZOWI_QT_VERSION}")
endif()

# C++20 for Qt6, C++17 for Qt5
if(ZOWI_QT_VERSION EQUAL 6)
    set(CMAKE_CXX_STANDARD 20)
else()
    set(CMAKE_CXX_STANDARD 17)
endif()

# Windows: prevent min/max macros from windows.h from clashing with std::min/std::max.
if(WIN32)
    add_compile_definitions(NOMINMAX)
endif()

# ── Build options ────────────────────────────────────────────────
option(ZOWI_BUILD_GUI   "Build Qt${ZOWI_QT_VERSION} GUI application" ON)
option(ZOWI_BUILD_CLI   "Build command-line tool"                    ON)
option(BUILD_TESTS      "Build unit tests"                           ON)
option(ZOWI_DEBIAN_PACKAGE "Build the GUI for a Debian package"       OFF)

# ── Third-party ─────────────────────────────────────────────────
# Prefer system packages (required for offline Debian packaging);
# fall back to FetchContent when they are not available (local dev builds).
message(STATUS "Looking for nlohmann_json library...")
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    if(NOT FETCHLIBRARIES)
        message(FATAL_ERROR "nlohmann_json not found! Install it or execute again with -DFETCHLIBRARIES:BOOL=TRUE option")
    else()
        message(STATUS "NOT FOUND")
        include(FetchContent)
        if(NOT EXISTS "${FETCHCONTENT_BASE_DIR}/json-src")
            message(STATUS "fetching nlohmann_json from: https://github.com/nlohmann/json...")
        else()
            message(STATUS "using cached nlohmann_json copy in ${FETCHCONTENT_BASE_DIR}/json-src")
        endif()
        FetchContent_Declare(
            json
            GIT_REPOSITORY https://github.com/nlohmann/json
            GIT_TAG        v3.11.3
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(json)
    endif()
else()
    message(STATUS "FOUND!")
endif()
message(STATUS "Looking for CLI11 library...")
find_package(CLI11 QUIET)
if(NOT CLI11_FOUND)
    if(NOT FETCHLIBRARIES)
        message(FATAL_ERROR "CLI11 not found! Install it or execute again with -DFETCHLIBRARIES:BOOL=TRUE option")
    else()
        message(STATUS "NOT FOUND")
        include(FetchContent)
        if(NOT EXISTS "${FETCHCONTENT_BASE_DIR}/cli11-src")
            message(STATUS "fetching CLI11 from: https://github.com/CLIUtils/CLI11...")
        else()
            message(STATUS "using cached CLI11 copy in ${FETCHCONTENT_BASE_DIR}/cli11-src")
        endif()
        FetchContent_Declare(
            cli11
            GIT_REPOSITORY https://github.com/CLIUtils/CLI11
            GIT_TAG        v2.4.2
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(cli11)
    endif()
else()
    message(STATUS "FOUND!")
endif()

# ── Qt Core (GUI/CLI consumers; src/core itself is framework-free) ──────
# The CLI's core-only transactions (config, translate filesystem loader) and
# the backends relay on Qt::Core, so it is only required when a consumer is
# built. A core/tests-only build stays Qt-free.
if(ZOWI_BUILD_GUI OR ZOWI_BUILD_CLI)
    find_package(Qt${ZOWI_QT_VERSION} REQUIRED COMPONENTS Core Network)
endif()

# ── Core library ───────────────────────────────────────────────
add_subdirectory(src/core)

# ── Firmware upload library (STK500v1 / Optiboot, pure C++) ─────
add_subdirectory(src/firmware)

# ── Qt Bluetooth (needed by GUI and CLI's BT backend) ───────────
# On Windows, we use the native bt_native backend instead of Qt Bluetooth
if((ZOWI_BUILD_GUI OR ZOWI_BUILD_CLI) AND NOT WIN32)
    find_package(Qt${ZOWI_QT_VERSION} REQUIRED COMPONENTS Bluetooth)
endif()

if(ZOWI_BUILD_GUI)
    find_package(Qt${ZOWI_QT_VERSION} REQUIRED COMPONENTS Gui Qml Quick QuickControls2 Network)
endif()

# ── SDL2 (game controller support in the GUI, optional) ─────────
# Only the game controller subsystem of SDL2 is used (no window, no video). Without
# SDL2 the GUI still builds: the controller simply never shows up. Linux: the
# system package (libsdl2-dev). Windows: the official prebuilt VC package is
# fetched when it is not found and FETCHLIBRARIES is on.
option(ZOWI_WITH_GAMEPAD "Game controller support in the GUI (SDL2)" ON)
set(ZOWI_HAVE_SDL2 OFF)
if(ZOWI_BUILD_GUI AND ZOWI_WITH_GAMEPAD)
    message(STATUS "Looking for SDL2 library...")
    find_package(SDL2 CONFIG QUIET)
    if(NOT SDL2_FOUND AND WIN32 AND FETCHLIBRARIES)
        set(ZOWI_SDL2_VERSION 2.30.10)
        include(FetchContent)
        message(STATUS "fetching SDL2 ${ZOWI_SDL2_VERSION} (VC prebuilt) from https://github.com/libsdl-org/SDL...")
        FetchContent_Declare(
            sdl2_vc
            URL https://github.com/libsdl-org/SDL/releases/download/release-${ZOWI_SDL2_VERSION}/SDL2-devel-${ZOWI_SDL2_VERSION}-VC.zip
        )
        FetchContent_MakeAvailable(sdl2_vc)
        find_package(SDL2 CONFIG QUIET PATHS "${sdl2_vc_SOURCE_DIR}/cmake" NO_DEFAULT_PATH)
    endif()
    if(SDL2_FOUND AND NOT TARGET SDL2::SDL2 AND DEFINED SDL2_LIBRARIES)
        # Some old sdl2-config.cmake files only set variables (jammy's 2.0.20 already
        # defines SDL2::SDL2; this is a safety net for older ones).
        add_library(SDL2::SDL2 INTERFACE IMPORTED)
        set_target_properties(SDL2::SDL2 PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDE_DIRS}"
            INTERFACE_LINK_LIBRARIES "${SDL2_LIBRARIES}")
    endif()
    if(TARGET SDL2::SDL2)
        set(ZOWI_HAVE_SDL2 ON)
        message(STATUS "FOUND! (game controller support on)")
    else()
        message(WARNING "SDL2 not found: the GUI is built without game controller support. "
                        "Install libsdl2-dev (Linux) or pass -DZOWI_WITH_GAMEPAD=OFF to silence this.")
    endif()
endif()

# ── Qt Bluetooth backend ─────────────────────────────────────────
# On Windows, we use bt_native instead of bt_qt
if((ZOWI_BUILD_GUI OR ZOWI_BUILD_CLI) AND NOT WIN32)
    add_subdirectory(src/backends/bt_qt)
endif()

# ── Native Windows Bluetooth backend (C++/WinRT SPP) ────────────
if((ZOWI_BUILD_GUI OR ZOWI_BUILD_CLI) AND WIN32)
    add_subdirectory(src/backends/bt_native)
endif()

# ── Serial (RFCOMM TTY + DTR auto-reset) backend ────────────────
# POSIX (termios, unistd, ioctl) or Windows (CreateFile/COM). Used by the CLI
# for USB flashing and by the GUI for the USB transport.
if((ZOWI_BUILD_CLI OR ZOWI_BUILD_GUI) AND NOT WIN32)
    add_subdirectory(src/backends/bt_serial)
endif()
if((ZOWI_BUILD_CLI OR ZOWI_BUILD_GUI) AND WIN32)
    add_subdirectory(src/backends/bt_serial_win)
endif()

# ── CLI executable ──────────────────────────────────────────────
if(ZOWI_BUILD_CLI)
    add_subdirectory(src/cli)
endif()

# ── Tests (enable_testing must come before any add_test) ────────
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(src/core/tests)

    # Black-box CLI tests (no physical robot required). Bash-based; runs from
    # the repository root and isolates session state in a temp dir.
    if(ZOWI_BUILD_CLI AND NOT WIN32)
        add_test(NAME cli_blackbox
            COMMAND bash ${CMAKE_SOURCE_DIR}/scripts/test/run-cli-blackbox.sh
        )
    endif()

    # Windows black-box CLI tests (backend-agnostic, bash under MSYS). Driven by
    # the tests-windows workflow; requires bash (present on windows-latest).
    if(ZOWI_BUILD_CLI AND WIN32)
        add_test(NAME cli_blackbox_win
            COMMAND bash ${CMAKE_SOURCE_DIR}/scripts/test/run-cli-blackbox-win.sh
        )
    endif()
endif()

# ── GUI application ─────────────────────────────────────────────
if(ZOWI_BUILD_GUI)
    add_subdirectory(src/gui)
endif()

# ── Install ──────────────────────────────────────────────────────
if(ZOWI_BUILD_GUI)
    install(TARGETS ZowiDesktop
        RUNTIME DESTINATION bin
    )

    install(FILES packaging/linux/zowi-desktop.desktop
        DESTINATION share/applications
    )

    install(FILES images/app_icon.png
        DESTINATION share/icons/hicolor/256x256/apps
        RENAME zowi-desktop.png
    )

    install(FILES packaging/linux/com.zowi.desktop.appdata.xml
        DESTINATION share/metainfo
    )

    # System-wide configuration file for system packages (.deb, prefix /usr):
    # /etc/ZowiDesktop/config.json overrides the compiled config.json and is kept
    # on upgrades (debhelper marks files under /etc as conffiles). See
    # docs/project/CONFIG_HOWTO.md.
    if(UNIX AND NOT APPLE AND CMAKE_INSTALL_PREFIX STREQUAL "/usr")
        install(FILES packaging/linux/zowidesktop-system-config.json
            DESTINATION /etc/ZowiDesktop
            RENAME config.json
        )
    endif()
endif()

if(ZOWI_BUILD_CLI)
    install(TARGETS zowi_cli
        RUNTIME DESTINATION bin
    )
endif()
