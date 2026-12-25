# ---------------------------------------------------------------------------
# klend_ario_core — ALL calendar logic.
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
# arc_fs is PUBLIC: db.hh uses arc::Result, and callers of core naturally see
# the same storage vocabulary. pe_holiday_calc is PUBLIC because
# klend_ario/holidays.hh exposes its Holiday/Date types. sqlite3mc is PRIVATE —
# it is an implementation detail behind the Db boundary.
target_link_libraries(klend_ario_core
    PUBLIC  arc_fs
            pe_holiday_calc
    PRIVATE sqlite3mc)

if(MSVC)
    target_compile_options(klend_ario_core PRIVATE /W3 /utf-8)
else()
    target_compile_options(klend_ario_core PRIVATE -Wall)
endif()
