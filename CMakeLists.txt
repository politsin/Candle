cmake_minimum_required(VERSION 3.21)

project(Candle VERSION 11.11)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
option(CANDLE_ENABLE_LEGACY_SCRIPTS "Build the retired QtScript runtime and bundled JS plugins" OFF)
find_package(Qt6 6.12.1 REQUIRED COMPONENTS Core)
if(CANDLE_ENABLE_LEGACY_SCRIPTS)
    message(FATAL_ERROR "QtScript requires the legacy Qt 5 branch")
endif()

if(MSVC)
    add_compile_options(/MP)
endif()

add_subdirectory(src/customwidgets)
add_subdirectory(src/candle)
