cmake_minimum_required(VERSION 3.5)
project(assist_node-editor_ogdf)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
add_compile_options(-Wall -Wextra -Wpedantic)

git_clone(PROJECT_NAME    ogdf
          GIT_URL         https://github.com/ogdf/ogdf.git
          ON_NEEDED       True)
 
 
include_directories(src/)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_subdirectory_target(ogdf)

include_directories(ogdf/include)
include_directories(${CMAKE_CURRENT_BINARY_DIR}/ogdf/include)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_node-editor REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_compile_options(${PROJECT_NAME} PRIVATE -w) #Disable warnings
           
target_link_libraries(${PROJECT_NAME} PUBLIC
                      assist_core
                      assist_node-editor
                      PRIVATE OGDF
)

assist_create_plugin(${PROJECT_NAME})
