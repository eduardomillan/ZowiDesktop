# src/core/tests/CMakeLists.txt

# The tests check with assert(): keep it active in Release builds (-DNDEBUG).
if(MSVC)
    add_compile_options(/UNDEBUG)
else()
    add_compile_options(-UNDEBUG)
endif()

add_executable(test_session_store test_session_store.cpp)
target_link_libraries(test_session_store PRIVATE Zowi::core)
add_test(NAME test_session_store COMMAND test_session_store)

add_executable(test_config_store test_config_store.cpp)
target_link_libraries(test_config_store PRIVATE Zowi::core)
add_test(NAME test_config_store COMMAND test_config_store)

add_executable(test_app_logs test_app_logs.cpp)
target_link_libraries(test_app_logs PRIVATE Zowi::core)
add_test(NAME test_app_logs COMMAND test_app_logs)

add_executable(test_diagnostics test_diagnostics.cpp)
target_link_libraries(test_diagnostics PRIVATE Zowi::core)
add_test(NAME test_diagnostics COMMAND test_diagnostics)

add_executable(test_update_rules test_update_rules.cpp)
target_link_libraries(test_update_rules PRIVATE Zowi::core)
add_test(NAME test_update_rules COMMAND test_update_rules)

add_executable(test_zip_writer test_zip_writer.cpp)
target_link_libraries(test_zip_writer PRIVATE Zowi::core)
add_test(NAME test_zip_writer COMMAND test_zip_writer)

add_executable(test_shell_history test_shell_history.cpp)
target_link_libraries(test_shell_history PRIVATE Zowi::core)
add_test(NAME test_shell_history COMMAND test_shell_history)

add_executable(test_connection_controller test_connection_controller.cpp)
target_link_libraries(test_connection_controller PRIVATE Zowi::core)
add_test(NAME test_connection_controller COMMAND test_connection_controller)

add_executable(test_translation_engine test_translation_engine.cpp)
target_link_libraries(test_translation_engine PRIVATE Zowi::core)
add_test(NAME test_translation_engine COMMAND test_translation_engine)

add_executable(test_robot_commands test_robot_commands.cpp)
target_link_libraries(test_robot_commands PRIVATE Zowi::core)
add_test(NAME test_robot_commands COMMAND test_robot_commands)

add_executable(test_calibration_session test_calibration_session.cpp)
target_link_libraries(test_calibration_session PRIVATE Zowi::core)
add_test(NAME test_calibration_session COMMAND test_calibration_session)

add_executable(test_message_parser test_message_parser.cpp)
target_link_libraries(test_message_parser PRIVATE Zowi::core)
add_test(NAME test_message_parser COMMAND test_message_parser)

add_executable(test_movement_sequencer test_movement_sequencer.cpp)
target_link_libraries(test_movement_sequencer PRIVATE Zowi::core)
add_test(NAME test_movement_sequencer COMMAND test_movement_sequencer)

add_executable(test_robot_state test_robot_state.cpp)
target_link_libraries(test_robot_state PRIVATE Zowi::core)
add_test(NAME test_robot_state COMMAND test_robot_state)

add_executable(test_projects_store test_projects_store.cpp)
target_link_libraries(test_projects_store PRIVATE Zowi::core)
add_test(NAME test_projects_store COMMAND test_projects_store)

add_executable(test_zowi_dice test_zowi_dice.cpp)
target_link_libraries(test_zowi_dice PRIVATE Zowi::core)
add_test(NAME test_zowi_dice COMMAND test_zowi_dice)

add_executable(test_mouths_game test_mouths_game.cpp)
target_link_libraries(test_mouths_game PRIVATE Zowi::core)
add_test(NAME test_mouths_game COMMAND test_mouths_game)

add_executable(test_timeline_command test_timeline_command.cpp)
target_link_libraries(test_timeline_command PRIVATE Zowi::core)
add_test(NAME test_timeline_command COMMAND test_timeline_command)

add_executable(test_timeline_player test_timeline_player.cpp)
target_link_libraries(test_timeline_player PRIVATE Zowi::core)
add_test(NAME test_timeline_player COMMAND test_timeline_player)

add_executable(test_ranking_store test_ranking_store.cpp)
target_link_libraries(test_ranking_store PRIVATE Zowi::core)
add_test(NAME test_ranking_store COMMAND test_ranking_store)

add_executable(test_timeline_score test_timeline_score.cpp)
target_link_libraries(test_timeline_score PRIVATE Zowi::core)
add_test(NAME test_timeline_score COMMAND test_timeline_score)

add_executable(test_ranking_online test_ranking_online.cpp)
target_link_libraries(test_ranking_online PRIVATE Zowi::core)
add_test(NAME test_ranking_online COMMAND test_ranking_online)

add_executable(test_achievements test_achievements.cpp)
target_link_libraries(test_achievements PRIVATE Zowi::core)
add_test(NAME test_achievements COMMAND test_achievements)

add_executable(test_connection_rules test_connection_rules.cpp)
target_link_libraries(test_connection_rules PRIVATE Zowi::core)
add_test(NAME test_connection_rules COMMAND test_connection_rules)

add_executable(test_robot_link test_robot_link.cpp)
target_link_libraries(test_robot_link PRIVATE Zowi::core)
add_test(NAME test_robot_link COMMAND test_robot_link)

add_executable(test_transport_manager test_transport_manager.cpp)
target_link_libraries(test_transport_manager PRIVATE Zowi::core)
add_test(NAME test_transport_manager COMMAND test_transport_manager)

add_executable(test_usb_probe test_usb_probe.cpp)
target_link_libraries(test_usb_probe PRIVATE Zowi::core)
add_test(NAME test_usb_probe COMMAND test_usb_probe)

add_executable(test_firmware_restore test_firmware_restore.cpp)
target_link_libraries(test_firmware_restore PRIVATE Zowi::core)
add_test(NAME test_firmware_restore COMMAND test_firmware_restore)

add_executable(test_key_map test_key_map.cpp)
target_link_libraries(test_key_map PRIVATE Zowi::core)
add_test(NAME test_key_map COMMAND test_key_map)

add_executable(test_gamepad_map test_gamepad_map.cpp)
target_link_libraries(test_gamepad_map PRIVATE Zowi::core)
add_test(NAME test_gamepad_map COMMAND test_gamepad_map)

add_executable(test_projects_progress test_projects_progress.cpp)
target_link_libraries(test_projects_progress PRIVATE Zowi::core)
add_test(NAME test_projects_progress COMMAND test_projects_progress)
