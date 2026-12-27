# src/gui/CMakeLists.txt

# Auto-generate views.qrc, images.qrc, projects.qrc, fonts.qrc from disk globbing.
# app.qrc and i18n.qrc remain manually maintained (small, with custom aliases/locales).
include(${CMAKE_SOURCE_DIR}/cmake/GenerateQrc.cmake)

set(GENERATED_QRC_DIR ${CMAKE_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_QRC_DIR})

# Generate views.qrc: all .qml files under src/views/
zowi_generate_qrc(${GENERATED_QRC_DIR}/views.qrc ${CMAKE_SOURCE_DIR} "/"
    ${CMAKE_SOURCE_DIR}/src/views/*.qml
    ${CMAKE_SOURCE_DIR}/src/views/screens/*.qml
    ${CMAKE_SOURCE_DIR}/src/views/components/*.qml
    ${CMAKE_SOURCE_DIR}/src/views/components/*.js
)

# Generate images.qrc: image assets under images/ (excludes other formats like .xcf)
zowi_generate_qrc(${GENERATED_QRC_DIR}/images.qrc ${CMAKE_SOURCE_DIR} "/"
    ${CMAKE_SOURCE_DIR}/images/*.png
    ${CMAKE_SOURCE_DIR}/images/*.jpg
    ${CMAKE_SOURCE_DIR}/images/*.jpeg
    ${CMAKE_SOURCE_DIR}/images/*/*.png
    ${CMAKE_SOURCE_DIR}/images/*/*.jpg
    ${CMAKE_SOURCE_DIR}/images/*/*.jpeg
)

