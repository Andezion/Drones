cmake_minimum_required(VERSION 3.15)
project(Drones LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (MSVC)
    add_compile_options(/utf-8)
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

find_package(raylib 5.5 QUIET)
if (NOT raylib_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(raylib)
endif()

set(EXTERNAL_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external)
foreach(dep
        "raygui.h|https://raw.githubusercontent.com/raysan5/raygui/4.0/src/raygui.h"
        "rcamera.h|https://raw.githubusercontent.com/raysan5/raylib/5.5/src/rcamera.h")
    string(REPLACE "|" ";" dep "${dep}")
    list(GET dep 0 dep_name)
    list(GET dep 1 dep_url)
    if (NOT EXISTS ${EXTERNAL_DIR}/${dep_name})
        message(STATUS "Downloading ${dep_name}")
        file(DOWNLOAD ${dep_url} ${EXTERNAL_DIR}/${dep_name} STATUS dl_status TLS_VERIFY ON)
        list(GET dl_status 0 dl_code)
        if (NOT dl_code EQUAL 0)
            file(REMOVE ${EXTERNAL_DIR}/${dep_name})
            message(FATAL_ERROR "Failed to download ${dep_name}: ${dl_status}")
        endif()
    endif()
endforeach()

file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS
    drone/*.cpp light/*.cpp logic/*.cpp map/*.cpp ml/*.cpp)

add_library(drones_core INTERFACE)
target_sources(drones_core INTERFACE ${LIB_SOURCES})
target_include_directories(drones_core SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/external)
target_include_directories(drones_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(drones_core INTERFACE raylib)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY $<1:${CMAKE_BINARY_DIR}/bin>)

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE drones_core)

file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS examples/*.cpp)
foreach(src ${EXAMPLE_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_executable(${name} ${src})
    target_link_libraries(${name} PRIVATE drones_core)
endforeach()
