# =============================================================================
#  THE LOOP - build script
#
#  Quick start (from the project folder):
#      cmake -B build
#      cmake --build build --config Release
#  The game is then in build/Release/the_loop.exe (Visual Studio)
#  or build/the_loop.exe (MinGW / Ninja).
# =============================================================================
cmake_minimum_required(VERSION 3.24)

project(TheLoop
    VERSION 0.1.0
    DESCRIPTION "THE LOOP - a 3D time-loop game in C++17 with raylib"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# --- raylib: downloaded and built automatically (internet needed once) --------
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL      https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)
FetchContent_MakeAvailable(raylib)

# --- The game ------------------------------------------------------------------
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h")

add_executable(the_loop ${GAME_SOURCES} ${GAME_HEADERS})
target_include_directories(the_loop PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(the_loop PRIVATE raylib)

if(MSVC)
    target_compile_options(the_loop PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(the_loop PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(MINGW)
    target_link_options(the_loop PRIVATE -static)
endif()

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT the_loop)