# Generate projects.qrc: project data and locale pages/quizzes/strings
zowi_generate_qrc(${GENERATED_QRC_DIR}/projects.qrc ${CMAKE_SOURCE_DIR}/projects "/projects"
    ${CMAKE_SOURCE_DIR}/projects/*.json
    ${CMAKE_SOURCE_DIR}/projects/*/*.json
    ${CMAKE_SOURCE_DIR}/projects/*/*.html
)

# Generate themes.qrc: the colour themes (themes/<id>.json, see docs/project/COLORS_HOWTO.md)
zowi_generate_qrc(${GENERATED_QRC_DIR}/themes.qrc ${CMAKE_SOURCE_DIR}/themes "/themes"
    ${CMAKE_SOURCE_DIR}/themes/*.json
)

# Generate fonts.qrc: bundled Noto Sans (OFL) so every translated text renders
# with full Latin/Cyrillic coverage regardless of the system fonts.
zowi_generate_qrc(${GENERATED_QRC_DIR}/fonts.qrc ${CMAKE_SOURCE_DIR} "/"
    ${CMAKE_SOURCE_DIR}/fonts/*.ttf
)

set(GUI_QRC_FILES
    ${GENERATED_QRC_DIR}/fonts.qrc
    ${GENERATED_QRC_DIR}/views.qrc
    ${CMAKE_SOURCE_DIR}/app.qrc
    ${GENERATED_QRC_DIR}/images.qrc
    ${CMAKE_SOURCE_DIR}/i18n.qrc
    ${GENERATED_QRC_DIR}/projects.qrc
    ${GENERATED_QRC_DIR}/themes.qrc
)
if(ZOWI_QT_VERSION EQUAL 6)
    qt6_add_resources(GUI_RESOURCES ${GUI_QRC_FILES} OPTIONS --no-zstd)
else()
    qt5_add_resources(GUI_RESOURCES ${GUI_QRC_FILES})
endif()

if(WIN32)
    set(ZOWI_ICON_PATH "${CMAKE_SOURCE_DIR}/images/app_icon.ico")
    configure_file(${CMAKE_SOURCE_DIR}/images/app_icon.rc.in
                   ${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc @ONLY)
endif()

add_executable(ZowiDesktop WIN32
    main.cpp
    controllers/SessionController.cpp
    controllers/TranslatorController.cpp
    controllers/RobotController.cpp
    controllers/ConfigController.cpp
    controllers/ThemeController.cpp
    controllers/UpdateRulesController.cpp
    controllers/CalibrationSessionController.cpp
    controllers/CommandsController.cpp
    controllers/ProjectsController.cpp
    controllers/ZowiDiceController.cpp
    controllers/MouthsGameController.cpp
    controllers/TimelineController.cpp
    controllers/RankingController.cpp
    controllers/AchievementsController.cpp
    controllers/OnlineRankingClient.cpp
    controllers/SingleInstanceController.cpp
    controllers/GamepadController.cpp
    ${GUI_RESOURCES}
)

if(WIN32)
    target_sources(ZowiDesktop PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc")
endif()

target_include_directories(ZowiDesktop PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(ZowiDesktop PRIVATE ZOWI_VERSION="${PROJECT_VERSION}" ZOWI_TITLE_VERSION="${ZOWI_TITLE_VERSION}")
if(ZOWI_DEBIAN_PACKAGE)
    target_compile_definitions(ZowiDesktop PRIVATE ZOWI_DEBIAN_PACKAGE=1)
endif()

target_link_libraries(ZowiDesktop PRIVATE
    Zowi::core
    Zowi::firmware
    Qt${ZOWI_QT_VERSION}::Core
    Qt${ZOWI_QT_VERSION}::Quick
    Qt${ZOWI_QT_VERSION}::QuickControls2
    Qt${ZOWI_QT_VERSION}::Network
)

# Qt Bluetooth backend (Linux/macOS only)
if(NOT WIN32)
    target_link_libraries(ZowiDesktop PRIVATE Zowi::bt_qt)
endif()

# Serial/USB transport. Provides the USB connection option.
if(NOT WIN32)
    target_link_libraries(ZowiDesktop PRIVATE Zowi::bt_serial)
    target_compile_definitions(ZowiDesktop PRIVATE ZOWI_HAVE_SERIAL=1)
endif()
if(WIN32)
    target_link_libraries(ZowiDesktop PRIVATE Zowi::bt_serial_win)
    target_compile_definitions(ZowiDesktop PRIVATE ZOWI_HAVE_SERIAL=1)
endif()

# Native Windows Bluetooth (C++/WinRT SPP). Replaces BlueZ on Windows.
if(WIN32)
    target_link_libraries(ZowiDesktop PRIVATE Zowi::bt_native)
    target_compile_definitions(ZowiDesktop PRIVATE ZOWI_HAVE_NATIVE_BT=1)
endif()

# Game controller (SDL2, optional: see the top-level CMakeLists.txt). Without it,
# GamepadController builds as a stub that never sees a controller.
if(ZOWI_HAVE_SDL2)
    target_link_libraries(ZowiDesktop PRIVATE SDL2::SDL2)
    target_compile_definitions(ZowiDesktop PRIVATE ZOWI_HAVE_SDL2=1)
    if(WIN32)
        # SDL2.dll next to ZowiDesktop.exe (windeployqt only collects Qt).
        add_custom_command(TARGET ZowiDesktop POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_FILE:SDL2::SDL2> $<TARGET_FILE_DIR:ZowiDesktop>)
    endif()
endif()

add_executable(zowi_screen_preview
    preview_main.cpp
    controllers/TranslatorController.cpp
    controllers/ConfigController.cpp
    controllers/ThemeController.cpp
    controllers/CalibrationSessionController.cpp
    controllers/CommandsController.cpp
    controllers/MouthsGameController.cpp
    controllers/ProjectsController.cpp
    controllers/SessionController.cpp
    controllers/RobotController.cpp
    controllers/TimelineController.cpp
    controllers/RankingController.cpp
    controllers/AchievementsController.cpp
    controllers/OnlineRankingClient.cpp
    ${GUI_RESOURCES}
)

target_include_directories(zowi_screen_preview PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(zowi_screen_preview PRIVATE ZOWI_VERSION="${PROJECT_VERSION}" ZOWI_TITLE_VERSION="${ZOWI_TITLE_VERSION}")

target_link_libraries(zowi_screen_preview PRIVATE
    Zowi::core
    Zowi::firmware
    Qt${ZOWI_QT_VERSION}::Core
    Qt${ZOWI_QT_VERSION}::Gui
    Qt${ZOWI_QT_VERSION}::Qml
    Qt${ZOWI_QT_VERSION}::Quick
    Qt${ZOWI_QT_VERSION}::QuickControls2
    Qt${ZOWI_QT_VERSION}::Network
)

if(BUILD_TESTS)
    add_executable(test_update_check tests/test_update_check.cpp controllers/UpdateRulesController.cpp)
    target_include_directories(test_update_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(test_update_check PRIVATE Zowi::core Qt${ZOWI_QT_VERSION}::Core)
    add_test(NAME test_update_check COMMAND test_update_check)

    add_executable(test_theme tests/test_theme.cpp controllers/ThemeController.cpp controllers/ConfigController.cpp)
    target_include_directories(test_theme PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(test_theme PRIVATE ZOWI_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_link_libraries(test_theme PRIVATE Zowi::core Qt${ZOWI_QT_VERSION}::Core Qt${ZOWI_QT_VERSION}::Gui Qt${ZOWI_QT_VERSION}::Qml)
    add_test(NAME test_theme COMMAND test_theme)

    # No colour of its own in the QML: every colour is a color_* key (see COLORS_HOWTO.md).
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME check_colors COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/check_colors.py ${CMAKE_SOURCE_DIR})
    endif()

    add_executable(test_session_controller
        tests/test_session_controller.cpp
        controllers/SessionController.cpp
    )
    target_include_directories(test_session_controller PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(test_session_controller PRIVATE Zowi::core Qt${ZOWI_QT_VERSION}::Core)
    add_test(NAME test_session_controller COMMAND test_session_controller)

    add_executable(test_online_ranking_client
        tests/test_online_ranking_client.cpp
        controllers/OnlineRankingClient.cpp
        controllers/RankingController.cpp
        controllers/SessionController.cpp
    )
    target_include_directories(test_online_ranking_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(test_online_ranking_client PRIVATE Zowi::core Qt${ZOWI_QT_VERSION}::Core Qt${ZOWI_QT_VERSION}::Network)
    add_test(NAME test_online_ranking_client COMMAND test_online_ranking_client)
endif()

# Qt Bluetooth backend (Linux/macOS only)
if(NOT WIN32)
    target_link_libraries(zowi_screen_preview PRIVATE Zowi::bt_qt)
endif()

# Serial/USB transport. Provides the USB connection option.
if(NOT WIN32)
    target_link_libraries(zowi_screen_preview PRIVATE Zowi::bt_serial)
    target_compile_definitions(zowi_screen_preview PRIVATE ZOWI_HAVE_SERIAL=1)
endif()
if(WIN32)
    target_link_libraries(zowi_screen_preview PRIVATE Zowi::bt_serial_win)
    target_compile_definitions(zowi_screen_preview PRIVATE ZOWI_HAVE_SERIAL=1)
endif()

# Native Windows Bluetooth (C++/WinRT SPP). Replaces BlueZ on Windows.
if(WIN32)
    target_link_libraries(zowi_screen_preview PRIVATE Zowi::bt_native)
    target_compile_definitions(zowi_screen_preview PRIVATE ZOWI_HAVE_NATIVE_BT=1)
endif()

# Grant CAP_NET_ADMIN so the GUI can connect via BlueZ SPP without root.
find_program(SETCAP_PROGRAM setcap)
if(SETCAP_PROGRAM)
    add_custom_command(TARGET ZowiDesktop POST_BUILD
        COMMAND bash -c "sudo -n ${SETCAP_PROGRAM} cap_net_admin+ep '$<TARGET_FILE:ZowiDesktop>' 2>/dev/null || echo 'NOTE: could not auto-apply CAP_NET_ADMIN (run: sudo setcap cap_net_admin+ep $<TARGET_FILE:ZowiDesktop>)'"
        COMMENT "Granting CAP_NET_ADMIN to ZowiDesktop (needs sudo)"
        VERBATIM)
endif()
