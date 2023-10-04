cmake_minimum_required(VERSION 3.5)
project(assist_node-editor)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(imgui-node-editor REQUIRED)
find_package(assist_core REQUIRED)
find_package(assist_glfw REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(Boost COMPONENTS thread REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
           
target_link_libraries(${PROJECT_NAME} 
                      assist_core
                      assist_glfw
                      assist_imgui
                      imgui-node-editor
                      ${Boost_LIBRARIES}
                      )

                      
create_package()
