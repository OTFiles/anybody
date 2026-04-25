cmake_minimum_required(VERSION 3.14)
project(anybody VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Library
add_library(anybody
    src/vector3.cpp
    src/body.cpp
    src/physics_engine.cpp
    src/collision_handler.cpp
    src/simulation.cpp
)
target_include_directories(anybody PUBLIC include)

# Demo
add_executable(anybody_demo demo/main.cpp)
target_link_libraries(anybody_demo PRIVATE anybody)

# Render sub-project
add_subdirectory(render)
