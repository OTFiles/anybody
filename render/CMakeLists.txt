cmake_minimum_required(VERSION 3.14)

# Find dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(AVCODEC REQUIRED IMPORTED_TARGET libavcodec)
pkg_check_modules(AVFORMAT REQUIRED IMPORTED_TARGET libavformat)
pkg_check_modules(AVUTIL REQUIRED IMPORTED_TARGET libavutil)
pkg_check_modules(SWSCALE REQUIRED IMPORTED_TARGET libswscale)
find_package(yaml-cpp REQUIRED)

# Render library
add_library(anybody_render_lib
    src/scene_config.cpp
    src/camera.cpp
    src/star_color.cpp
    src/pixel_renderer.cpp
    src/star_surface.cpp
    src/video_encoder.cpp
    src/body_tracker.cpp
)
target_include_directories(anybody_render_lib PUBLIC include)
target_link_libraries(anybody_render_lib
    PUBLIC anybody
    PRIVATE yaml-cpp::yaml-cpp
    PRIVATE PkgConfig::AVCODEC PkgConfig::AVFORMAT PkgConfig::AVUTIL PkgConfig::SWSCALE
)

# Render executable
add_executable(anybody_render main.cpp)
target_link_libraries(anybody_render PRIVATE anybody_render_lib)
