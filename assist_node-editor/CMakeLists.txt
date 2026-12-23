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

assist_create_plugin(${PROJECT_NAME}
    description [[Interactive graph editor for Assist nodes, data and signals]]
    persistence [[view]]
    gui [[
NodeView|Node View
SchedulerTaskView|Scheduler Frame
]]
    icon [[
line 208 256 304 144 10 lightblue
line 208 256 304 368 10 lightblue
rect-filled 64 176 208 336 darkgray
rect 64 176 208 336 8 white
rect-filled 304 80 448 208 darkgray
rect 304 80 448 208 8 white
rect-filled 304 304 448 432 darkgray
rect 304 304 448 432 8 white
circle-filled 208 256 18 cyan
circle-filled 304 144 18 cyan
circle-filled 304 368 18 cyan
]])
