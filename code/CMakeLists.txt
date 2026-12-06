cmake_minimum_required(VERSION 3.15)
project(Drones LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) 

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

file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS
    drone/*.cpp light/*.cpp logic/*.cpp map/*.cpp ml/*.cpp)

add_library(drones_core INTERFACE)
target_sources(drones_core INTERFACE ${LIB_SOURCES})
target_include_directories(drones_core SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/external)
target_include_directories(drones_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(drones_core INTERFACE raylib)

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE drones_core)

file(GLOB EXAMPLE_SOURCES CONFIGURE_DEPENDS examples/*.cpp)
foreach(src ${EXAMPLE_SOURCES})
    get_filename_component(name ${src} NAME_WE)
    add_executable(${name} ${src})
    target_link_libraries(${name} PRIVATE drones_core)
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/examples)
endforeach()
