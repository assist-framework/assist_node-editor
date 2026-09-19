cmake_minimum_required(VERSION 3.10)
project(assist_blockgen)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_core REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_texteditor REQUIRED)
find_package(assist_node-editor REQUIRED)
find_package(assist_cpp_interface REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(${PROJECT_NAME} assist_core
                                      assist_imgui
                                      assist_texteditor
                                      assist_node-editor
                                      assist_cpp_interface
                                   )

assist_create_autoload(${PROJECT_NAME}
                       assist_imgui
                       assist_texteditor
                       assist_node-editor)
