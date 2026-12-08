# src/cli/CMakeLists.txt
# Built in: the translations, and app.qrc (src/config.json and the three firmwares), so an
# installed zowi_cli works from any folder. Files in the current folder win (see cli_state.h).
qt6_add_resources(CLI_I18N_RC ${CMAKE_SOURCE_DIR}/i18n.qrc ${CMAKE_SOURCE_DIR}/app.qrc OPTIONS --no-zstd)
add_executable(zowi_cli
    main.cpp
    cli_state.cpp
    cli_util.cpp
    cli_commands.cpp
    cli_doctor.cpp
    cli_network.cpp
    cli_version.cpp
    cli_support.cpp
    line_editor.cpp
)

target_link_libraries(zowi_cli PRIVATE
    Zowi::core
    Zowi::firmware
    Qt${ZOWI_QT_VERSION}::Core
    Qt${ZOWI_QT_VERSION}::Network
    CLI11::CLI11
)

# The Debian package build checks the update source of its own repository (see cli_network.cpp).
if(ZOWI_DEBIAN_PACKAGE)
    target_compile_definitions(zowi_cli PRIVATE ZOWI_DEBIAN_PACKAGE=1)
endif()
target_compile_definitions(zowi_cli PRIVATE ZOWI_VERSION="${PROJECT_VERSION}")

# The project ids (projects/index.json, in order) are compiled in, so `projects unblock`
# knows them without reading any folder. Re-configures when the file changes.
set(ZOWI_PROJECTS_INDEX ${CMAKE_SOURCE_DIR}/projects/index.json)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ZOWI_PROJECTS_INDEX})
file(READ ${ZOWI_PROJECTS_INDEX} ZOWI_PROJECTS_JSON)
string(REGEX MATCH "\"projects\"[ \t\r\n]*:[ \t\r\n]*\\[([^]]*)\\]" _projects_array "${ZOWI_PROJECTS_JSON}")
string(REGEX MATCHALL "\"[A-Za-z0-9_-]+\"" _project_ids "${CMAKE_MATCH_1}")
string(REPLACE "\"" "" _project_ids "${_project_ids}")
string(REPLACE ";" "," ZOWI_PROJECT_IDS "${_project_ids}")
if(ZOWI_PROJECT_IDS STREQUAL "")
    message(FATAL_ERROR "zowi_cli: no project ids found in ${ZOWI_PROJECTS_INDEX}")
endif()
target_compile_definitions(zowi_cli PRIVATE ZOWI_PROJECT_IDS="${ZOWI_PROJECT_IDS}")

# Qt Bluetooth backend (Linux/macOS only)
if(NOT WIN32)
    target_link_libraries(zowi_cli PRIVATE Zowi::bt_qt Qt${ZOWI_QT_VERSION}::Bluetooth)
endif()
target_sources(zowi_cli PRIVATE ${CLI_I18N_RC})

if(NOT WIN32)
    target_link_libraries(zowi_cli PRIVATE Zowi::bt_serial)
    target_compile_definitions(zowi_cli PRIVATE ZOWI_HAVE_SERIAL=1)
endif()
if(WIN32)
    target_link_libraries(zowi_cli PRIVATE Zowi::bt_serial_win)
    target_compile_definitions(zowi_cli PRIVATE ZOWI_HAVE_SERIAL=1)
endif()

if(WIN32)
    target_link_libraries(zowi_cli PRIVATE Zowi::bt_native)
    target_compile_definitions(zowi_cli PRIVATE ZOWI_HAVE_NATIVE_BT=1)
endif()

# Grant CAP_NET_ADMIN so the CLI can bind RFCOMM / flash firmware without sudo.
# Applied on every (re)build because the binary is overwritten and loses the
# capability. Uses `sudo -n` (non-interactive) so a build without cached sudo
# credentials does not hang or fail; it just prints a reminder instead.
find_program(SETCAP_PROGRAM setcap)
if(SETCAP_PROGRAM)
    add_custom_command(TARGET zowi_cli POST_BUILD
        COMMAND bash -c "sudo -n ${SETCAP_PROGRAM} cap_net_admin+ep '$<TARGET_FILE:zowi_cli>' 2>/dev/null || echo 'NOTE: could not auto-apply CAP_NET_ADMIN (run: sudo setcap cap_net_admin+ep $<TARGET_FILE:zowi_cli>)'"
        COMMENT "Granting CAP_NET_ADMIN to zowi_cli (needs sudo)"
        VERBATIM)
endif()

