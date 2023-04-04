#cmake_minimum_required(VERSION 3.5)
set(PROJECT imgui-node-editor)

git_clone(
        PROJECT_NAME    ${PROJECT}
        GIT_URL         https://github.com/thedmd/imgui-node-editor.git
        GIT_BRANCH      master)
 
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


find_package(Freetype REQUIRED)
include_directories(${FREETYPE_INCLUDE_DIRS})

add_library(${PROJECT} SHARED ${NODE_EDITOR_SOURCE_FILES} ${NODE_EDITOR_HEADER_FILES})

target_link_libraries(${PROJECT} imgui freetype)
        
get_target_property(TARGET_INCLUDE ${PROJECT} INCLUDE_DIRECTORIES)
target_include_directories(${PROJECT} PUBLIC
    "$<BUILD_INTERFACE:${TARGET_INCLUDE}>"
    "$<INSTALL_INTERFACE:src>"
)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/imgui-node-editorconfig.cmake.in
                ${CMAKE_BINARY_DIR}/cmake/${PROJECT}Config.cmake @ONLY)

file(APPEND ${CMAKE_BINARY_DIR}/cmake/${PROJECT}Config.cmake
    "if(NOT TARGET ${PROJECT})
        include(\${CMAKE_CURRENT_LIST_DIR}/${PROJECT}Targets.cmake)
    endif()"
)

set_target_properties(${PROJECT} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/plugins)

install(
    TARGETS ${PROJECT}
    EXPORT ${PROJECT}
)

export(
    EXPORT ${PROJECT}
    FILE "${CMAKE_BINARY_DIR}/cmake/${PROJECT}Targets.cmake"
)

