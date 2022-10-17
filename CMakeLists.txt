cmake_minimum_required(VERSION 3.5)
project(ros2_node-editor)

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

include_directories(imgui-node-editor/)
#include_directories(imgui-node-editor/examples/application/source/)
include_directories(imgui-node-editor/examples/blueprints-example/)
#include_directories(imgui-node-editor/external/gl3w/Include/)

list(APPEND NODE_EDITOR_HEADER_FILES
    imgui-node-editor/imgui_bezier_math.h
    imgui-node-editor/imgui_extra_math.h
    imgui-node-editor/imgui_canvas.h
    imgui-node-editor/imgui_node_editor.h
    imgui-node-editor/imgui_node_editor_internal.h
    imgui-node-editor/crude_json.h
    imgui-node-editor/examples/blueprints-example/utilities/widgets.h
    imgui-node-editor/examples/blueprints-example/utilities/drawing.h
#    imgui-node-editor/examples/blueprints-example/utilities/builders.h
)


list(APPEND NODE_EDITOR_SOURCE_FILES
    imgui-node-editor/imgui_canvas.cpp
    imgui-node-editor/imgui_node_editor_api.cpp
    imgui-node-editor/imgui_node_editor.cpp
    imgui-node-editor/crude_json.cpp
#    imgui-node-editor/examples/blueprints-example/utilities/builders.cpp
    imgui-node-editor/examples/blueprints-example/utilities/drawing.cpp
    imgui-node-editor/examples/blueprints-example/utilities/widgets.cpp
)

find_package(ros2_flow REQUIRED)
find_package(ros2_glfw REQUIRED)
find_package(ros2_imgui REQUIRED)
find_package(ros2_graphics REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES} ${NODE_EDITOR_HEADER_FILES} ${NODE_EDITOR_SOURCE_FILES})
           
target_link_libraries(${PROJECT_NAME} 
                      ros2_flow
                      ros2_glfw
                      ros2_imgui
                      ros2_graphics
                      )

                      
create_package()
