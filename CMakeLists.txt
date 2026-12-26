cmake_minimum_required(VERSION 3.22.1)
project(klend_ario VERSION 0.1.0 LANGUAGES C CXX)

# ---- Bundled first-party library (submodule, named like its repository): the Vulkan canvas framework, used only
# by the weekly view window (gui/). It nests src_VulkanFontEngine (git submodule update --init --recursive).
# Override with -DVK_CANVAS_DIR=... -DFONT_ENGINE_DIR=...
set(VK_CANVAS_DIR   "${CMAKE_CURRENT_LIST_DIR}/libs/firstparty/src_VkCanvasLbLaw" CACHE PATH "src_VkCanvasLbLaw (submodule)")
set(FONT_ENGINE_DIR "${VK_CANVAS_DIR}/src_VulkanFontEngine" CACHE PATH "src_VulkanFontEngine (nested in src_VkCanvasLbLaw)")
# The Wayland window glue is per platform and is NOT in this repository: a platform repo (or test_Klendario, which
# defaults it to test_VkCanvasLbLaw/glue/linux) says where its copy is. Empty = the window half is not built.
set(KLEND_GLUE_LINUX_DIR "" CACHE PATH "Linux Wayland glue dir (vk_canvas_wayland, app_shell_wayland)")

# ---------------------------------------------------------------------------
# C++17 with no compiler extensions, matching the rest of this workspace.
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(KLEND_BUILD_GUI "Build the weekly view window + capture tool (needs Vulkan SDK, slangc, Wayland/xkb); the pure view layer always builds" OFF)

# The tests live in the sibling repository test_Klendario (it adds this directory as a
# subproject, registers every test with CTest and builds the gui tools).

# ---------------------------------------------------------------------------
# src_ArchiveEngine (library submodule) — only arc_fs is wanted.
#
# The storage vocabulary (paths/layout/walk) is all this app consumes. The
# other three modules belong to the downloader stack: arc_net and arc_tag are
# OFF by default, and arc_archive is ON by default and DOWNLOADS libarchive at
# configure time, which this app has no use for. Force all three OFF before
# add_subdirectory() so a configure never reaches the network.
# ---------------------------------------------------------------------------
set(ARC_BUILD_ARCHIVE OFF CACHE BOOL "" FORCE)
set(ARC_BUILD_NET     OFF CACHE BOOL "" FORCE)
set(ARC_BUILD_TAG     OFF CACHE BOOL "" FORCE)
set(ARC_BUILD_FS      ON  CACHE BOOL "" FORCE)
set(ARC_BUILD_FS_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(libs/firstparty/src_ArchiveEngine archive_engine_build)

# ---------------------------------------------------------------------------
# pe-holiday-calc — first-party C++17 holiday library (Peru today).
#
# Built from the plain directory libs/firstparty/pe-holiday-calc (absorbed from the former src_PeHolidayCalc repository). Its own
# suites run through the parent's CTest; its example is not built here.
# ---------------------------------------------------------------------------
# The library's own suites are not here: they live in test_Klendario (pe_holiday/tests/peh_tests.cmake).
add_subdirectory(libs/firstparty/pe-holiday-calc pe_holiday_calc_build)

# ---------------------------------------------------------------------------
# sqlite3mc — SQLite3MultipleCiphers amalgamation (libs/thirdparty/sqlite3mc).
#
# The storage engine, and the Phase 3 page-level encryption. Vendored rather
# than found on the system so Linux and Android build the same version with no
# package to install. It embeds SQLite itself; sqlite3mc_amalgamation.h is the
# only header a consumer includes. It is C, and the one place a warning is
# expected from someone else's code, hence -w.
# ---------------------------------------------------------------------------
add_library(sqlite3mc STATIC libs/thirdparty/sqlite3mc/sqlite3mc_amalgamation.c)
target_include_directories(sqlite3mc PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libs/thirdparty/sqlite3mc)
if(MSVC)
    target_compile_options(sqlite3mc PRIVATE /W0)
else()
    target_compile_options(sqlite3mc PRIVATE -w)
endif()

# ---------------------------------------------------------------------------
# klend_ario_core: ALL calendar logic (repo root: include/, src/, sql/).
#
# Portable by construction: no OS SDK headers, no JNI, no #ifdef _WIN32 /
# __ANDROID__, and no knowledge that a frontend exists. It links arc_fs/arc_util
# for the storage vocabulary and the C sqlite3 API, and nothing else.
# ---------------------------------------------------------------------------

# The schema is authored as SQL (sql/schema.sql) and embedded at configure
# time, so there is exactly ONE copy of it and the binary carries it.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/sql/schema.sql KLEND_ARIO_SCHEMA_SQL)
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/sql/schema_sql.hh.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/klend_ario/schema_sql.hh
    @ONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${CMAKE_CURRENT_SOURCE_DIR}/sql/schema.sql)

add_library(klend_ario_core STATIC
    src/db.cc
    src/schema.cc
    src/event.cc
    src/timeexpr.cc
    src/query.cc
    src/conflict.cc
    src/free.cc
    src/stats.cc
    src/diagnostics.cc
    src/export.cc
    src/import.cc
    src/alarm.cc
    src/sync.cc
    src/holidays.cc)

target_include_directories(klend_ario_core
    PUBLIC  include
    PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
# arc_fs is PUBLIC: db.hh uses arc::Result. pe_holiday_calc is PUBLIC because
# klend_ario/holidays.hh exposes its Holiday/Date types. sqlite3mc is PRIVATE.
target_link_libraries(klend_ario_core
    PUBLIC  arc_fs
            pe_holiday_calc
    PRIVATE sqlite3mc)

if(MSVC)
    target_compile_options(klend_ario_core PRIVATE /W3 /utf-8)
else()
    target_compile_options(klend_ario_core PRIVATE -Wall)
endif()

# ---------------------------------------------------------------------------
# Shared pieces of the app: the weekly view (gui/) and the alarm engine
# (alarm/). They link core; core never links them. The developer front ends
# (klend_ario_cli, the MCP server) live in test_Klendario.
# ---------------------------------------------------------------------------
add_subdirectory(gui)
add_subdirectory(alarm)
