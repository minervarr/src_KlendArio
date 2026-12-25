# ---------------------------------------------------------------------------
# klend_ario_cli — the MVP frontend. A thin shell: parse args, call a core
# function, print. It links core; core never links it.
# ---------------------------------------------------------------------------
add_executable(klend_ario_cli
    src/main.cc
    src/args.cc
    src/commands.cc
    src/format.cc
    src/completion.cc)

target_link_libraries(klend_ario_cli PRIVATE klend_ario_core)
target_compile_definitions(klend_ario_cli PRIVATE KLEND_ARIO_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(klend_ario_cli PRIVATE /W3 /utf-8)
else()
    target_compile_options(klend_ario_cli PRIVATE -Wall)
endif()
