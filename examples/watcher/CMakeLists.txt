cmake_minimum_required(VERSION 3.22)
option(WATCHER_BASELINE "Build the independent C reference application" OFF)

# CodeCraft e9305c7, SenseCAP Watcher display profile. Keep the original
# memory settings and board drivers outside the application source tree.
set(watcher_target "$ENV{CODECRAFT_ROOT}/devices/sensecap-watcher/targets")
set(board_defaults "${watcher_target}/examples/display_color_bars/sdkconfig.defaults")
if(NOT EXISTS "${board_defaults}")
    message(FATAL_ERROR "Set CODECRAFT_ROOT to the pinned hardware reference")
endif()

set(SDKCONFIG_DEFAULTS "${board_defaults}" "${CMAKE_CURRENT_LIST_DIR}/sdkconfig.defaults")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(watcher)
if(NOT IDF_TARGET STREQUAL "esp32s3")
    message(FATAL_ERROR "The Watcher example requires IDF_TARGET=esp32s3")
endif()
