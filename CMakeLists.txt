cmake_minimum_required(VERSION 3.20)
set(TARGET xsynapse)
set(CMAKE_CXX_COMPILER clang++)
project(${TARGET} VERSION 1.0.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XSYNAPSE_STABLE_RELEASE "Channel as stable release" OFF)
option(XSYNAPSE_GUI "Build the Qt window, when Qt and x::ui are there" ON)
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
if(WIN32)
    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)
endif()

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
find_package(libx 0.7 CONFIG REQUIRED COMPONENTS app design security net web mcp term) # xsuite library
if(XSYNAPSE_GUI)
    find_package(libx 0.7 CONFIG QUIET OPTIONAL_COMPONENTS ui) # Qt6 widgets of the window
    if(NOT TARGET x::ui)
        message(STATUS "x::ui not found: xsynapse is built without the Qt window")
    endif()
endif()

find_package(SQLite3 REQUIRED) # the index, built with FTS5
# Searched as files: the same calls work with the sysroot of MinGW
find_path(ZSTD_INCLUDE zstd.h PATH_SUFFIXES zstd REQUIRED) # mingw64-zstd of Fedora: include/zstd/
find_library(ZSTD_LIBRARY NAMES zstd REQUIRED)
find_path(PCRE2_INCLUDE pcre2.h REQUIRED)
find_library(PCRE2_LIBRARY NAMES pcre2-8 REQUIRED)

# ccache
find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC_CORE
    # Note
    src/xsynapse/core/note/dates.cpp
    src/xsynapse/core/note/format.cpp
    src/xsynapse/core/note/Note.cpp
    src/xsynapse/core/note/references.cpp

    # Vault
    src/xsynapse/core/vault/Archive.cpp
    src/xsynapse/core/vault/config.cpp
    src/xsynapse/core/vault/Library.cpp
    src/xsynapse/core/vault/packing.cpp
    src/xsynapse/core/vault/places.cpp
    src/xsynapse/core/vault/Vault.cpp

    # Index
    src/xsynapse/core/index/Database.cpp
    src/xsynapse/core/index/reading.cpp
    src/xsynapse/core/index/writing.cpp

    # Search
    src/xsynapse/core/search/fuzzy.cpp
    src/xsynapse/core/search/grep.cpp
    src/xsynapse/core/search/query.cpp
    src/xsynapse/core/search/search.cpp

    # Meaning (vectors of a local model server)
    src/xsynapse/core/meaning/codec.cpp
    src/xsynapse/core/meaning/HttpEmbedder.cpp
    src/xsynapse/core/meaning/meaning.cpp
    src/xsynapse/core/meaning/profiles.cpp

    # Edit, browse & graph
    src/xsynapse/core/browse/browse.cpp
    src/xsynapse/core/browse/preview.cpp
    src/xsynapse/core/edit/operations.cpp
    src/xsynapse/core/graph/Camera.cpp
    src/xsynapse/core/graph/graph.cpp
    src/xsynapse/core/graph/Layout.cpp
    src/xsynapse/core/graph/Solver.cpp

    # Agents
    src/xsynapse/core/access/rights.cpp
    src/xsynapse/core/agent/Builder.cpp
    src/xsynapse/core/agent/draft.cpp
    src/xsynapse/core/agent/reading.cpp
    src/xsynapse/core/agent/Refresher.cpp
    src/xsynapse/core/agent/render.cpp
    src/xsynapse/core/agent/Seeker.cpp
    src/xsynapse/core/agent/Service.cpp
    src/xsynapse/core/agent/Session.cpp
    src/xsynapse/core/agent/writing.cpp
    src/xsynapse/core/mcp/tools.cpp
    src/xsynapse/core/setup/agents.cpp
    src/xsynapse/core/setup/plan.cpp

    # Obsidian, git & settings
    src/xsynapse/core/obsidian/export.cpp
    src/xsynapse/core/obsidian/import.cpp
    src/xsynapse/core/obsidian/markdown.cpp
    src/xsynapse/core/settings/Settings.cpp
    src/xsynapse/core/sync/conflicts.cpp
    src/xsynapse/core/sync/merge.cpp
    src/xsynapse/core/sync/pull.cpp
    src/xsynapse/core/sync/Repo.cpp
    src/xsynapse/core/sync/secrets.cpp
    src/xsynapse/core/sync/settle.cpp
    src/xsynapse/core/sync/sync.cpp
)
if(WIN32)
    list(APPEND SRC_CORE
        src/xsynapse/platform/windows/folders.cpp
        src/xsynapse/platform/windows/gpu.cpp
        src/xsynapse/platform/windows/terminal.cpp
    )
