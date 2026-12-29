# =========================
# Requirement
# =========================
find_package(GTest QUIET) # test framework of the system
if (NOT GTest_FOUND)
    include(FetchContent) # cross compiling: the sysroot has no GoogleTest
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()
find_package(libx 0.8 CONFIG REQUIRED COMPONENTS testkit) # sandbox of the user folders
include(GoogleTest)

# =========================
# Sources
# =========================
set(SRC_TESTS
    # Core (sub-part: notes & vaults)
    core/note/format_test.cpp
    core/note/references_test.cpp
    core/vault/vault_test.cpp

    # Core (sub-part: index & search)
    core/index/index_test.cpp
    core/meaning/meaning_test.cpp
    core/search/search_test.cpp

    # Core (sub-part: edit, browse & graph)
    core/browse/browse_test.cpp
    core/edit/operations_test.cpp
    core/graph/graph_test.cpp

    # Core (sub-part: agents)
    core/access/rights_test.cpp
    core/agent/builder_test.cpp
    core/agent/draft_test.cpp
    core/agent/refresher_test.cpp
    core/agent/seeker_test.cpp
    core/agent/service_test.cpp
    core/agent/tokens_test.cpp
    core/mcp/tools_test.cpp
    core/setup/agents_test.cpp

    # Core (sub-part: Obsidian, git & settings)
    core/obsidian/transfer_test.cpp
    core/settings/settings_test.cpp
    core/sync/merge_test.cpp
    core/sync/settle_test.cpp
    core/sync/sync_test.cpp

    # Ui
    ui/cli/commands_test.cpp
    ui/tty/Screen_test.cpp
    ui/tty/tty_test.cpp
    ui/web/api_test.cpp
    ui/web/Gate_test.cpp
    ui/web/RemoteAgents_test.cpp
    ui/web/Searches_test.cpp
)
# Ui (sub-part: window, offscreen)
if(XSYNAPSE_GUI AND TARGET x::ui)
    list(APPEND SRC_TESTS
        ui/gui/graph_test.cpp
        ui/gui/lsan.cpp
        ui/gui/NotePane_test.cpp
        ui/gui/Palette_test.cpp
        ui/gui/Sidebar_test.cpp
        ui/gui/texts_test.cpp
    )
endif()
add_executable(unit_tests ${SRC_TESTS})
set_target_properties(unit_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}) # not the sources

# Pictures of the window, to look at it (-DXSYNAPSE_SHOTS=ON): no test
if(XSYNAPSE_SHOTS AND XSYNAPSE_GUI AND TARGET x::ui)
    add_executable(shots_window shots/window.cpp)
    target_link_libraries(shots_window PRIVATE ${TARGET}_front)
    set_target_properties(shots_window PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endif()

# =========================
# Dependencies
# =========================
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(unit_tests PRIVATE ${TARGET}_front x::testkit GTest::gtest_main)

# GoogleTest
if (CMAKE_CROSSCOMPILING)
    gtest_discover_tests(unit_tests DISCOVERY_MODE PRE_TEST)
else()
    gtest_discover_tests(unit_tests)
endif()
