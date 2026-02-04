cmake_minimum_required(VERSION 3.5)
project(imgui-node-editor)

set(CMAKE_CXX_STANDARD 20)
add_compile_options(-Wall -Wextra -Wpedantic)
add_compile_definitions(IMGUI_USER_CONFIG="config.h")
add_compile_definitions( IMGUI_DEFINE_MATH_OPERATORS )
add_definitions(-w)

include_directories(src/)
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

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(Freetype REQUIRED)
find_package(imgui REQUIRED)

include_directories(${FREETYPE_INCLUDE_DIRS})

add_library(${PROJECT_NAME} SHARED ${NODE_EDITOR_SOURCE_FILES} ${NODE_EDITOR_HEADER_FILES} ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} imgui freetype)

##Macro from imgui compatibility !!!
##It will replace all call to Floot with ToVec4 (function that still exists)
##This is because Floor has been remove from ImRect in imgui...
target_compile_definitions(${PROJECT_NAME} PRIVATE Floor=ToVec4)
