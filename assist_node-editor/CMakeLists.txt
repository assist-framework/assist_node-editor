cmake_minimum_required(VERSION 3.10)
project(assist_node-editor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES CONFIGURE_DEPENDS
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS
    "src/*.cpp"
)

find_package(imgui-node-editor REQUIRED)
find_package(assist_core REQUIRED)
find_package(assist_imgui REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
           
target_link_libraries(${PROJECT_NAME} 
                      assist_core
                      assist_imgui
                      imgui-node-editor
)
                      
assist_create_plugin(${PROJECT_NAME})
            
