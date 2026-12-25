cmake_minimum_required(VERSION 3.22)

project(pe_holiday_calc VERSION 0.1.0 LANGUAGES CXX)

# SPLIT LAYOUT: the suites (tests/) and the example (examples/) live in the sibling repository
# test_PeHolidayCalc. This directory only builds the library (can be used with add_subdirectory).

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

# Public headers only: lets pure value-type tests link nothing else.
add_library(pe_holiday_headers INTERFACE)
target_include_directories(pe_holiday_headers INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(pe_holiday_headers INTERFACE cxx_std_17)

# The library. Sources are listed explicitly; no globs.
add_library(pe_holiday_calc STATIC
    src/provider.cc
    src/registry.cc
    src/countries/pe.cc
)
add_library(pe_holiday_calc::pe_holiday_calc ALIAS pe_holiday_calc)
target_link_libraries(pe_holiday_calc PUBLIC
    pe_holiday_headers
    Threads::Threads
)

if(MSVC)
    set(PE_HOLIDAY_WARNINGS /W3 /utf-8)
else()
    set(PE_HOLIDAY_WARNINGS -Wall -Wextra -Wpedantic)
endif()

target_compile_options(pe_holiday_calc PRIVATE ${PE_HOLIDAY_WARNINGS})
