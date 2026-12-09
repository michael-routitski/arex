cmake_minimum_required(VERSION 3.20)

project(
    arex
    VERSION 0.1.0
    DESCRIPTION "Ultra-fast line-oriented terminal directory utility"
    LANGUAGES CXX
)

if(${CMAKE_SOURCE_DIR} STREQUAL ${CMAKE_BINARY_DIR})
    message(FATAL_ERROR "In-source builds are forbidden. Create a build/ directory or use CMakePresets.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerFlags)
include(Sanitizers)

# Core Library Target
add_library(arex_core STATIC
    src/settings.cpp
    src/fs_manager.cpp
    src/kernels/fs_kernel.cpp
    src/options_state.cpp
    src/terminal_canvas.cpp
    src/terminal_line_buffer.cpp
    src/renderers/location_header_renderer.cpp
    src/renderers/options_header_renderer.cpp
    src/renderers/options_menu_header_renderer.cpp
    src/renderers/preview_header_renderer.cpp
    src/renderers/preview_renderer.cpp
    src/renderers/menu_renderer.cpp
    src/renderers/size_viewer_renderer.cpp
    src/renderers/options_renderer.cpp
    src/renderers/terminal_input_renderer.cpp
    src/kernels/terminal_kernel.cpp
    src/file_previewer.cpp
    src/kernels/process_kernel.cpp
    src/kernels/keyboard_kernel.cpp
    src/directory_scanner.cpp
    src/directory_size_scanner.cpp
    src/size_formatter.cpp
    src/menu_navigator.cpp
    src/menu_navigator_key_handler.cpp
    src/menu_navigator_render.cpp
    src/menu_navigator_preview.cpp
    src/menu_navigator_directory_scan.cpp
    src/menu_actions.cpp
    src/menu_options.cpp
    src/menu_app.cpp
)

add_library(arex::core ALIAS arex_core)

target_include_directories(arex_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_apply_warnings(arex_core)
target_enable_sanitizers(arex_core)

# Executable Target
add_executable(arex_app apps/main.cpp)
add_executable(arex::app ALIAS arex_app)
set_target_properties(arex_app PROPERTIES OUTPUT_NAME "arex")

target_link_libraries(arex_app PRIVATE arex::core)
target_apply_warnings(arex_app)
target_enable_sanitizers(arex_app)

# Testing
option(BUILD_TESTING "Build unit test suite" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
