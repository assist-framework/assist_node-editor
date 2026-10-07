cmake_minimum_required(VERSION 3.10)
project(assist_pylib_node_editor)

set(CMAKE_CXX_STANDARD 20)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
        "src/*.h"
        "src/*.inl"
        )

file(GLOB_RECURSE SOURCE_FILES
        "src/*.cpp"
        )

find_package(assist_core REQUIRED)
find_package(assist_node-editor REQUIRED)
find_package(assist_pylib REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core assist_node-editor assist_pylib)

assist_create_plugin(${PROJECT_NAME}
    persistence [[silent]]
    auto-load [[
assist_core
assist_node-editor
assist_pylib
]])
            