else()
    list(APPEND SRC_CORE
        src/xsynapse/platform/linux/folders.cpp
        src/xsynapse/platform/linux/gpu.cpp
        src/xsynapse/platform/linux/terminal.cpp
    )
endif()

set(SRC_FRONT
    # Command line
    src/xsynapse/ui/cli/agent_commands.cpp
    src/xsynapse/ui/cli/Arguments.cpp
    src/xsynapse/ui/cli/commands.cpp
    src/xsynapse/ui/cli/interface_commands.cpp
    src/xsynapse/ui/cli/sync_commands.cpp
    src/xsynapse/ui/cli/rights_commands.cpp
    src/xsynapse/ui/cli/system_commands.cpp
    src/xsynapse/ui/cli/vault_commands.cpp
    src/xsynapse/ui/cli/web_commands.cpp

    # Terminal interface
    src/xsynapse/ui/tty/actions.cpp
    src/xsynapse/ui/tty/Braille.cpp
    src/xsynapse/ui/tty/draw.cpp
    src/xsynapse/ui/tty/Finder.cpp
    src/xsynapse/ui/tty/keys.cpp
    src/xsynapse/ui/tty/markdown.cpp
    src/xsynapse/ui/tty/neighbourhood.cpp
    src/xsynapse/ui/tty/run.cpp
    src/xsynapse/ui/tty/Screen.cpp
    src/xsynapse/ui/tty/tree.cpp

    # Web pages, devices & remote agents
    src/xsynapse/ui/web/api.cpp
    src/xsynapse/ui/web/api_read.cpp
    src/xsynapse/ui/web/api_write.cpp
    src/xsynapse/ui/web/Gate.cpp
    src/xsynapse/ui/web/pages.cpp
    src/xsynapse/ui/web/payload.cpp
    src/xsynapse/ui/web/RemoteAgents.cpp
    src/xsynapse/ui/web/Searches.cpp
    src/xsynapse/ui/web/serve.cpp
    src/xsynapse/ui/web/Site.cpp
)

# Part of the front library: the `gui` command starts it
set(SRC_GUI
    # Qt window
    src/xsynapse/ui/gui/dialogs.cpp
    src/xsynapse/ui/gui/GraphPage.cpp
    src/xsynapse/ui/gui/GraphView.cpp
    src/xsynapse/ui/gui/gui.cpp
    src/xsynapse/ui/gui/LinksPanel.cpp
    src/xsynapse/ui/gui/MainWindow.cpp
    src/xsynapse/ui/gui/note_actions.cpp
    src/xsynapse/ui/gui/NotePane.cpp
    src/xsynapse/ui/gui/Palette.cpp
    src/xsynapse/ui/gui/Sidebar.cpp
    src/xsynapse/ui/gui/sync_dialog.cpp
    src/xsynapse/ui/gui/texts.cpp
)

set(SRC
    # Entry
    src/xsynapse/main.cpp
)

add_library(${TARGET}_core STATIC ${SRC_CORE})
add_library(${TARGET}_front STATIC ${SRC_FRONT})
add_executable(${TARGET} ${SRC})
if(WIN32)
    enable_language(RC)
    # Icon, version and UTF-8 manifest of the .exe
    configure_file(${CMAKE_SOURCE_DIR}/packaging/windows/xsynapse.rc.in ${CMAKE_BINARY_DIR}/xsynapse.rc @ONLY)
    target_sources(${TARGET} PRIVATE ${CMAKE_BINARY_DIR}/xsynapse.rc)
endif()

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET}_core PUBLIC include)
target_include_directories(${TARGET}_core SYSTEM PRIVATE ${ZSTD_INCLUDE} ${PCRE2_INCLUDE})
target_compile_definitions(${TARGET}_core PUBLIC XSYNAPSE_VERSION="${PROJECT_VERSION}")
target_link_libraries(${TARGET}_core PUBLIC
    utils::utils
    x::app
    x::security
    x::mcp
)
target_link_libraries(${TARGET}_core PRIVATE
    SQLite::SQLite3
    ${ZSTD_LIBRARY}
    ${PCRE2_LIBRARY}
)
target_link_libraries(${TARGET}_front PUBLIC
    ${TARGET}_core
    x::design
    x::net
    x::web
    x::term
)
x_web_pack(${TARGET}_front FOLDER web/app NAME app_pack NAMESPACE xsynapse::web) # the pages, inside the binary
if(XSYNAPSE_GUI AND TARGET x::ui)
    target_sources(${TARGET}_front PRIVATE ${SRC_GUI})
    target_link_libraries(${TARGET}_front PUBLIC x::ui)
    target_compile_definitions(${TARGET}_front PUBLIC XSYNAPSE_GUI)
