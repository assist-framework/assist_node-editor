cmake_minimum_required(VERSION 3.5)
project(assist_node-editor)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

add_compile_definitions(IMGUI_USER_CONFIG="config.h")

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

include(imgui-node-editor.cmake)

find_package(assist_core REQUIRED)
find_package(assist_glfw REQUIRED)
find_package(assist_imgui REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${NODE_EDITOR_HEADER_FILES} ${NODE_EDITOR_SOURCE_FILES})
           
target_link_libraries(${PROJECT_NAME} 
                      assist_core
                      assist_glfw
                      assist_imgui
                      )

                      
create_package()
