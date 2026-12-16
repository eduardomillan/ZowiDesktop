# src/core/CMakeLists.txt
add_library(zowi_core STATIC
    src/session_store.cpp
    src/config_store.cpp
    src/app_logs.cpp
    src/diagnostics.cpp
    src/update_check.cpp
    src/zip_writer.cpp
    src/shell_history.cpp
    src/connection_controller.cpp
    src/translation_engine.cpp
    src/robot_commands.cpp
    src/calibration_session.cpp
    src/message_parser.cpp
    src/movement_sequencer.cpp
    src/robot_state.cpp
    src/projects_store.cpp
    src/projects_preferences_store.cpp
    src/zowi_dice.cpp
    src/mouths_game.cpp
    src/timeline_command.cpp
    src/timeline_player.cpp
    src/timeline_score.cpp
    src/ranking_store.cpp
    src/ranking_online.cpp
    src/achievements.cpp
    src/connection_rules.cpp
    src/robot_link.cpp
    src/transport_manager.cpp
    src/usb_probe.cpp
    src/firmware_restore.cpp
    src/key_map.cpp
    src/gamepad_map.cpp
    src/projects_progress.cpp
)

target_include_directories(zowi_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(zowi_core PUBLIC cxx_std_20)
# zowi_firmware (pure C++, no Qt, no dependency on core): the connection controller
# owns the firmware installer used by the restore sequence.
target_link_libraries(zowi_core
    PUBLIC nlohmann_json::nlohmann_json zowi_firmware
)

# Core is framework-free (no Qt): used by the CLI, the GUI and, potentially,
# Android/Flutter hosts via FFI/JNI.
add_library(Zowi::core ALIAS zowi_core)
