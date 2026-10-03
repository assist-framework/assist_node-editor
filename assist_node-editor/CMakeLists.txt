cmake_minimum_required(VERSION 3.10)
project(assist_node-editor)

set(CMAKE_CXX_STANDARD 17)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES CONFIGURE_DEPENDS
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS
    "src/*.cpp"
)

find_package(assist_core REQUIRED)
find_package(assist_imgui REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})

target_link_libraries(${PROJECT_NAME}
                      assist_core
                      assist_imgui
)

assist_create_plugin(${PROJECT_NAME})

include(CTest)
if(BUILD_TESTING)
    add_executable(assist_node_editor_geometry_test tests/NodeGeometryTest.cpp)
    target_include_directories(assist_node_editor_geometry_test PRIVATE src)
    add_test(NAME assist.node_editor.geometry COMMAND assist_node_editor_geometry_test)

    add_executable(assist_node_editor_canvas_relation_test tests/NodeCanvasRelationTest.cpp)
    target_include_directories(assist_node_editor_canvas_relation_test PRIVATE src)
    target_link_libraries(assist_node_editor_canvas_relation_test PRIVATE assist_imgui ${PROJECT_NAME})
    set(_assist_node_editor_snapshot_svg "${CMAKE_CURRENT_BINARY_DIR}/node_canvas_relations.svg")
    set(_assist_node_editor_snapshot_json "${CMAKE_CURRENT_BINARY_DIR}/node_canvas_relations.json")
    add_test(NAME assist.node_editor.canvas_relations
             COMMAND assist_node_editor_canvas_relation_test
                     "${_assist_node_editor_snapshot_svg}"
                     "${_assist_node_editor_snapshot_json}")

    add_executable(assist_node_editor_canvas_interaction_test tests/NodeCanvasInteractionTest.cpp)
    target_include_directories(assist_node_editor_canvas_interaction_test PRIVATE src)
    target_link_libraries(assist_node_editor_canvas_interaction_test PRIVATE assist_imgui ${PROJECT_NAME})
    add_test(NAME assist.node_editor.canvas_interactions COMMAND assist_node_editor_canvas_interaction_test)
endif()