endif()
target_link_libraries(${TARGET} PRIVATE ${TARGET}_front)

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_build_types(${TARGET}_core)
x_build_types(${TARGET}_front)
x_build_types(${TARGET})
if(WIN32)
    # Qt is in DLLs, shipped with the program: a static winpthread here would be a second copy of theirs
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++)
    # Video memory of the cards, told by Windows itself
    target_link_libraries(${TARGET}_core PUBLIC dxgi)
endif()

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})
install(DIRECTORY ${CMAKE_BINARY_DIR}/licenses/ DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET} OPTIONAL)
if(XSYNAPSE_GUI AND TARGET x::ui AND NOT WIN32)
    install(FILES packaging/${TARGET}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES packaging/${TARGET}.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()

## Completions, written by the program itself (not when it is cross compiled)
if(NOT CMAKE_CROSSCOMPILING)
    set(XSYNAPSE_COMPLETIONS ${CMAKE_BINARY_DIR}/completions)
    set(XSYNAPSE_COMPLETION_FILES
        ${XSYNAPSE_COMPLETIONS}/${TARGET}.bash
        ${XSYNAPSE_COMPLETIONS}/_${TARGET}
        ${XSYNAPSE_COMPLETIONS}/${TARGET}.fish
    )
    add_custom_command(
        OUTPUT ${XSYNAPSE_COMPLETION_FILES}
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${TARGET}> -DOUTPUT=${XSYNAPSE_COMPLETIONS}
            -P ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        DEPENDS ${TARGET} ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        COMMENT "Shell completions of ${TARGET}"
        VERBATIM
    )
    add_custom_target(${TARGET}_completions ALL DEPENDS ${XSYNAPSE_COMPLETION_FILES})
    install(FILES ${XSYNAPSE_COMPLETIONS}/${TARGET}.bash
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bash-completion/completions RENAME ${TARGET}
    )
    install(FILES ${XSYNAPSE_COMPLETIONS}/_${TARGET} DESTINATION ${CMAKE_INSTALL_DATADIR}/zsh/site-functions)
    install(FILES ${XSYNAPSE_COMPLETIONS}/${TARGET}.fish DESTINATION ${CMAKE_INSTALL_DATADIR}/fish/vendor_completions.d)
endif()

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND bash cmake/scripts/check_files.sh unregistered ${SRC} ${SRC_CORE} ${SRC_FRONT} ${SRC_GUI}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    VERBATIM
)

# =========================
# Package Building
# =========================
add_custom_target(package_release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target package --parallel
    VERBATIM
)

include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL "https://github.com/TsukiNi22/xsynapse"
    STABLE ${XSYNAPSE_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
# RPM finds its shared libraries alone, DEB and Arch do not; git syncs the vaults, curl reaches the model server
set(XSYNAPSE_RPM git-core curl)
set(XSYNAPSE_DEB "libssl3 | libssl3t64" libsqlite3-0 libzstd1 libpcre2-8-0 git curl)
set(XSYNAPSE_ARCH openssl sqlite zstd pcre2 git curl)
if(WIN32)
    set(XSYNAPSE_RPM mingw64-openssl mingw64-sqlite mingw64-zstd mingw64-pcre2)
    set(XSYNAPSE_DEB "")
    set(XSYNAPSE_ARCH "")
endif()
if(XSYNAPSE_GUI AND TARGET x::ui)
    if(WIN32)
        list(APPEND XSYNAPSE_RPM mingw64-qt6-qtbase)
    else()
        list(APPEND XSYNAPSE_DEB "libqt6widgets6t64 | libqt6widgets6")
        list(APPEND XSYNAPSE_ARCH qt6-base)
    endif()
endif()
x_package(NAME ${TARGET} SUMMARY "Knowledge vault for people and AI agents: notes, links, search and graph"
    RPM ${XSYNAPSE_RPM}
    DEB ${XSYNAPSE_DEB}
    ARCH ${XSYNAPSE_ARCH}
)
x_packaging_end()
