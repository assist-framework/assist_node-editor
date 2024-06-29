cmake_minimum_required(VERSION 3.5)
project(assist_node-editor_boost)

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

find_package(assist_node-editor REQUIRED)
find_package(Boost REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
           
target_link_libraries(${PROJECT_NAME} 
                      assist_core
                      assist_node-editor
                      ${Boost_LIBRARIES}
)

                      
create_package()
